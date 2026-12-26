"""weapon_kit.py : reusable HD2 weapon rigging, grafting, and offline verification utilities.

Provides:
- pose_clip(clip_base, frame, models_dir=...)     : world 4x4 bone & weapon matrices from stock .4ds + .5DS
- rel_pose(clip_base, frame, models_dir=...)      : part transforms relative to fpv_weapon
- graft_fpv(stock_4ds, npz_path, tex_name, ...)   : graft baked FPV meshes onto a stock rig at .5DS frame-0
- graft_world(stock_4ds, lod_meshes, tex_name, ...): graft carried LODs onto a stock world rig
- decimate_hullyeah(in_glb, out_glb, target_tris) : QEM decimation via Hullyeah CLI
- render_view(gun_4ds, tex_bmp, ...)              : textured software renderer with optional FPV_hands.4ds
- save_sheet(images, out_png, cols=2)             : assemble multi-view QA verification sheets

Paths to unpacked game assets default to environment variables (`HD2_MODELS_DIR`, `HD2_MAPS_DIR`,
`HULLYEAH_EXE`) when not passed explicitly.
"""
import math
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

_PDIR = str(Path(__file__).resolve().parent)
if _PDIR not in sys.path:
    sys.path.insert(0, _PDIR)

import hands as HD
import hd2_4ds as h4
import hd2_5ds as h5


# --------------------------------------------------------------------------- Math & LS3D transforms

def qmat(q):
    """LS3D row-vector 3x3 rotation matrix from stored quaternion (x, y, z, w)."""
    x, y, z, w = q
    x, y, z = -x, -y, -z
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y + z * w),     2 * (x * z - y * w)],
        [2 * (x * y - z * w),     1 - 2 * (x * x + z * z), 2 * (y * z + x * w)],
        [2 * (x * z + y * w),     2 * (y * z - x * w),     1 - 2 * (x * x + y * y)],
    ], float)


def quat(M):
    """Stored LS3D quaternion (x, y, z, w) matching row-vector rotation matrix M."""
    u, _, vt = np.linalg.svd(M)
    M = u @ vt
    if np.linalg.det(M) < 0:
        u[:, -1] *= -1
        M = u @ vt
    w, x, y, z = (
        math.sqrt(max(0.0, a)) / 2.0
        for a in (
            1 + M[0, 0] + M[1, 1] + M[2, 2],
            1 + M[0, 0] - M[1, 1] - M[2, 2],
            1 - M[0, 0] + M[1, 1] - M[2, 2],
            1 - M[0, 0] - M[1, 1] + M[2, 2],
        )
    )
    best = None
    for sx in (1, -1):
        for sy in (1, -1):
            for sz in (1, -1):
                q = np.array((sx * x, sy * y, sz * z, w), float)
                e = np.abs(qmat(q) - M).max()
                if best is None or e < best[0]:
                    best = (e, q)
    assert best[0] < 1e-4, f"quat error {best[0]}"
    return tuple((best[1] / np.linalg.norm(best[1])).tolist())


def trs(p, q, s=(1.0, 1.0, 1.0)):
    M = np.eye(4)
    M[:3, :3] = qmat(q) * np.asarray(s, float)[:, None]
    M[3, :3] = p
    return M


def into(v, M):
    """Transform gun-space vertices (N,8: xyz nxnynz uv) into the local frame M."""
    I = np.linalg.inv(M)
    o = v.copy()
    o[:, :3] = v[:, :3] @ I[:3, :3] + I[3, :3]
    o[:, 3:6] = v[:, 3:6] @ I[:3, :3]
    nrm = np.linalg.norm(o[:, 3:6], axis=1, keepdims=True)
    o[:, 3:6] /= np.maximum(nrm, 1e-12)
    return o


def xform_verts(v, M):
    """Transform vertices (N,8) by 4x4 row-vector matrix M (supports uniform/non-uniform scale)."""
    o = v.copy()
    o[:, :3] = (np.c_[v[:, :3], np.ones(len(v))] @ M)[:, :3]
    invT = np.linalg.inv(M[:3, :3]).T
    o[:, 3:6] = v[:, 3:6] @ invT
    nrm = np.linalg.norm(o[:, 3:6], axis=1, keepdims=True)
    o[:, 3:6] /= np.maximum(nrm, 1e-12)
    return o


# --------------------------------------------------------------------------- .4ds / .5DS posing

def _default_models_dir(models_dir=None) -> Path:
    if models_dir is not None:
        return Path(models_dir)
    env = os.environ.get("HD2_MODELS_DIR")
    if env:
        return Path(env)
    raise ValueError("Pass models_dir=... or set HD2_MODELS_DIR to unpacked Models directory")


def _find_ci(directory: Path, name: str) -> Path:
    low = name.lower()
    for p in Path(directory).iterdir():
        if p.name.lower() == low:
            return p
    raise FileNotFoundError(f"{name} not found in {directory}")


def _sample_track(an, obj, frame):
    tr = h5.tracks(an, obj)
    out = {}
    for k, size, fmt in (("pos", 12, "<3f"), ("rot", 16, "<4f"), ("scale", 12, "<3f")):
        if k not in tr:
            continue
        frs, at = tr[k]
        if frame <= frs[0]:
            out[k] = np.array(struct.unpack_from(fmt, an["raw"], at), float)
        elif frame >= frs[-1]:
            out[k] = np.array(struct.unpack_from(fmt, an["raw"], at + size * (len(frs) - 1)), float)
        else:
            idx = max(i for i, f in enumerate(frs) if f <= frame)
            f0, f1 = frs[idx], frs[idx + 1]
            t = (frame - f0) / (f1 - f0)
            v0 = np.array(struct.unpack_from(fmt, an["raw"], at + size * idx), float)
            v1 = np.array(struct.unpack_from(fmt, an["raw"], at + size * (idx + 1)), float)
            if k == "rot":
                if v0 @ v1 < 0:
                    v1 = -v1
                v = v0 * (1 - t) + v1 * t
                out[k] = v / np.linalg.norm(v)
            else:
                out[k] = v0 * (1 - t) + v1 * t
    return out


def pose_clip(clip_base: str, frame: int, models_dir=None):
    """Return (dict[frame_name -> 4x4 world matrix], max_frame) for a stock .4ds/.5DS clip."""
    d = _default_models_dir(models_dir)
    m = h4.load(str(_find_ci(d, clip_base + ".4ds")))
    an = h5.load(str(_find_ci(d, clip_base + ".5DS")))
    by_name = {o["name"].lower(): o for o in an["objects"]}
    wm = []
    out = {}
    fr_clamped = min(frame, an["frames"])
    for f in m["frames"]:
        p = np.array(f["pos"], float)
        q = np.array(f["rot"], float)
        s = np.array(f["scale"], float)
        o = by_name.get(f["name"].lower())
        if o is not None:
            try:
                st = _sample_track(an, o, fr_clamped)
                if "pos" in st:
                    p = st["pos"]
                if "rot" in st:
                    q = st["rot"]
                if "scale" in st:
                    s = st["scale"]
            except NotImplementedError:
                pass
        lm = trs(p, q, s)
        W = lm @ wm[f["parent"] - 1] if f["parent"] else lm
        wm.append(W)
        out[f["name"]] = W
    return out, an["frames"]


def rel_pose(clip_base: str, frame: int = 0, models_dir=None):
    """Return (dict[name_lower -> 4x4 relative to fpv_weapon], world_mats, max_frame)."""
    N, mx = pose_clip(clip_base, frame, models_dir=models_dir)
    Gi = np.linalg.inv(N["fpv_weapon"])
    return {k.lower(): N[k] @ Gi for k in N}, N, mx


# --------------------------------------------------------------------------- .4ds grafting

def _pack_lod(distance: float, v: np.ndarray, f: np.ndarray, material_id: int = 1):
    v32 = np.ascontiguousarray(v, dtype="<f4")
    f16 = np.ascontiguousarray(f, dtype="<u2")
    assert len(v32) <= 65535, f"LOD vertex count {len(v32)} exceeds 16-bit limit"
    return {
        "distance": float(distance),
        "unk": 0,
        "vertices": v32.tobytes(),
        "groups": [{"faces": f16.tobytes(), "material": int(material_id)}],
    }


def graft_fpv(
    stock_fpv_4ds,
    npz_path,
    tex_name: str,
    out_4ds,
    clip_base: str,
    models_dir=None,
    part_overrides: dict = None,
    dummies: dict = None,
    drop_envmap: bool = True,
):
    """Graft baked FPV meshes (from bake.py .npz) onto a stock w_*FPV.4ds rig.

    Every animated part is transformed into its exact .5DS frame-0 rest frame from `clip_base`,
    so stock animations move every part cleanly with zero offset drift. Donor meshes without a new one
    stay as they are, and are named in a printed line.
    """
    stock_fpv_4ds = Path(stock_fpv_4ds)
    out_4ds = Path(out_4ds)
    rig = h4.load(str(stock_fpv_4ds))
    R0, _, _ = rel_pose(clip_base, 0, models_dir=models_dir or stock_fpv_4ds.parent)
    z = np.load(str(npz_path))

    mat0 = rig["materials"][0]
    mat0["diffuse_map"] = tex_name
    if drop_envmap and (mat0["flags"] & h4.MTL_ENVMAP):
        mat0["flags"] &= ~h4.MTL_ENVMAP
        mat0.pop("env_ratio", None)
        mat0.pop("env", None)

    overrides = {k.lower(): v for k, v in (part_overrides or {}).items()}
    dum = {k.lower(): v for k, v in (dummies or {}).items()}
    counts = {}
    left = []

    for fr in rig["frames"]:
        k = fr["name"].lower()
        vk, fk = f"v|{k}|0", f"f|{k}|0"
        if vk in z:
            v = z[vk].astype(float)
            f = z[fk].astype(int)
            if k == "fpv_weapon":
                fr["pos"] = (0.0, 0.0, 0.0)
                fr["rot"] = (0.0, 0.0, 0.0, 1.0)
                fr["scale"] = (1.0, 1.0, 1.0)
                fr["instance"] = 0
                fr["lods"] = [_pack_lod(0.0, v, f, 1)]
            else:
                M = overrides.get(k, R0[k]).copy()
                v_loc = into(v, M)
                fr["pos"] = tuple(M[3, :3].tolist())
                fr["rot"] = quat(M[:3, :3])
                fr["scale"] = (1.0, 1.0, 1.0)
                fr["instance"] = 0
                fr["lods"] = [_pack_lod(0.0, v_loc, f, 1)]
            counts[fr["name"]] = (len(v), len(f))
        elif k in dum:
            fr["pos"] = tuple(float(c) for c in dum[k])
        elif fr.get("lods") and k != "flash":
            left.append(fr["name"])
    if left:
        print(f"{out_4ds.name}: still the donor's meshes: {', '.join(left)}")

    out_4ds.parent.mkdir(parents=True, exist_ok=True)
    h4.save(rig, str(out_4ds))
    return counts


def graft_world(
    stock_world_4ds,
    lod_meshes: list,
    tex_name: str,
    out_4ds,
    xform_4x4: np.ndarray,
    distances=(25.0, 144.0, 625.0, 0.0),
    dummies: dict = None,
    root_name: str = None,
):
    """Graft carried LOD meshes [(v, f), ...] onto a stock w_*.4ds world model.

    `distances` are what the file holds: how far each level is drawn, in metres squared (25 for 5 m).
    The last is 0, always drawn; with fewer meshes than distances the last mesh gets it.
    """
    out_4ds = Path(out_4ds)
    rig = h4.load(str(stock_world_4ds))
    rig["materials"][0]["diffuse_map"] = tex_name
    if rig["materials"][0]["flags"] & h4.MTL_ENVMAP:
        rig["materials"][0]["flags"] &= ~h4.MTL_ENVMAP
        rig["materials"][0].pop("env_ratio", None)
        rig["materials"][0].pop("env", None)

    root = rig["frames"][0]
    if root_name:
        root["name"] = root_name
    root["instance"] = 0
    lods = []
    counts = []
    assert len(lod_meshes) <= len(distances), "a level without a distance"
    distances = (*distances[: len(lod_meshes) - 1], distances[-1])
    for (v, f), dist in zip(lod_meshes, distances):
        vt = xform_verts(v, xform_4x4)
        lods.append(_pack_lod(dist, vt, f, 1))
        counts.append((len(vt), len(f)))
    root["lods"] = lods

    dum = {k.lower(): v for k, v in (dummies or {}).items()}
    for fr in rig["frames"][1:]:
        k = fr["name"].lower()
        if k in dum:
            p = (np.r_[dum[k], 1.0] @ xform_4x4)[:3]
            fr["pos"] = tuple(float(c) for c in p)

    out_4ds.parent.mkdir(parents=True, exist_ok=True)
    h4.save(rig, str(out_4ds))
    return counts


# --------------------------------------------------------------------------- Hullyeah decimation helper

def decimate_hullyeah(
    in_glb,
    out_glb,
    target_tris: int,
    remesh_res: int = None,
    uv_pack: bool = True,
    exe: str = None,
):
    """Run Hullyeah 0.4.0 weld + optional voxel_remesh + QEM decimation (+ optional UV pack) on a GLB."""
    exe = exe or os.environ.get("HULLYEAH_EXE") or shutil.which("hullyeah") or "hullyeah"
    src = Path(in_glb).resolve().as_posix()
    ops = [f'm = load("{src}")', "weld(eps=1e-4)", "repair_non_manifold()", "fix_normals()"]
    if remesh_res is not None:
        ops.append(f"voxel_remesh(res={int(remesh_res)}, smooth=1, project=true)")
    ops.append(f"decimate(tris={int(target_tris)})")
    if uv_pack:
        ops.append("uv_pack(angle=45, margin=0.01)")
    pipe = " | ".join(ops)
    cmd = [str(exe), "eval", "-e", pipe, "--glb", str(out_glb)]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"hullyeah failed ({r.returncode}): {r.stdout}\n{r.stderr}")
    return r.stdout + r.stderr


# --------------------------------------------------------------------------- Software textured + in-hands previewer

def _load_4ds_meshes(path, lod: int = 0):
    m = h4.load(str(path))
    wm = []
    for f in m["frames"]:
        lm = trs(f["pos"], f["rot"], f["scale"])
        wm.append(lm @ wm[f["parent"] - 1] if f["parent"] else lm)
    meshes = {}
    for i, f in enumerate(m["frames"]):
        if f["type"] != h4.FRAME_VISUAL or f["name"].lower() == "flash":
            continue
        lods = f.get("lods", [])
        if not lods:
            continue
        l = lods[min(lod, len(lods) - 1)]
        v = np.frombuffer(l["vertices"], "<f4").reshape(-1, 8).astype(float)
        fs = [np.frombuffer(g["faces"], "<u2").reshape(-1, 3).astype(int) for g in l["groups"]]
        if fs:
            meshes[f["name"]] = (v, np.vstack(fs), wm[i])
    return meshes


def _load_hand_textures(maps_dir=None):
    """Load `la_ruka01.bmp` / `la_ruka02.bmp` if available in `maps_dir` or `HD2_MAPS_DIR`."""
    d = maps_dir or os.environ.get("HD2_MAPS_DIR")
    out = {}
    if not d or not Path(d).exists():
        return out
    for name in ("la_ruka01.bmp", "la_ruka02.bmp"):
        for p in Path(d).iterdir():
            if p.name.lower() == name:
                out[name] = np.asarray(Image.open(p).convert("RGB"), float)
                break
    return out


def render_view(
    gun_4ds,
    tex_bmp,
    mode: str = "ortho",
    yaw: float = 180.0,
    pitch: float = 0.0,
    clip_base: str = None,
    frame: int = 0,
    with_hands: bool = False,
    models_dir=None,
    maps_dir=None,
    zoom: float = 1.0,
    center=None,
    W: int = 760,
    Hh: int = 540,
    lod: int = 0,
    fov: float = 65.0,
):
    """Render one view of a .4ds weapon (textured, optionally posed in `FPV_hands.4ds`)."""
    meshes = _load_4ds_meshes(gun_4ds, lod=lod)
    t_gun = np.asarray(Image.open(tex_bmp).convert("RGB"), float)

    if clip_base is not None:
        Q, _ = pose_clip(clip_base, frame, models_dir=models_dir)
        qlow = {k.lower(): v for k, v in Q.items()}
        G = qlow["fpv_weapon"]
        N = {}
        for name, (_, _, static_w) in meshes.items():
            N[name] = qlow.get(name.lower(), static_w @ G)
    else:
        Q = None
        N = {name: static_w for name, (_, _, static_w) in meshes.items()}
        if "fpv_weapon" in N:
            Gi = np.linalg.inv(N["fpv_weapon"])
            N = {k: v @ Gi for k, v in N.items()}

    if mode != "hip" and clip_base is not None:
        Gi = np.linalg.inv(Q["fpv_weapon"])
        N = {k: v @ Gi for k, v in N.items()}

    P, Tr, ti = [], [], []
    TX = [t_gun]
    n0 = 0
    for name, (v, f, _) in meshes.items():
        A = N[name]
        pos = (np.c_[v[:, :3], np.ones(len(v))] @ A)[:, :3]
        nrm = v[:, 3:6] @ A[:3, :3]
        P.append(np.c_[pos, nrm, v[:, 6:8]])
        Tr.append(f + n0)
        ti.append(np.zeros(len(f), int))
        n0 += len(v)

    if with_hands and Q is not None:
        Qh = Q if mode == "hip" else {k: v @ np.linalg.inv(Q["fpv_weapon"]) for k, v in Q.items()}
        hands_path = _find_ci(_default_models_dir(models_dir), "FPV_hands.4ds")
        hv, hf, hmt, htex = HD.points(Qh, path=str(hands_path))
        P.append(hv)
        Tr.append(hf + n0)
        ti.append(hmt)
        ht_map = _load_hand_textures(maps_dir=maps_dir)
        for tn in htex:
            TX.append(ht_map.get(tn.lower(), np.full((8, 8, 3), 160.0)))

    P = np.vstack(P)
    Tr = np.vstack(Tr)
    ti = np.concatenate(ti)

    S = 2
    w, h = W * S, Hh * S
    if mode == "hip":
        z = P[:, 2]
        fo = w / 2.0 / math.tan(math.radians(fov / 2.0))
        X = w / 2.0 + P[:, 0] / np.maximum(z, 0.01) * fo
        Y = h / 2.0 - P[:, 1] / np.maximum(z, 0.01) * fo
        per = 1.0 / np.maximum(z, 0.01)
        D = z
        Ld = np.array([-0.35, 0.80, -0.50])
    else:
        a, b = math.radians(yaw), math.radians(pitch)
        fwd = np.array([-math.cos(a) * math.cos(b), -math.sin(b), -math.sin(a) * math.cos(b)])
        rt = np.array([-math.sin(a), 0.0, math.cos(a)])
        up = np.cross(fwd, rt)
        up *= np.sign(up[1]) or 1.0
        X, Y, D = P[:, :3] @ rt, P[:, :3] @ up, P[:, :3] @ fwd
        gn = sum(len(v) for v, _, _ in meshes.values())
        s = min((w - 50) / max(np.ptp(X[:gn]), 1e-4), (h - 50) / max(np.ptp(Y[:gn]), 1e-4)) * zoom
        if center is not None:
            c = np.asarray(center, float)
            X0, Y0 = c @ rt, c @ up
        else:
            X0, Y0 = (X[:gn].max() + X[:gn].min()) / 2.0, (Y[:gn].max() + Y[:gn].min()) / 2.0
        X = w / 2.0 + (X - X0) * s
        Y = h / 2.0 - (Y - Y0) * s
        per = np.ones(len(P))
        Ld = -fwd * 0.55 + up * 0.75 + rt * 0.25

    Ld = Ld / np.linalg.norm(Ld)
    im = np.full((h, w, 3), (118.0, 128.0, 138.0))
    zb = np.full((h, w), 1e9)

    for a_tri, tk in zip(Tr, ti):
        if mode == "hip" and (P[a_tri, 2] < 0.02).any():
            continue
        x, y = X[a_tri], Y[a_tri]
        dd = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
        if abs(dd) < 1e-9 or x.max() < 0 or x.min() > w or y.max() < 0 or y.min() > h:
            continue
        x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 2, w)
        y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 2, h)
        gx, gy = np.meshgrid(np.arange(x0, x1), np.arange(y0, y1))
        if not gx.size:
            continue
        l0 = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / dd
        l1 = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / dd
        l = np.stack([l0, l1, 1.0 - l0 - l1], -1)
        q = l * per[a_tri]
        q /= np.maximum(q.sum(-1, keepdims=True), 1e-12)
        zz = q @ D[a_tri]
        k = (l >= 0).all(-1) & (zz < zb[gy, gx])
        if not k.any():
            continue
        t = TX[tk]
        th, tw = t.shape[:2]
        n = q @ P[a_tri, 3:6]
        n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-9
        u, vv = q @ P[a_tri, 6], q @ P[a_tri, 7]
        c = t[np.floor((vv % 1.0) * th).astype(int) % th, np.floor((u % 1.0) * tw).astype(int) % tw]
        c = c * (0.42 + 0.62 * np.clip(n @ Ld, 0, 1))[..., None]
        im[gy[k], gx[k]] = np.clip(c, 0, 255)[k]
        zb[gy[k], gx[k]] = zz[k]

    out = im.reshape(Hh, S, W, S, 3).mean((1, 3))
    if mode == "hip":
        out[Hh // 2, W // 2 - 8 : W // 2 + 9] = (255, 60, 60)
        out[Hh // 2 - 8 : Hh // 2 + 9, W // 2] = (255, 60, 60)
    return out.astype("u1")


def save_sheet(images: list, out_png, cols: int = 2):
    out_png = Path(out_png)
    rows = -(-len(images) // cols)
    h, w = images[0].shape[:2]
    sheet = Image.new("RGB", (w * cols, h * rows))
    for i, img in enumerate(images):
        sheet.paste(Image.fromarray(img), (i % cols * w, i // cols * h))
    out_png.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_png)

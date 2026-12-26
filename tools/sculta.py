"""sculta.py : run Sculta (https://github.com/wrong-nebula/sculta) and load parts in HD2 game axes.

Sculta axes: millimetres, +X to the muzzle, +Z up, +Y to the left.
HD2 game axes: metres, +X right, +Y up, +Z to the muzzle.
Part names drop trailing numeric suffixes (recv_2 -> recv).

Set SCULTA_EXE to override the executable path; otherwise `sculta` is resolved from PATH.
"""
import json
import os
import re
import shutil
import struct
import subprocess

import numpy as np

EXE = os.environ.get("SCULTA_EXE") or shutil.which("sculta") or "sculta"


def run(text, glb, png=None, view="iso", size=1400, exe=None):
    """Write `<glb>.sculta`, invoke Sculta headless, and return (returncode, combined_output)."""
    exe = exe or EXE
    sculta_src = glb[:-4] + ".sculta"
    with open(sculta_src, "w", newline="\n", encoding="utf-8") as f:
        f.write(text)
    cmd = [exe, "eval", "--scene", "--strict", "--no-fs", "--out", glb]
    if png:
        cmd += ["--render", png, "--view", view, "--size", str(size)]
    cmd.append(sculta_src)
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def load(glb, tol=2e-6):
    """Load a Sculta-exported .glb -> [(name, verts_m, tris)], welded and converted to HD2 axes."""
    with open(glb, "rb") as fp:
        b = fp.read()
    (n,) = struct.unpack_from("<I", b, 12)
    J = json.loads(b[20 : 20 + n])
    B = b[28 + n :]
    out = []

    def acc(i):
        a = J["accessors"][i]
        w = J["bufferViews"][a["bufferView"]]
        t = {5126: "f4", 5125: "u4", 5123: "u2", 5121: "u1"}[a["componentType"]]
        k = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
        assert not w.get("byteStride") or w["byteStride"] == k * int(t[1])
        off = w.get("byteOffset", 0) + a.get("byteOffset", 0)
        return np.frombuffer(B, "<" + t, a["count"] * k, off).reshape(-1, k)

    for r in J["nodes"]:
        if "mesh" not in r:
            continue
        assert "matrix" not in r, r
        V, F, m = [], [], 0
        for p in J["meshes"][r["mesh"]]["primitives"]:
            v = acc(p["attributes"]["POSITION"]).astype(float)
            V.append(v)
            F.append(acc(p["indices"]).reshape(-1, 3).astype(int) + m)
            m += len(v)
        x, y, z, w = r.get("rotation", (0, 0, 0, 1))
        Q = np.array([
            [1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w)],
            [2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
            [2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y)],
        ])
        v = (np.vstack(V) * r.get("scale", (1, 1, 1))) @ Q.T + r.get("translation", (0, 0, 0))
        f = np.vstack(F)
        _, i, j = np.unique(np.round(v / tol).astype(np.int64), axis=0, return_index=True, return_inverse=True)
        j = j.reshape(-1)
        v, f = v[i][:, [2, 1, 0]], j[f][:, ::-1]
        f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 2] != f[:, 0])]
        f = f[np.linalg.norm(np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]]), axis=1) > 1e-13]
        _, u = np.unique(np.sort(f, axis=1), axis=0, return_index=True)
        f = f[np.sort(u)]
        out.append((re.sub(r"_\d+$", "", r["name"]), v, f))
    return out


def normals(v, f, deg=50.0):
    """Area-weighted corner normals over faces meeting at less than `deg` degrees."""
    v = np.asarray(v, float)
    f = np.asarray(f, int)
    c = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
    A = np.linalg.norm(c, axis=1)
    n = c / np.maximum(A, 1e-30)[:, None]
    vi = f.ravel()
    fi = np.repeat(np.arange(len(f)), 3)
    o = np.argsort(vi, kind="stable")
    s = np.searchsorted(vi[o], np.arange(len(v) + 1))
    R = np.zeros((len(vi), 3))
    lim = np.cos(np.radians(deg))
    for i in range(len(v)):
        q = o[s[i] : s[i + 1]]
        if len(q):
            t = fi[q]
            u, k = np.unique(t, return_inverse=True)
            w = (n[u] @ n[u].T > lim) * A[u]
            m = w @ n[u]
            R[q] = (m / np.maximum(np.linalg.norm(m, axis=1), 1e-30)[:, None])[k.reshape(-1)]
    return R.reshape(-1, 3, 3)

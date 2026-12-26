"""hands.py : skin HD2's first-person hands (`FPV_hands.4ds`) for offline grip-fit previews.

Self-contained LS3D v41 singlemesh reader + two-bone linear blend skinning matching
the game's `singlemesh` deformation.

Usage:
    import hands
    verts, faces, mat_ids, tex_names = hands.points(bone_world_matrices, path="path/to/FPV_hands.4ds")
"""
import os
import struct

import numpy as np

_CACHE = {}

_MTL_REFLECTIONTEX = 1 << 19
_MTL_DIFFUSETEX_ANIM = 1 << 26
_MTL_OPACITYTEX = 1 << 30
_MTL_OWN_ALPHA = 0x01000000 | 0x20000000 | 0x80000000


class _Reader:
    def __init__(self, data: bytes):
        self.d = data
        self.p = 0

    def take(self, fmt: str):
        v = struct.unpack_from("<" + fmt, self.d, self.p)
        self.p += struct.calcsize("<" + fmt)
        return v if len(v) > 1 else v[0]

    def skip(self, n: int):
        self.p += n

    def s8(self) -> str:
        n = self.take("B")
        s = self.d[self.p : self.p + n].decode("latin-1")
        self.p += n
        return s


def _parse_singlemesh_4ds(data: bytes):
    """Parse a singlemesh .4ds (e.g. FPV_hands.4ds) -> (verts, faces, mat_ids, par, inv, vj, names, tex)."""
    r = _Reader(data)
    assert r.d[:4] == b"4DS\x00", "not a .4ds file"
    r.p = 4
    ver = r.take("H")
    assert ver == 41, f"unsupported .4ds version {ver}"
    r.skip(8)  # FILETIME

    # Materials
    tex = []
    for _ in range(r.take("H")):
        flags = r.take("I")
        r.skip(4 * 16 + 4 + 4)  # RGBA colours + shininess + opacity
        if flags & _MTL_REFLECTIONTEX:
            r.skip(4)
            r.s8()
        diff = r.s8()
        if diff and (flags & _MTL_OPACITYTEX) and not (flags & _MTL_OWN_ALPHA):
            r.s8()
        if flags & _MTL_DIFFUSETEX_ANIM:
            r.skip(2 + 16)
        tex.append(diff)

    # Nodes: node 0 is the skinned singlemesh; joint nodes carry (joint_id, name)
    n_nodes = r.take("H")
    lods = None
    nb = 0
    par = inv = vj = None
    names = None

    for idx in range(n_nodes):
        ftype = r.take("B")
        if ftype == 1:  # visual
            vtype = r.take("B")
            r.skip(2)  # visual_flags
        else:
            vtype = None
        parent = r.take("H")
        r.skip(45)  # pos(12) + scale(12) + rot(16) + culling(1) + unk(4)
        nm = r.s8()
        r.s8()  # user props

        if idx == 0:
            assert ftype == 1 and vtype == 2 and parent == 0, "expected root singlemesh at node 0"
            assert r.take("H") == 0, "expected non-instanced singlemesh"
            lods = []
            for _ in range(r.take("B")):
                r.skip(4)  # distance
                ex = r.take("I")
                nv = r.take("H")
                v = np.frombuffer(data, "<f4", nv * 8, r.p).reshape(-1, 8).astype(float)
                r.skip(nv * 32 + ex * nv * 4)
                F, M = [], []
                for _ in range(r.take("B")):
                    nf = r.take("H")
                    F.append(np.frombuffer(data, "<u2", nf * 3, r.p).reshape(-1, 3).astype(int))
                    r.skip(nf * 6)
                    M.append(np.full(nf, r.take("H")))
                lods.append((v, np.vstack(F), np.concatenate(M)))
            nb = r.take("B")
            r.skip(32)
            par = np.frombuffer(data, "u1", nb, r.p).astype(int)
            r.skip(nb)
            inv_list = []
            for _ in range(nb):
                inv_list.append(np.frombuffer(data, "<f4", 16, r.p).reshape(4, 4).astype(float))
                r.skip(96)
            inv = np.array(inv_list)
            k = r.take("I")
            vj = np.frombuffer(data, "u1", 2 * k, r.p).reshape(-1, 2).astype(int)
            r.skip(2 * k)
            # Skip any remaining LOD vertex-joint tables if n_lods > 1
            for _ in range(len(lods) - 1):
                r.skip(r.take("I") * 2)
            names = [None] * nb
        elif ftype == 10:  # joint
            jid = r.take("I")
            if names is not None and 0 <= jid < nb:
                names[jid] = nm
        elif ftype == 6:  # dummy
            r.skip(24)  # bounding box
        else:
            raise NotImplementedError(f"Unexpected frame type {ftype} in singlemesh file")

    assert names and all(names), "missing joint names in singlemesh"
    return (*lods[0], par, inv, vj, names, tex)


def load(path=None):
    """Load and cache `FPV_hands.4ds`."""
    path = path or os.environ.get("HD2_HANDS_4DS") or "FPV_hands.4ds"
    key = os.path.abspath(path)
    if key not in _CACHE:
        with open(key, "rb") as fp:
            _CACHE[key] = _parse_singlemesh_4ds(fp.read())
    return _CACHE[key]


def points(N, path=None):
    """Return skinned (verts_8col, faces, mat_ids, tex_names) for bone world matrices `N`."""
    v, f, mt, par, inv, vj, names, tex = load(path)
    low = {k.lower(): k for k in N}
    M = np.array([np.eye(4)] + [inv[i] @ N[low[n.lower()]] for i, n in enumerate(names)])
    k = len(vj)
    j, w = vj[:, 0], vj[:, 1] / 256.0
    pj = np.r_[0, par][j]
    A = M[j] * (1.0 - w)[:, None, None] + M[pj] * w[:, None, None]
    o = v.copy()
    o[:k, :3] = np.einsum("ni,nij->nj", np.c_[v[:k, :3], np.ones(k)], A)[:, :3]
    o[:k, 3:6] = np.einsum("ni,nij->nj", v[:k, 3:6], A[:, :3, :3])
    return o, f, mt, tex

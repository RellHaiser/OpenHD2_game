"""paint.py : paint a 24-bit BMP diffuse texture from baked Cycles maps (.npz) and a weapon script's paint().

Runs the weapon script's `paint(pos, nrm, ids, names, AO, edge, noise)` on the 2x supersampled maps
produced by `tools/bake.py`, bleeds colours 10 px across UV seams, downsamples 2x, and writes an
uncompressed 24-bit BMP.

Usage:
    python tools/paint.py <gun.py> <maps.npz> <out.bmp>
"""
import math
import os
import struct
import sys
from pathlib import Path

import numpy as np

_PDIR = str(Path(__file__).resolve().parent)
if _PDIR not in sys.path:
    sys.path.insert(0, _PDIR)


def noise(p, s, seed=0):
    """Deterministic 3D value noise at frequency `s`."""
    p = p.astype("f4")
    q = p * s
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    r = 0
    for c in range(8):
        o = np.array([c & 1, c >> 1 & 1, c >> 2])
        h = (i + o) @ np.array([374761393, 668265263, 1274126177]) + seed * 987
        h = (h ^ (h >> 13)) * 1103515245 & 0xFFFFFFFF
        h = ((h ^ (h >> 16)) & 0xFFFF) / 65535
        r = r + h * np.prod(np.where(o, f, 1 - f), axis=-1)
    return r


def main():
    if len(sys.argv) < 4:
        sys.exit("Usage: python tools/paint.py <gun.py> <maps.npz> <out.bmp>")
    gun_py, maps_npz, out_bmp = sys.argv[1:4]
    gun_py = os.path.abspath(gun_py)
    z = np.load(maps_npz)

    NS = dict(np=np, math=math, os=os, sys=sys, a=[gun_py], __file__=gun_py)
    names = [str(n) for n in z["names"]]
    for k in ("loft", "cyl", "slab", "box", "tube"):
        NS[k] = lambda *q, **w: None
    with open(gun_py, encoding="utf-8") as fp:
        exec(compile(fp.read(), gun_py, "exec"), NS)

    m = z["mask"].copy()
    col = np.zeros((*m.shape, 3))
    col[m] = NS["paint"](
        z["pos"].astype(float),
        z["nrm"].astype(float),
        z["ids"],
        names,
        z["AO"].astype(float),
        z["edge"].astype(float),
        noise,
    )

    # Bleed colours 10 px past UV island seams to prevent dark mip/filtering fringes
    for _ in range(10):
        s = np.zeros_like(col)
        w = np.zeros(m.shape)
        for d in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            s += np.roll(col * m[..., None], d, (0, 1))
            w += np.roll(m, d, (0, 1))
        n_fill = ~m & (w > 0)
        col[n_fill] = s[n_fill] / w[n_fill][:, None]
        m |= n_fill

    if "FLAT" in NS:
        q = int(m.shape[0] * 0.97)
        col[: m.shape[0] - q, q:] = NS["FLATCOL"]
        m[: m.shape[0] - q, q:] = True

    S = m.shape[0] // 2
    o = np.clip(col.reshape(S, 2, S, 2, 3).mean((1, 3)), 0, 255).astype("u1")
    b = o[::-1, :, ::-1].tobytes()
    Path(out_bmp).parent.mkdir(parents=True, exist_ok=True)
    with open(out_bmp, "wb") as fp:
        fp.write(
            b"BM"
            + struct.pack(
                "<IHHIIiiHHIIiiII",
                54 + len(b), 0, 0, 54, 40, S, S, 1, 24, 0, len(b), 2835, 2835, 0, 0,
            )
            + b
        )
    print(f"PAINTED {out_bmp} ({S}x{S}, mean brightness={o.mean()/255:.3f})")


if __name__ == "__main__":
    main()

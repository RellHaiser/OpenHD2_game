"""surf.py : procedural DX8 diffuse shading helpers for HD2 weapon textures.

Bakes mottled bluing/oil patina, organically broken convex-edge wear, directional scratches,
crevice grime, studio softbox specular sheen (for HD2's non-PBR DX8 renderer), machined bare
steel, oiled walnut with rings/pores, and arsenal rollmarks into a single diffuse BMP.

Points are in metres; output colours are in [0, 255] RGB.
"""
import math
import os
from concurrent.futures import ThreadPoolExecutor

import numpy as np


def cells(p, s):
    i = np.floor(p / s).astype(np.int64) + 2048
    return (i[:, 0] << 26) | (i[:, 1] << 13) | i[:, 2]


def near(p, A, B, reach):
    """For every point, distance to the nearest segment A-B (clamped at `reach`) and segment index."""
    s = reach
    k = cells(p, s)
    o = np.argsort(k, kind="stable")
    ks = k[o]
    L = np.linalg.norm(B - A, axis=1)
    m = np.maximum(1, np.ceil(L / s).astype(int))
    seg = np.repeat(np.arange(len(A)), m)
    t = (np.arange(len(seg)) - np.repeat(np.cumsum(m) - m, m) + 0.5) / m[seg]
    q = A[seg] + (B - A)[seg] * t[:, None]
    D = np.full(len(p), reach, "f4")
    S = np.full(len(p), -1)
    of = np.array([(a, b, c) for a in (-1, 0, 1) for b in (-1, 0, 1) for c in (-1, 0, 1)])
    for w in of:
        c = cells(q + w * s, s)
        a, b = np.searchsorted(ks, c), np.searchsorted(ks, c, "right")
        n = b - a
        h = n > 0
        a, n, g = a[h], n[h], seg[h]
        if not len(n):
            continue
        for lo in range(0, len(n), 200000):
            a1, n1, g1 = a[lo : lo + 200000], n[lo : lo + 200000], g[lo : lo + 200000]
            i = np.repeat(a1 - (np.cumsum(n1) - n1), n1) + np.arange(n1.sum())
            i = o[i]
            j = np.repeat(g1, n1)
            u = B[j] - A[j]
            v = p[i] - A[j]
            r = np.clip((v * u).sum(1) / np.maximum((u * u).sum(1), 1e-18), 0, 1)
            d = np.linalg.norm(v - u * r[:, None], axis=1).astype("f4")
            z = np.argsort(-d, kind="stable")
            i, d, j = i[z], d[z], j[z]
            e = d < D[i]
            i, d, j = i[e], d[e], j[e]
            D[i] = d
            S[i] = j
    return D, S


def edges(H, P, p, deg=24, reach=0.0014):
    """Distance (metres, clamped at `reach`) from points `p` to the nearest convex edge of parts `P`."""
    A, B = [], []
    for q in P:
        f = np.array([[t[0], t[i], t[i + 1]] for t in q.f for i in range(1, len(t) - 1)])
        v = np.asarray(q.v, float)
        c = np.cross(v[f[:, 1]] - v[f[:, 0]], v[f[:, 2]] - v[f[:, 0]])
        a = np.linalg.norm(c, axis=1)
        f, c = f[a > 1e-13], c[a > 1e-13]
        if np.einsum("ij,ij->i", v[f[:, 0]] - v.mean(0), c[:]).sum() < 0:
            c = -c
        c /= np.linalg.norm(c, axis=1, keepdims=True)
        e = np.sort(np.vstack([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), axis=1)
        t = np.tile(np.arange(len(f)), 3)
        o = np.lexsort((e[:, 1], e[:, 0]))
        e, t = e[o], t[o]
        s = np.where((e[1:] == e[:-1]).all(1))[0]
        n0, n1 = c[t[s]], c[t[s + 1]]
        far = v[f[t[s + 1]]].mean(1) - v[e[s]].mean(1)
        ok = ((n0 * n1).sum(1) < math.cos(math.radians(deg))) & ((n0 * far).sum(1) < 0)
        A.append(v[e[s][ok, 0]])
        B.append(v[e[s][ok, 1]])
    A, B = np.vstack(A), np.vstack(B)
    return near(p, A, B, reach)[0]


def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def put(c, k, v):
    c[k] = v


def scratches(p, n, m, count, seed, lo, hi, width, along=0.75):
    """0..1 mask of thin straight scratches lying along the surface."""
    r = np.random.default_rng(seed)
    I = np.flatnonzero(m)
    if not len(I):
        return np.zeros(len(p), float)
    i = r.choice(I, count)
    nn = n[i] / np.maximum(np.linalg.norm(n[i], axis=1), 1e-9)[:, None]
    d = r.normal(size=(count, 3)) * (0.5, 0.5, 1.0) + np.array([0, 0, 1.0]) * r.choice([-1, 1], count)[:, None] * along * 2.0
    d -= nn * (d * nn).sum(1)[:, None]
    d /= np.linalg.norm(d, axis=1)[:, None] + 1e-9
    L = r.uniform(lo, hi, count)
    A, B = p[i] - d * L[:, None] / 2.0, p[i] + d * L[:, None] / 2.0
    D, S = near(p, A, B, width * 2.5)
    s = np.where(S >= 0, np.clip(1.25 - D / width, 0, 1), 0.0)
    k = S >= 0
    s[k] *= ((n[k] * nn[S[k]]).sum(1) > 0.92) * r.uniform(0.35, 1.0, count)[S[k]]
    return s * m


def _studio_spec(n, rough):
    """Baked soft studio softbox key + rim specular for HD2's non-PBR DX8 renderer."""
    nn = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    L1 = np.array([-0.28, 0.88, 0.38])
    L1 /= np.linalg.norm(L1)
    L2 = np.array([0.42, 0.80, -0.42])
    L2 /= np.linalg.norm(L2)
    h1 = np.clip(nn @ L1, 0.0, 1.0)
    h2 = np.clip(nn @ L2, 0.0, 1.0)
    broad = (h1 ** 5.0) * 0.55 + (h2 ** 5.0) * 0.25
    crisp = (h1 ** 22.0) * 0.70 + (h2 ** 18.0) * 0.30
    return broad * (1.0 - 0.45 * rough) + crisp * (1.0 - 0.70 * rough)


def metal(c, p, n, AO, d, noise, m, sheen=1.0, nicks=1.0, wear=1.0):
    """Finished gunmetal: multi-scale bluing/oil patina, organically broken silver edge wear,
    machining grain, directional scratches, crevice grime, and baked overhead studio specular.
    `nicks`: how strong the bright specks are, less for a surface close to the eye. `wear`: the same for the worn edges."""
    macro = noise(p * (1.0, 1.0, 0.55), 26, 15)
    big = noise(p, 48, 0)
    mid = noise(p, 165, 1)
    fine = noise(p, 620, 2)
    grit = noise(p, 2400, 3)
    brush = noise(p * (1.0, 1.0, 0.08), 1600, 19)
    mm = d * 1e3

    # 1. Multi-scale mottled bluing / oil patina
    patina = 0.78 + 0.34 * macro + 0.18 * big + 0.10 * mid + 0.08 * (brush - 0.5) + 0.06 * (grit - 0.5)
    c = c * patina[:, None]
    oil_warm = ss(0.55, 0.86, 0.6 * macro + 0.4 * noise(p, 95, 21)) * m
    c = c * (1.0 - 0.26 * oil_warm[:, None]) + np.array([62.0, 52.0, 44.0]) * (0.26 * oil_warm[:, None])
    rub_cool = ss(0.54, 0.85, noise(p * (1.0, 1.0, 0.5), 68, 5)) * m
    c = c + rub_cool[:, None] * np.array([12.0, 13.0, 14.5])

    # 2. Soft handling rub halo + organically chipped bright steel edge wear
    rub = ss(1.35, 0.12, mm) * (0.30 + 0.70 * ss(0.25, 0.75, mid)) * m
    c = c * (1.0 - 0.32 * rub[:, None]) + np.array([112.0, 115.0, 120.0]) * (0.32 * rub[:, None])

    wid = 0.14 + 0.55 * ss(0.30, 0.82, 0.55 * mid + 0.45 * fine)
    chip_mask = ss(0.22, 0.54, 0.48 * big + 0.32 * noise(p, 280, 12) + 0.20 * fine)
    worn = ss(wid + 0.18, wid - 0.05, mm) * chip_mask * m
    bright = np.array([186.0, 189.0, 192.0]) * (0.80 + 0.32 * grit)[:, None]
    worn = worn * wear
    c = c * (1.0 - 0.82 * worn[:, None]) + bright * (0.82 * worn[:, None])

    # 3. Directional scratches & small bright nicks
    s1 = scratches(p, n, m, 480, 3, 0.003, 0.018, 0.00012)
    s2 = scratches(p, n, m, 950, 4, 0.0012, 0.006, 0.00009, 0.35)
    sc = np.clip(s1 * 0.60 + s2 * 0.45, 0.0, 1.0)
    c = c * (1.0 - 0.62 * sc[:, None]) + np.array([142.0, 144.0, 146.0]) * (0.62 * sc[:, None])
    nick = (noise(p, 880, 8) > 0.865) & (noise(p, 95, 9) > 0.58) & m
    c[nick] = c[nick] * (1.0 - 0.55 * nicks) + np.array([150.0, 148.0, 144.0]) * 0.55 * nicks

    # 4. Warm oxide/rust hint & deep oily carbon grime in crevices
    ru = ss(0.62, 0.88, 0.55 * noise(p, 92, 7) + 0.45 * noise(p, 410, 10)) * (0.30 + 0.70 * ss(1.3, 0.2, mm)) * m
    c = c * (1.0 - 0.45 * ru[:, None]) + np.array([96.0, 62.0, 40.0]) * (0.45 * ru[:, None])
    dirt = ss(0.60, 0.16, AO) * m
    c = c * (1.0 - 0.42 * dirt[:, None]) + np.array([18.0, 16.0, 14.0]) * (0.42 * dirt[:, None])

    # 5. Baked studio lighting + roughness-modulated metallic specular sheen
    rough = np.clip(0.32 + 0.48 * (1.0 - rub_cool) - 0.28 * worn + 0.25 * dirt, 0.08, 0.92)
    spec = _studio_spec(n, rough) * sheen * np.clip(AO, 0.0, 1.0) ** 1.2
    ao_term = (0.24 + 0.76 * np.clip(AO, 0.0, 1.0) ** 1.30) * (0.94 + 0.24 * np.clip(n[:, 1], -0.6, 1.0))
    lit = c * ao_term[:, None] + (spec * 46.0)[:, None] * np.array([0.95, 0.97, 1.02])
    return np.where(m[:, None], lit, c)


def bare(p, n, AO, d, noise):
    """Bright machined/brushed steel: lengthwise lathe grain, edge sparkle, baked metallic sheen."""
    l = noise(p * (1.0, 1.0, 0.03), 2600, 3)
    b = noise(p, 120, 1)
    ao_t = 0.28 + 0.72 * np.clip(AO, 0.0, 1.0) ** 1.15
    spec = _studio_spec(n, np.full(len(p), 0.25)) * np.clip(AO, 0.0, 1.0)
    col = np.array([164.0, 165.0, 162.0]) * ((0.76 + 0.24 * l + 0.16 * b) * ao_t)[:, None]
    col += (ss(0.40, 0.05, d * 1e3) * 34.0 + spec * 52.0)[:, None]
    return col


def walnut(p, n, AO, d, noise, axis, off, seed):
    """Oiled walnut: lengthwise growth rings, dark streaks, pores, warm amber edge wear, satin sheen."""
    a = np.array(axis, float)
    a /= np.linalg.norm(a)
    u = np.array([1.0, 0, 0])
    w = np.cross(a, u)
    q = np.stack([p @ u, p @ w, p @ a], -1)
    slow = noise(q * (1, 1, 0.22), 30, seed) - 0.5
    wob = noise(q * (1, 1, 0.16), 95, seed + 1) - 0.5
    r = np.hypot(q[:, 0] - off[0], (q[:, 1] - off[1]) * 0.8) + slow * 0.011 + wob * 0.0030 + q[:, 2] * 0.010
    f = r * 260.0 + 1.6 * noise(q * (1, 1, 0.10), 60, seed + 7)
    ring = f - np.floor(f)
    band = ss(0, 0.72, ring) * ss(1, 0.90, ring)
    streak = noise(q * (1, 1, 0.05), 210, seed + 2)
    fibre = noise(q * (1, 1, 0.022), 1500, seed + 3)
    tone = noise(q * (1, 1, 0.35), 17, seed + 4)
    c = (
        np.array([118.0, 70.0, 40.0])
        * (1.0 - (0.06 + 0.22 * noise(q * (1, 1, 0.12), 48, seed + 6))[:, None] * band[:, None])
        * (0.72 + 0.42 * tone + 0.34 * (streak - 0.5) + 0.22 * (fibre - 0.5))[:, None]
    )
    c = c * (1.0 - 0.36 * ss(0.56, 0.84, streak)[:, None] * np.array([0.8, 1.0, 1.1]))
    pore = ss(0.70, 0.82, noise(q * (1, 1, 0.045), 2100, seed + 5)) * (0.45 + 0.55 * band)
    c *= (1.0 - 0.40 * pore)[:, None]
    mm = d * 1e3
    e = ss(1.2, 0.1, mm) * ss(0.28, 0.72, noise(p, 200, 1)) * 0.36
    c = c * (1.0 - e[:, None]) + np.array([168.0, 114.0, 70.0]) * e[:, None]
    dent = scratches(p, n, np.ones(len(p), bool), 180, seed, 0.002, 0.013, 0.00014, 0.5)
    c *= (1.0 - 0.34 * dent)[:, None]
    grime = ss(0.80, 0.32, AO)
    c = c * (1.0 - 0.48 * grime[:, None]) + np.array([26.0, 17.0, 11.0]) * (0.48 * grime[:, None])
    spec = _studio_spec(n, np.full(len(p), 0.55)) * np.clip(AO, 0.0, 1.0)
    return (
        c * ((0.32 + 0.68 * np.clip(AO, 0.0, 1.0) ** 1.15) * (0.95 + 0.18 * n[:, 1]))[:, None]
        + (spec * 18.0)[:, None] * np.array([1.05, 0.90, 0.72])
    )


def _find_bold_font():
    for path in (
        "C:/Windows/Fonts/arialbd.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    ):
        if os.path.exists(path):
            return path
    return None


def stamp(text, u, v, ratio, font_path=None):
    """Rasterise `text` over the unit square [0, 1]^2 (aspect `ratio` = w/h); returns 0..1 mask."""
    from PIL import Image, ImageDraw, ImageFont

    h = 160
    w = max(8, int(h * abs(ratio)))
    im = Image.new("L", (w, h))
    dr = ImageDraw.Draw(im)
    fp = font_path or _find_bold_font()
    size = 150
    F = None
    b = (0, 0, w, h)
    if fp:
        while size > 12:
            F = ImageFont.truetype(fp, size)
            b = dr.textbbox((0, 0), text, font=F)
            if b[2] - b[0] <= w * 0.98 and b[3] - b[1] <= h * 0.9:
                break
            size -= 4
    else:
        F = ImageFont.load_default()
        b = dr.textbbox((0, 0), text, font=F)
    dr.text(((w - b[2] + b[0]) / 2 - b[0], (h - b[3] + b[1]) / 2 - b[1]), text, font=F, fill=255)
    t = np.asarray(im) / 255.0
    u, v = np.asarray(u, float), np.asarray(v, float)
    return t[np.clip((v * h).astype(int), 0, h - 1), np.clip((u * w).astype(int), 0, w - 1)]


def par(noise, n=8):
    """Evaluate `noise` across `n` worker threads for large point clouds."""
    def f(p, s, seed=0):
        if len(p) < 200000:
            return noise(np.asarray(p), s, seed)
        with ThreadPoolExecutor(n) as e:
            return np.concatenate(list(e.map(lambda q: noise(q, s, seed), np.array_split(p, n * 4))))

    return f

"""shapes.py : 2D outline, bevel-inset, ear-clip triangulation, and mesh helpers for weapon scripts.

Importable standalone (for Sculta bevel insets via `inset()`) or inside `tools/bake.py`.
Game axes: +X right, +Y up, +Z forward (to the muzzle), metres.
"""
import math
import numpy as np


def simp(q, tol):
    """Simplify a closed 2D outline: drop corners within `tol` of the straight segment."""
    if tol <= 0 or len(q) < 5:
        return list(q)
    P = np.array(q, float)

    def dp(a, b):
        if b - a < 2:
            return [a]
        d = P[b] - P[a]
        l = np.hypot(*d) + 1e-9
        e = np.abs(d[0] * (P[a + 1 : b, 1] - P[a, 1]) - d[1] * (P[a + 1 : b, 0] - P[a, 0])) / l
        j = int(e.argmax())
        return dp(a, a + 1 + j) + dp(a + 1 + j, b) if e[j] > tol else [a]

    far = int(np.hypot(*(P - P[0]).T).argmax())
    P = np.vstack([P, P[:1]])
    return [tuple(P[i]) for i in dp(0, far) + dp(far, len(P) - 1)]


def inset(p, d):
    """Inset a closed 2D outline `p` inward by distance `d` (shrinking locally on short edges)."""
    p = np.array(p, float)
    e = np.roll(p, -1, 0) - p
    e /= np.linalg.norm(e, axis=1, keepdims=True) + 1e-12
    s = np.sign(np.sum(p[:, 0] * np.roll(p[:, 1], -1) - np.roll(p[:, 0], -1) * p[:, 1]))
    n = np.c_[-e[:, 1], e[:, 0]] * s
    a, b = np.roll(n, 1, 0), n
    m = a + b
    m /= np.linalg.norm(m, axis=1, keepdims=True) + 1e-12
    m /= np.maximum(0.55, (m * b).sum(1))[:, None]
    D = np.full(len(p), float(d))
    for _ in range(40):
        q = p + m * D[:, None]
        bad = ((np.roll(q, -1, 0) - q) * e).sum(1) < 0.15 * np.linalg.norm(np.roll(p, -1, 0) - p, axis=1)
        if not bad.any():
            break
        D[bad | np.roll(bad, 1)] *= 0.75
    return q


def tris(p):
    """Ear-clip triangulate a simple concave 2D polygon (preserves hollows such as trigger guards)."""
    P = [tuple(q) for q in p]
    n = len(P)
    I = list(range(n))
    cr = lambda a_, b, c: (b[0] - a_[0]) * (c[1] - a_[1]) - (b[1] - a_[1]) * (c[0] - a_[0])
    if sum(P[i][0] * P[(i + 1) % n][1] - P[(i + 1) % n][0] * P[i][1] for i in range(n)) < 0:
        I = I[::-1]
    o = []
    while len(I) > 3:
        best = None
        for j in range(len(I)):
            i, k, l = I[j - 1], I[j], I[(j + 1) % len(I)]
            A = cr(P[i], P[k], P[l])
            if A <= 1e-12 or any(
                cr(P[i], P[k], P[q]) >= -1e-12
                and cr(P[k], P[l], P[q]) >= -1e-12
                and cr(P[l], P[i], P[q]) >= -1e-12
                for q in I
                if q not in (i, k, l)
            ):
                continue
            d = lambda u, v: (P[u][0] - P[v][0]) ** 2 + (P[u][1] - P[v][1]) ** 2
            g = A / max(d(i, k), d(k, l), d(l, i))
            if best is None or g > best[0]:
                best = (g, j, [i, k, l])
        assert best, "outline crosses itself"
        o.append(best[2])
        I.pop(best[1])
    return o + [I]


def arc(cx, cy, r, a0, a1, n):
    """Sample a 2D circular arc from angle a0 to a1 degrees."""
    return [
        (cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
         cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n)))
        for i in range(n + 1)
    ]


def turned(p, n, deg, o=(0, 0)):
    """Rotate vertex positions `p` and normals `n` around the X axis at (z, y) = `o`."""
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    q = np.array(p, float)
    m = np.array(n, float)
    z, y = q[:, 2] - o[0], q[:, 1] - o[1]
    q[:, 2] = z * c - y * s + o[0]
    q[:, 1] = z * s + y * c + o[1]
    z, y = m[:, 2].copy(), m[:, 1].copy()
    m[:, 2] = z * c - y * s
    m[:, 1] = z * s + y * c
    return q, m


def inpoly(px, py, q):
    """Boolean mask of points inside a closed 2D polygon `q`."""
    r = np.zeros(np.shape(px), bool)
    for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]):
        c = (y0 > py) != (y1 > py)
        r ^= c & (px < (x1 - x0) * (py - y0) / ((y1 - y0) or 1e-9) + x0)
    return r


def lined(px, py, q, w):
    """Boolean mask of points within distance `w` of a closed 2D polyline `q`."""
    d = np.full(np.shape(px), 1e9)
    for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]):
        dx, dy = x1 - x0, y1 - y0
        t = np.clip(((px - x0) * dx + (py - y0) * dy) / (dx * dx + dy * dy + 1e-9), 0, 1)
        d = np.minimum(d, np.hypot(px - x0 - t * dx, py - y0 - t * dy))
    return d < w

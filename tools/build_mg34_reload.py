"""Builds the MG 34's first-person reload, #FPVmg34Reload.5DS, for the model that tools/build_mg34.py makes.

    python tools/build_mg34_reload.py --game MODELS --out DIR

--game  the unpacked game's models: the arms come from the Degtyarev's reload (#FPVDektReload.5DS)
--out   gets Models/#FPVmg34Reload.5DS

The Degtyarev's hand carries a pan that lies on top of the gun. The MG 34's drum hangs at its left side, lower and further
back, out of the picture. So here the gun comes up and rolls to show that side, and the left hand holds the drum by
its outer side: it takes the empty one off, brings a full one, hooks it in and strikes it home. The hits are at the frames
where the sound (mg34_r.wav) has them: 15 and 21 (off), 54 (in), 66 and 71 (struck home).

Positions are in metres, x right, y up, z forward; "gun space" is that of the frame fpv_weapon. 25 frames a second.
"""
import argparse
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hd2_5ds as h      # noqa: E402

NAME = 'mg34'
FRAMES = 100                                    # as the slowed Degtyarev reload it replaces
GRIP_FRAME = 11                                 # of the donor's reload: the left hand flat under the pan
MAGAZINE = (0.0014, 0.0253, 0.0979)             # the frame `magazine` in gun space (build_mg34.py), turned half around y
DRUM, DRUM_RADIUS = (-0.0946, -0.0277, -0.082), 0.068   # the drum in gun space, its axis along z

# The donor's left palm in the space of `Bip01 L Hand`: its middle, the way it faces, the way the fingers point.
PALM, PALM_UP, PALM_FORWARD, PALM_THICK = (0.0456, -0.0048, -0.0011), (0.022, -0.010, 1.0), (0.994, -0.104, -0.023), 0.016
# How it holds the drum, in gun space.
HOLD_UP, HOLD_FORWARD = (0.67, 0.74, 0.0), (0.12, 0.10, 0.95)

# The gun: frame, position, roll (the top to the right), pitch (muzzle up), yaw (muzzle right) in degrees.
IDLE = (0.052, -0.168, 0.387, 0, 0, 0)
SHOWN = (0.075, -0.150, 0.500, 26, 5, 8)
GUN = [(0, *IDLE), (11, *SHOWN), (76, *SHOWN), (90, *IDLE), (99, *IDLE)]
KICKS = ((15, 0.004, 1.5), (21, -0.005, -2.0), (54, 0.008, 2.5), (66, 0.005, 1.8), (71, 0.006, 2.0))   # frame, to the right, roll
# The drum's way from its place, in gun space; then its roll about its own axis.
AWAY = (-0.34, -0.42, -0.20, -35)
DRUM_WAY = [(0, 0, 0, 0, 0), (15, 0, 0, 0, 0), (18, -0.006, 0.002, 0, -5), (21, -0.030, -0.004, -0.004, -8),
            (25, -0.120, -0.070, -0.040, -16), (31, *AWAY), (41, *AWAY), (46, -0.150, -0.100, -0.050, -14),
            (50, -0.055, -0.014, -0.006, -7), (53, -0.014, 0, 0, -3), (54, 0, 0, 0, 0), (99, 0, 0, 0, 0)]
# The hand's, before and after it holds the drum.
HAND_WAY = [(0, -0.25, -0.45, -0.25, 0), (7, -0.120, -0.140, -0.080, 0), (11, -0.030, -0.022, -0.010, 0), (13, 0, 0, 0, 0)]
HAND_BACK = [(57, 0, 0, 0, 0), (61, -0.048, -0.026, -0.010, -6), (63, -0.050, -0.028, -0.010, -6), (66, 0, 0, 0, 0),
             (68, -0.034, -0.018, -0.005, -4), (71, 0, 0, 0, 0), (75, -0.070, -0.070, -0.030, 0),
             (84, -0.25, -0.45, -0.25, 0), (99, -0.25, -0.45, -0.25, 0)]


# ---- vectors and 3x3 matrices; vectors are rows (v * M), a place is (rotation, position) ----
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def add(a, b): return [x + y for x, y in zip(a, b)]
def sub(a, b): return [x - y for x, y in zip(a, b)]
def turn(v, m): return [dot(v, [m[i][j] for i in range(3)]) for j in range(3)]
def mul(a, b): return [turn(r, b) for r in a]
def flip(m): return [[m[j][i] for j in range(3)] for i in range(3)]
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]


def unit(v):
    n = math.sqrt(dot(v, v))
    return [x / n for x in v]


def below(child, parent):
    return mul(child[0], parent[0]), add(turn(child[1], parent[0]), parent[1])


def inverse(place):
    r = flip(place[0])
    return r, [-x for x in turn(place[1], r)]


def basis(up, forward):
    up = unit(up)
    forward = unit(sub(forward, [dot(forward, up) * x for x in up]))
    return [cross(up, forward), up, forward]


def angles(roll, pitch, yaw):
    c, s = zip(*((math.cos(math.radians(a)), math.sin(math.radians(a))) for a in (roll, pitch, yaw)))
    return mul(mul([[c[0], -s[0], 0], [s[0], c[0], 0], [0, 0, 1]], [[1, 0, 0], [0, c[1], -s[1]], [0, s[1], c[1]]]),
               [[c[2], 0, -s[2]], [0, 1, 0], [s[2], 0, c[2]]])


def curve(keys, frame):
    """The keys' values at `frame`: smooth, and never past a key's value (monotone cubic)."""
    t = [k[0] for k in keys]
    i = max(k for k in range(len(t) - 1) if t[k] <= frame)
    out = []
    for c in range(1, len(keys[0])):
        v = [k[c] for k in keys]
        d = [(v[k + 1] - v[k]) / (t[k + 1] - t[k]) for k in range(len(t) - 1)]

        def slope(k):
            if k in (0, len(d)) or d[k - 1] * d[k] <= 0:
                return 0.0
            return 2 * d[k - 1] * d[k] / (d[k - 1] + d[k])
        w = t[i + 1] - t[i]
        u = (frame - t[i]) / w
        out.append((1 + 2 * u) * (1 - u) ** 2 * v[i] + u * (1 - u) ** 2 * w * slope(i) +
                   u * u * (3 - 2 * u) * v[i + 1] + u * u * (u - 1) * w * slope(i + 1))
    return out


def moved(way):
    """A way's values as a place change in gun space: turned about the drum's axis, then shifted."""
    r = angles(way[3], 0, 0)
    return r, add(sub(DRUM, turn(DRUM, r)), way[:3])


def build(game, folder):
    donor = h.load(os.path.join(game, '#FPVDektReload.5DS'))

    def place(name, frame):
        return h.quat_matrix(h.key(donor, name, 'rot', frame)), list(h.key(donor, name, 'pos', frame))

    # The arm keeps the donor's bend at the grip and moves as a whole from the collar bone, which is never in the picture.
    root = place('a', 0)
    arm = place('Bip01 L Hand', GRIP_FRAME)
    for name in ('Bip01 L Forearm', 'Bip01 L UpperArm'):
        arm = below(arm, place(name, GRIP_FRAME))
    up = unit(HOLD_UP)
    rotation = mul(flip(basis(PALM_UP, PALM_FORWARD)), basis(HOLD_UP, HOLD_FORWARD))
    middle = sub(DRUM, [x * (DRUM_RADIUS + PALM_THICK) for x in up])
    hold = below(inverse(arm), (rotation, sub(middle, turn(PALM, rotation))))    # the collar bone in gun space
    magazine = ([[-1, 0, 0], [0, 1, 0], [0, 0, -1]], list(MAGAZINE))

    moving = {n: {'rot': [], 'pos': []} for n in ('Bip01 L Clavicle', 'fpv_weapon', 'magazine')}
    for f in range(FRAMES):
        gun = curve(GUN, f) if f < FRAMES - 1 else list(IDLE)
        for start, right, roll in KICKS:
            if f >= start:
                k = math.exp(-(f - start) / 1.8) * math.cos((f - start) * 1.1)
                gun[0], gun[3] = gun[0] + right * k, gun[3] + roll * k
        if f >= 90:
            gun = list(IDLE)
        gun = angles(*gun[3:]), gun[:3]
        drum = curve(DRUM_WAY, min(f, 98))
        hand = curve(HAND_WAY, f) if f < 13 else curve(HAND_BACK, min(f, 98)) if f >= 57 else drum
        for name, at in (('fpv_weapon', gun), ('magazine', below(below(magazine, moved(drum)), gun)),
                         ('Bip01 L Clavicle', below(below(below(hold, moved(hand)), gun), inverse(root)))):
            q = h.matrix_quat(at[0])
            keys = moving[name]
            if keys['rot'] and dot(keys['rot'][-1][1], q) < 0:
                q = tuple(-x for x in q)
            keys['rot'].append((f, q))
            keys['pos'].append((f, at[1]))

    objects = []
    for o in donor['objects']:
        name = o['name']
        if name in ('blsdum', 'cardum', 'shdum', 'flash'):
            continue                            # they stay where the model has them
        frame = GRIP_FRAME if ' L ' in name else 0      # the right arm rests, out of the picture
        still = {t: [(0, h.key(donor, name, t, frame)), (FRAMES - 1, h.key(donor, name, t, frame))]
                 for t in h.tracks(donor, o)}
        objects.append((name, moving.get(name, still)))
    os.makedirs(os.path.join(folder, 'Models'), exist_ok=True)
    path = os.path.join(folder, 'Models', '#FPV%sReload.5DS' % NAME)
    with open(path, 'wb') as out:
        out.write(h.build(FRAMES, objects))
    print('%s: %d frames, %d bytes' % (path, FRAMES, os.path.getsize(path)))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--game', required=True)
    p.add_argument('--out', required=True)
    a = p.parse_args()
    build(a.game, a.out)


if __name__ == '__main__':
    main()

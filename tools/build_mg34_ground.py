"""Builds three stationary MG 34s with a belt, each on the rig of the MG 42 it stands beside:

    w_mg34Stand   on its bipod on a parapet, the gunner stands (w_mg42Stand: the trenches of Africa 1)
    w_mg34Lie     on its bipod on the ground, the gunner lies (w_mg42Lie: Africa 3 and 4)
    w_mg34MP      on the anti-aircraft tripod, the bipod folded back, the gunner stands (w_mg42MP: the towers of Arctic 1)

    blender -b --factory-startup -P tools/build_mg34_ground.py -- --glb DIR --game MODELS --out DIR [--size N]

--glb   holds MG34 and Gurt34 (_textured.glb, _BaseColor / _ORM / _Normal .png)
--game  the unpacked game's models, for the three w_mg42*.4ds and their *_f00_00.5DS
--out   gets Models/ with the three guns and their shots, and Maps/w_mg34gnd.bmp (gun and bipod), w_mg34tri.bmp (tripod),
        w_mg34gndlod.bmp (far levels), w_mg34belt.bmp (the same as the Lafette gun's, tools/build_mg34_lafette.py)

The model's parts, by what moves them:
    Stojan          the bipod's legs. Under a gun on its bipod they stand still, and the gun turns and tilts about their hinge
    Trojnozka       the tripod, stands still
    HORT00 > vidlice    the tripod's fork, turns with the gun
    VERT00 > koliba     the clamp about the gun, turns and tilts
    BARREL00_00     the gun; a shot pushes it back a little
    naboj01-05      the belt's rounds between the feed and the bend; ammo07 is the straight part that hangs down

The game poses the gunner from the seat, whatever the gun's height: only the hands go to LWS and RWS. So bore, grip and butt are
where the MG 42's are, and the bipod is fitted to that. The weapon item is the Lafette gun's, ITEM.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_mg34 as b           # noqa: E402
import build_mg34_lafette as l   # noqa: E402
import hd2_4ds as h              # noqa: E402

HINGE = (0.7357, 0.010, 0.008)               # of a bipod leg (source; the left one's z is negative)
SPREAD, LENGTH = 30.8, 0.336                 # a leg's angle to the vertical in the source, and its length
SHORTER = 0.026                              # the legs, telescoped
TRIPOD = (0.274, 0.030)                      # the tripod gun's hinge, source x and y
CLAMP, PADS = 0.0335, ()                     # half the width of the tripod's clamp; blocks between it and a narrower gun (source corners)
DONOR_BORE = 0.094                           # the MG 42's bore above its BARREL00_00
# The belt hangs free: out of the feed, a bend, straight down (tools/build_mg34_lafette.py).
WAY = ((0.034, 0.0), (0.026, 90.0))
LOOSE = 5


class Gun:
    def __init__(self, model, hinge, spread, rake, hanging, limits, recoil, shake, hands):
        self.model, self.hinge = model, hinge
        self.spread, self.rake = spread, rake            # the bipod: degrees to the side from the vertical, feet forward
        self.hanging, self.limits = hanging, limits
        self.recoil = recoil
        self.shake = [(t, up * shake, side * shake) for t, up, side in l.SHAKE]     # against the Lafette gun's
        self.hands = hands                               # LWS, RWS: source points


# The MG 42's right hand; its left one, beside the feed, would be in this belt: here it holds the receiver's rear.
RIGHT = (-0.004, -0.027, 0.0)
# The limits are the MG 42's. The parapets of Africa 1 are 6 cm higher or lower than the MG 42's feet: these dig in a little.
GUNS = (
    Gun('Stand', HINGE[:2], 46, 15, 10, 'up15,down5,left30,right30', 0.010, 1.6, ((-0.060, 0.050, -0.017), RIGHT)),
    Gun('Lie', HINGE[:2], 50, 38, 7, 'up5,down15,left45,right45', 0.008, 1.4, ((-0.050, 0.060, -0.017), RIGHT)),
    Gun('MP', TRIPOD, 4, -88, 13, 'up15,down20,left40,right40', 0.010, 1.6, ((-0.060, 0.050, -0.017), RIGHT)),
)

KEEP = {'barrel_jacket': 0.55, 'bipod_head': 0.60, 'front_bushing': 0.65, 'muzzle_booster': 0.60, 'aa_sight_band': 0.55, 'barrel': 0.5,
        'grip_screws': 0.5, 'buttstock': 0.7, 'stock_ferrule': 0.5, 'bipod_leg_l': 0.7, 'bipod_leg_r': 0.7}
LEGS = ('bipod_leg_l', 'bipod_leg_r')
GROUPS = ('gun', 'legs', 'clamp', 'fork', 'tripod')
ON_TRIPOD = GROUPS[2:]
SECOND = {'gun': 0.34, 'legs': 0.40, 'clamp': 0.5, 'fork': 0.5, 'tripod': 0.5}        # the second level's share of the first
FAR = ({'gun': 520, 'legs': 100, 'clamp': 40, 'fork': 48, 'tripod': 130}, {'gun': 140, 'tripod': 50})
BOXES = {'clamp': 3, 'fork': 4}              # the last level of the thin parts: boxes about so many of their pieces, the longest
FAR_VOXEL, FAR_TEXELS = (0.0050, 0.0075), (0.6, 0.35)
GUN_TEXTURE, TRIPOD_TEXTURE, FAR_TEXTURE = 2048, 1024, 512


# ---- the tripod --------------------------------------------------------------------------------------------

ROUNDER = [1]                                # how many times the sides that `rod` is asked for


def solid(name, material):
    me = bpy.data.meshes.new(name)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    me.materials.append(material)
    return o


def at(x, y, z):
    """A source point in Blender."""
    return Vector((x, -z, y))


def rod(bm, start, end, rings, sides=14):
    """A turned part from `start` to `end` (source points). `rings`: (metres from the start, radius)."""
    sides *= ROUNDER[0]
    p, q = at(*start), at(*end)
    along = (q - p).normalized()
    side = along.orthogonal().normalized()
    up = along.cross(side)
    loops = [[bm.verts.new(p + along * d + (side * math.cos(t) + up * math.sin(t)) * r)
              for t in (2 * math.pi * k / sides for k in range(sides))] for d, r in rings]
    for m, n in zip(loops, loops[1:]):
        for k in range(sides):
            bm.faces.new((m[k], m[(k + 1) % sides], n[(k + 1) % sides], n[k]))
    bm.faces.new(loops[0][::-1])
    bm.faces.new(loops[-1])


def bar(bm, lo, hi, chamfer=0.0015, turn=None):
    """A box with broken edges between two source corners. `turn`: a matrix for its points."""
    made = bmesh.ops.create_cube(bm, size=1.0)['verts']
    p, q = Vector(lo), Vector(hi)
    for v in made:
        c = Vector([m + (n - m) * (t + 0.5) for m, n, t in zip(p, q, (v.co.x, v.co.y, v.co.z))])
        v.co = at(*c) if turn is None else turn @ at(*c)
    if chamfer:
        edges = list({e for v in made for e in v.link_edges})
        bmesh.ops.bevel(bm, geom=edges, offset=chamfer, segments=1, affect='EDGES')


def finished(bm, o):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    bm.to_mesh(o.data)
    bm.free()
    return o


def tripod(ground, rounder):
    """The anti-aircraft tripod with its fork and clamp, in the gun's source space; `ground`: how far below its zero that is.
    `rounder`: 2 for what the texture is made from. An edge of more than 24 degrees is painted worn, and tubes of 14 sides have those."""
    ROUNDER[0] = rounder
    paint = b.source_material('paint', (0.050, 0.052, 0.049), (0.85, 0.55, 1.0))
    bare = b.source_material('bare', (0.085, 0.083, 0.080), (0.85, 0.42, 1.0))
    x, y = TRIPOD
    parts = {g: [] for g in ON_TRIPOD}

    # The clamp: a cradle of sheet about the receiver's front, a strap over the jacket's start, trunnions at the sides.
    bm = bmesh.new()
    for s in (-1, 1):
        bar(bm, (x - 0.022, -0.004, CLAMP * s - 0.0020), (x + 0.022, 0.060, CLAMP * s + 0.0020), 0.001)
        rod(bm, (x, y, 0.0350 * s), (x, y, 0.0520 * s), ((0, 0.0125), (0.004, 0.0125), (0.004, 0.0080), (0.0165, 0.0080), (0.017, 0.0070)))
    bar(bm, (x - 0.022, -0.007, -CLAMP - 0.0020), (x + 0.022, -0.003, CLAMP + 0.0020), 0.001)
    for lo, hi in PADS:
        bar(bm, lo, hi, 0.001)
    rod(bm, (x + 0.012, 0.052, -0.0440), (x + 0.012, 0.052, 0.0400), ((0, 0.0055), (0.005, 0.0060), (0.008, 0.0040), (0.080, 0.0040), (0.084, 0.0035)), 10)
    parts['clamp'].append(finished(bm, solid('clamp', paint)))

    # The fork, on a spindle that turns in the tripod's head.
    bm = bmesh.new()
    low = y - 0.092
    for s in (-1, 1):
        bar(bm, (x - 0.011, low, 0.0440 * s - 0.0032), (x + 0.011, y + 0.004, 0.0440 * s + 0.0032), 0.0012)
        rod(bm, (x, y, 0.0405 * s), (x, y, 0.0480 * s), ((0, 0.0150), (0.0070, 0.0150), (0.0075, 0.0142)), 18)
    bar(bm, (x - 0.013, low - 0.010, -0.0475), (x + 0.013, low + 0.001, 0.0475), 0.0015)
    rod(bm, (x, low - 0.008, 0), (x, low - 0.070, 0), ((0, 0.0200), (0.008, 0.0190), (0.016, 0.0130), (0.062, 0.0130)), 16)
    # The lever that locks the elevation.
    rod(bm, (x, y, 0.0480), (x, y, 0.0600), ((0, 0.0080), (0.010, 0.0080), (0.012, 0.0070)), 12)
    rod(bm, (x, y, 0.0555), (x - 0.036, y - 0.030, 0.0610), ((0, 0.0042), (0.036, 0.0036), (0.038, 0.0060), (0.046, 0.0062), (0.049, 0.0040)), 8)
    parts['fork'].append(finished(bm, solid('fork', paint)))

    # The head, three legs of two tubes each, their clamps, and feet with spikes.
    top = low - 0.040
    head, tubes = bmesh.new(), bmesh.new()
    rod(head, (x, top, 0), (x, top - 0.115, 0), ((0, 0.0200), (0.003, 0.0225), (0.030, 0.0225), (0.032, 0.0300), (0.074, 0.0300),
                                                  (0.077, 0.0240), (0.108, 0.0220), (0.115, 0.0160)), 18)
    rod(head, (x, top - 0.016, 0.018), (x, top - 0.016, 0.050), ((0, 0.0055), (0.018, 0.0055), (0.018, 0.0095), (0.030, 0.0095), (0.032, 0.0080)), 10)
    bar(head, (x - 0.0025, top - 0.034, 0.040), (x + 0.0025, top + 0.002, 0.052), 0.001)
    for fx, fz in ((-0.440, 0.0), (0.140, -0.390), (0.140, 0.390)):      # the feet, seen from the column
        r = math.hypot(fx, fz)
        dx, dz = fx / r, fz / r
        hip = (x + 0.030 * dx, top - 0.053, 0.030 * dz)
        foot = (x + fx, -ground + 0.012, fz)
        length = math.dist(hip, foot)
        turn = Matrix.Translation(at(x, 0, 0)) @ Matrix.Rotation(math.atan2(-dz, dx), 4, 'Z') @ Matrix.Translation(-at(x, 0, 0))
        for s in (-1, 1):                                # the lug the leg swings in
            bar(head, (x + 0.020, top - 0.071, 0.0135 * s - 0.003), (x + 0.048, top - 0.035, 0.0135 * s + 0.003), 0.001, turn)
        across = [0.022 * v for v in (-dz, 0, dx)]
        pin = (x + 0.036 * dx, top - 0.053, 0.036 * dz)
        rod(head, tuple(p - q for p, q in zip(pin, across)), tuple(p + q for p, q in zip(pin, across)),
            ((0, 0.0060), (0.003, 0.0070), (0.041, 0.0070), (0.044, 0.0060)), 10)
        joint = 0.52 * length
        rod(tubes, hip, foot, ((-0.004, 0.0080), (0.010, 0.0105), (0.030, 0.0150), (joint - 0.02, 0.0150), (joint - 0.02, 0.0150)))
        rod(head, tuple(p + (q - p) * (joint - 0.050) / length for p, q in zip(hip, foot)), foot,
            ((0, 0.0165), (0.003, 0.0185), (0.047, 0.0185), (0.050, 0.0165)))
        rod(tubes, tuple(p + (q - p) * (joint - 0.010) / length for p, q in zip(hip, foot)), foot,
            ((0, 0.0115), (length - joint - 0.045, 0.0115), (length - joint - 0.030, 0.0100), (length - joint + 0.005, 0.0100)))
        # The clamp's screw, on the outside.
        c = tuple(p + (q - p) * (joint - 0.025) / length for p, q in zip(hip, foot))
        rod(head, c, (c[0] + 0.040 * dx, c[1] + 0.012, c[2] + 0.040 * dz), ((0, 0.0060), (0.026, 0.0060), (0.027, 0.0100), (0.036, 0.0100), (0.038, 0.0085)), 10)
        rod(head, (foot[0], -ground + 0.016, foot[2]), (foot[0], -ground - 0.02, foot[2]),
            ((0, 0.0130), (0.006, 0.0150), (0.008, 0.0290), (0.015, 0.0300), (0.017, 0.0060), (0.036, 0.0015)), 14)
    parts['tripod'] += [finished(head, solid('head', paint)), finished(tubes, solid('tubes', bare))]
    return parts


# ---- the bipod ---------------------------------------------------------------------------------------------

def legs(o, spread, rake):
    """A copy of the bipod's legs (any level), each turned about its hinge: `spread` degrees to its side, the feet `rake` forward."""
    x = b.duplicate(o)
    normals = [n.vector.copy() for n in o.data.corner_normals]
    turns = {}
    for s in (-1, 1):
        hinge = at(HINGE[0], HINGE[1], HINGE[2] * s)
        r = Matrix.Rotation(math.radians(-rake), 3, 'Y') @ Matrix.Rotation(math.radians((spread - SPREAD) * -s), 3, 'X')
        turns[s] = hinge, r
    side = [1 if v.co.y < 0 else -1 for v in o.data.vertices]                # (Blender's y is the source's -z)
    for v, s in zip(x.data.vertices, side):
        hinge, r = turns[s]
        v.co = hinge + r @ (v.co - hinge)
    x.data.normals_split_custom_set([(turns[side[c.vertex_index]][1] @ n).normalized() for c, n in zip(o.data.loops, normals)])
    return x


# ---- the models --------------------------------------------------------------------------------------------

def boxes(objects, count, name):
    """The thin parts from far away, where simplifying tears them: a box about each of the `count` longest pieces."""
    found = []
    for o in objects:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        left = set(bm.verts)
        while left:
            piece, grow = [], [left.pop()]
            while grow:
                v = grow.pop()
                piece.append(o.matrix_world @ v.co)
                near = [w for w in (e.other_vert(v) for e in v.link_edges) if w in left]
                left.difference_update(near)
                grow += near
            found.append([[f(c[k] for c in piece) for k in range(3)] for f in (min, max)])
        bm.free()
    found.sort(key=lambda f: -max(q - p for p, q in zip(*f)))
    bm = bmesh.new()
    for lo, hi in found[:count]:
        cube = bmesh.ops.create_cube(bm, size=1.0)['verts']
        for v in cube:
            v.co = [p if c < 0 else q for c, p, q in zip(v.co, lo, hi)]
    bmesh.ops.triangulate(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def far_shape(shapes, g, i):
    name = '%s_%d' % (g, i + 2)
    if g in FAR[i]:
        return b.blocky(shapes[g], FAR_VOXEL[i], FAR[i][g], name)
    if g == 'legs':
        return b.join([b.hull([o], 20, o.name + name) for o in shapes[g]], name)
    return boxes(shapes[g], BOXES[g], name)


def tag(o, value, texels):
    n = len(o.data.polygons)
    o.data.attributes.new('part', 'INT', 'FACE').data.foreach_set('value', [value] * n)
    o.data.attributes.new('texels', 'FLOAT', 'FACE').data.foreach_set('value', [texels] * n)
    return o


def build(a):
    b.reset().cycles.samples = 4
    low_round, far_round = l.build_belt(a)
    gun = b.load_gun(a)
    for n, s in zip(LEGS, (-1, 1)):
        angle = math.radians(SPREAD)
        foot = (HINGE[0], HINGE[1] - LENGTH * math.cos(angle), s * (HINGE[2] + LENGTH * math.sin(angle)))
        l.slid(gun[n], (HINGE[0], HINGE[1], HINGE[2] * s), foot, SHORTER)
    donors = {g.model: h.load(os.path.join(a.game, 'w_mg42%s.4ds' % g.model)) for g in GUNS}
    places = {m: where(d) for m, d in donors.items()}
    stand, plain = tripod(places['MP']['up'], 2), tripod(places['MP']['up'], 1)
    sources = {'gun': [o for n, o in gun.items() if n not in LEGS], 'legs': [gun[n] for n in LEGS], **stand}

    # The nearest level: what is seen of the gun, reduced, and the tripod as it is, on a texture each.
    seen = b.visible_faces(list(gun.values()), 40)
    near = {g: [b.reduced(o, seen[o.name], KEEP.get(o.name, 1.0)) for o in sources[g]] for g in ('gun', 'legs')}
    near.update({g: [b.reduced(o, set(range(len(o.data.polygons))), 1.0) for o in plain[g]] for g in ON_TRIPOD})
    levels = {}
    for name, groups, size, mean in (('w_%sgnd' % b.MODEL, ('gun', 'legs'), GUN_TEXTURE, 0.155),
                                      ('w_%stri' % b.MODEL, ON_TRIPOD, TRIPOD_TEXTURE, 0.160)):
        o = b.join([tag(b.join(near[g], g + '_0'), GROUPS.index(g), 0.7 if g == 'legs' else 1.0) for g in groups], name)
        b.shade(o, 45)
        b.unwrap(o, 0.002 if groups[0] == 'gun' else 0.004, angle=74)
        parts = [s for g in groups for s in sources[g]]
        px = b.painted(b.bake(o, parts, a.size or size, 0.0020, 0.0055), parts, mean, name, nicks=0.4)
        b.save_bmp(px, os.path.join(a.out, 'Maps', name + '.bmp'))
        for g in groups:
            levels[g] = [l.part_of(o, GROUPS.index(g))]
            x = b.duplicate(levels[g][0])                # the second level: the same texture
            b.decimate(x, SECOND[g])
            b.shade(x, 65)
            levels[g].append(x)

    # The far levels: simplified solids, on one small texture.
    rounds = b.solids(gun)
    shapes = dict(sources, gun=[rounds.get(n, o) for n, o in gun.items() if n not in LEGS + ('barrel', 'grip_screws')])
    far = []
    for i in range(len(FAR)):
        for k, g in enumerate(GROUPS):
            o = far_shape(shapes, g, i)
            b.shade(o, 60)
            far.append(tag(o, i * len(GROUPS) + k, FAR_TEXELS[i]))
    both = b.join(far, 'far')
    b.unwrap(both, 0.005)
    parts = [s for g in GROUPS for s in sources[g] if s != gun['barrel'] or b.BARREL_SEEN] + [b.black_core()]
    px = b.painted(b.bake(both, parts, 2 * (a.size or FAR_TEXTURE), 0.020, 0.050), parts, 0.185, 'w_%sgndlod' % b.MODEL, halved=True)
    b.save_bmp(px, os.path.join(a.out, 'Maps', 'w_%sgndlod.bmp' % b.MODEL))
    for i in range(len(FAR)):
        for k, g in enumerate(GROUPS):
            levels[g].append(l.part_of(both, i * len(GROUPS) + k))

    for g in GUNS:
        assemble(a, g, donors[g.model], places[g.model], levels, low_round, far_round)


def where(donor):
    """Where the MG 42 stands: its grip's x and z, and the source's zero above the ground, with the bore as high as its bore."""
    old = {f['name']: f for f in donor['frames']}
    x, y, z = (sum(old[n]['pos'][k] for n in ('SEAT00', 'HORT00', 'VERT00', 'BARREL00_00')) for k in range(3))
    return {'side': x, 'up': y + DONOR_BORE - b.BORE, 'ahead': z}


def assemble(a, g, rig, place, levels, low_round, far_round):
    old = {f['name']: f for f in rig['frames']}
    up, ahead = place['up'], place['ahead']
    mats = {m['diffuse_map'].upper(): m for m in reversed(rig['materials'])}
    metal, brass = mats['W_MG42FPV.BMP'], mats['W_MGAMMOFPV.BMP']
    rig['materials'] = [b.textured(m, 'w_%s%s.bmp' % (b.MODEL, name)) for m, name in ((metal, 'gnd'), (brass, 'belt'), (metal, 'gndlod'))]
    if g.model == 'MP':
        rig['materials'].append(b.textured(metal, 'w_%stri.bmp' % b.MODEL))
    hinge = (0.0, g.hinge[1] + up, g.hinge[0] + ahead)   # HORT00's and VERT00's place, x from the gun's middle
    seat = old['SEAT00']['pos']
    hort = (place['side'], hinge[1], hinge[2])

    def lods(group, origin, posed=None):
        near = 4 if group in ON_TRIPOD else 1
        return [b.level(posed(o) if posed else o, b.placer(up, ahead, origin), near if i < 2 else 3, l.DISTANCES[i])
                for i, o in enumerate(levels[group])]

    def bipod(o):
        return legs(o, g.spread, g.rake)

    still = (-place['side'], 0.0, 0.0)                   # the origin of what stands still: a frame at 0, 0, 0
    frames = [dict(old['SEAT00']),
              dict(old['HORT00'], parent=1, pos=l.minus(hort, seat)),
              dict(old['VERT00'], parent=2, pos=(0.0, 0.0, 0.0)),
              dict(l.visual(old['BARREL00_00'], 'BARREL00_00', 3, (0, 0, 0), lods('gun', hinge)),
                   params='itemid%d,%s,matid12,hs180,vs180' % (l.ITEM, g.limits))]
    barrel = len(frames)
    l.closed_inside(frames[-1]['lods'][0], b.placer(up, ahead, hinge)(l.EYE, b.SIGHT_LINE, 0))
    if g.model == 'MP':
        frames += [l.visual(old['BARREL00_00'], 'koliba', 3, (0, 0, 0), lods('clamp', hinge)),
                   l.visual(old['BARREL00_00'], 'vidlice', 2, (0, 0, 0), lods('fork', hinge)),
                   l.visual(old['Trojnozka'], 'Trojnozka', 0, (0, 0, 0), lods('tripod', still)),
                   l.visual(old['Stojan'], 'Stojan', barrel, (0, 0, 0), lods('legs', hinge, bipod))]
    else:
        frames.append(l.visual(old['Stojan'], 'Stojan', 0, (0, 0, 0), lods('legs', still, bipod)))
    if 'Stupacka' in old:                                # three points on the ground below the seat, as the donor has them
        step = dict(old['Stupacka'], parent=0)
        step['lods'] = [dict(v, groups=[dict(w, material=1) for w in v['groups']]) for v in step['lods']]
        frames.append(step)

    def dummy(name, pos, rot=(0.0, 0.0, 0.0, 1.0), like=None):
        frames.append(dict(old[like or name], name=name, parent=barrel, pos=tuple(pos), rot=rot))

    def source(x, y, z):
        return b.placer(up, ahead, hinge)(x, y, z)

    dummy('SHDUM00', source(b.MUZZLE, b.BORE, 0))
    dummy('CARDUM00', source(*l.case_place()), b.eject_rotation(), like='SHDUM00')
    dummy('CAMERAFPV', source(l.EYE, b.SIGHT_LINE, 0))
    chain = ('SEAT00', 'HORT00', 'VERT00', 'BARREL00_00', 'CAMERA3RD')
    dummy('CAMERA3RD', l.minus([sum(old[n]['pos'][k] for n in chain) for k in range(3)], hort), old['CAMERA3RD']['rot'])
    for name, point in zip(('LWS', 'RWS'), g.hands):
        dummy(name, source(*point), old[name]['rot'])

    def belt_place(s):
        return l.round_pose(s, WAY, g.hinge)

    ends = tuple(zip((low_round, far_round), l.BELT_DISTANCES))
    round_lods = [b.level(o, b.placer(0, 0), 2, d) for o, d in ends]
    belt = {}
    for i in range(LOOSE):
        name = 'naboj%02d' % (i + 1)
        belt[name] = l.FIRST + i * l.PITCH
        pos, rot = belt_place(belt[name])
        frames.append(dict(l.visual(old['naboj01'], name, barrel, pos, round_lods), rot=rot))
    belt['ammo07'] = l.FIRST + LOOSE * l.PITCH
    frames.append(l.visual(old['ammo07'], 'ammo07', barrel, belt_place(belt['ammo07'])[0],
                           [b.level(l.strip(o, g.hanging), b.placer(0, 0), 2, d) for o, d in ends]))
    rig['frames'] = frames
    name = 'w_' + b.MODEL + g.model
    h.save(rig, os.path.join(a.out, 'Models', name + '.4ds'))
    total = [0] * 4
    for f in frames:
        if f.get('lods'):
            n = b.count(f)
            print('%-12s %s' % (f['name'], n))
            for i, v in enumerate(n):
                total[i] += v
    print('%s: %s vertices' % (name, total))
    l.build_shot(a, {f['name']: f for f in frames}, belt, g.model, g.recoil, g.shake, belt_place)


def main():
    a = b.parse_args()
    for d in ('Models', 'Maps'):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    build(a)


if __name__ == '__main__':
    main()

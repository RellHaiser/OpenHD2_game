"""Builds the MG 34 on its Lafette 34, a stationary gun of its own on the rig of the crouching MG 42 (w_mg42Crouch).

    blender -b --factory-startup -P tools/build_mg34_lafette.py -- --glb DIR --game MODELS --out DIR

--glb   holds MG34, Lafette34 and Gurt34 (_textured.glb, _BaseColor / _ORM / _Normal .png)
--game  the unpacked game's models, for w_mg42Crouch.4ds and its w_mg42Crouch_f00_00.5DS
--out   gets Models/w_mg34Crouch.4ds, Models/w_mg34Crouch_f00_00.5DS (a shot) and
        Maps/w_mg34laf.bmp (gun), w_mg34lafm.bmp (mount), w_mg34belt.bmp, w_mg34laflod.bmp (far levels)

The model's parts, by what moves them:
    lafeta          stands still: frame, legs, pads, tool box
    HORT00 > zavora turns with the gun: turntable, slider and elevating gear, where the gunner's hands are
    VERT00 > koliba turns and elevates: the cradle, and a toothed arc about the pivot that slides out of the gear
    BARREL00_00     the gun and the frame it recoils in; a shot pushes it back in the cradle
    naboj01-07      the belt's rounds between the ammunition and the feed; ammo07 is the straight part that hangs down
A shot moves every round to the next one's place, and the hanging part up by one.

The weapon item (ITEM) is tools/add_mounted_mg34.py's. Its projectile type must be the MG 42's: the game takes the
gunner's pose from it. docs/Weapon_Pipeline.md explains the steps.
"""
import math
import os
import struct
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_mg34 as b   # noqa: E402
import hd2_4ds as h      # noqa: E402
import hd2_5ds as h5     # noqa: E402

MOUNT = 'Lafette34'                          # the mount's source
ITEM = 361
LIMITS = 'up20,down20,left45,right45,matid12,hs240,vs240'
# Source to model: x = z, y = y + UP, z = x + AHEAD. The bore is as high as the donor's and the butt where its butt is, as
# the gunner's poses were made for it.
UP, AHEAD = 0.770, 0.196
SHIFT = 0.0                                  # the gun's source, moved along the bore into the mount's
SHORTER = 0.055                              # the legs, telescoped, for that height
HORT = (0.0, 0.807, 0.236 + AHEAD)           # the turntable's axis
VERT = (0.0, -0.043 + UP, 0.284 + AHEAD)     # the cradle's hinge
EYE = -0.120                                 # source x of the first-person eye, on the line of the sights
# The gunner sees the gun with the mission's field of view (80 degrees), but the cases with that of a weapon in the hands (65), and
# drawn over everything: a case at the port is seen farther out from the middle of the picture, so beside a nearer part of the gun.
# CASES is where the cases are to be seen leaving (source): `case_place` puts CARDUM00 there for that eye. None: at the port, as it is.
CASES = None
LENS = math.tan(math.radians(65 / 2)) / math.tan(math.radians(80 / 2))
# The game draws nothing nearer than 0.1 m to the eye. The receiver runs under the eye, so there it is cut open, and in a high
# view the cut is in the picture. Walls inside it, one behind the other, close it wherever the eye's shake makes the cut:
# their distances from the eye (first, last, step), and how far down they go from the line of the sights.
WALLS, WALL_DROP = (0.082, 0.130, 0.004), 0.098
ARC = (0.4145, 0.0045, math.radians(19))     # the elevating arc: radius, half its thickness, length
BIPOD = ('bipod_leg_l', 'bipod_leg_r')       # taken off; its ring stays

TURNS = ('turntable', 'traverse_slider', 'laying_gear', 'elevation_wheel', 'elevation_lock', 'searchfire_drum', 'data_plate',
         'oil_tube', 'remote_trigger')
CRADLE = ('cradle', 'casing_chute')
RECOILS = ('barrel_clamp', 'rear_gun_mount', 'recoil_buffer', 'recoil_frame', 'release_lever', 'trigger_linkage')
GROUPS = ('gun', 'cradle', 'gear', 'mount')

GUN_KEEP = {'barrel_jacket': 0.45, 'receiver': 0.80, 'top_cover': 1.0, 'rear_sight': 1.0, 'front_sight': 1.0,
            'front_bushing': 0.60, 'muzzle_booster': 0.50, 'aa_sight_band': 0.40, 'barrel': 0.5, 'grip_screws': 0.5,
            'buttstock': 0.6, 'stock_ferrule': 0.4, 'grip_panels': 0.6, 'cocking_handle': 0.7, 'bipod_head': 0.4}
RECOIL_KEEP = 0.38
MOUNT_KEEP = 0.36
KEEP = {'cradle': 0.55, 'bolt_box': 0.50, 'bolt_box_lid': 0.60, 'casing_chute': 1.0}
NEAR_TEXTURE, BELT_TEXTURE, FAR_TEXTURE = 2048, 512, 512
NEAR_LEVEL = {'gun': 0.32}                            # the second level's share of the first (the others: 0.26)
FAR = (((480, 120, 130, 440), 0.0055, 0.6), ((130, 30, 36, 130), 0.008, 0.35))   # triangles by group, voxel, texture scale
NICKS, MEANS = 0.2, (0.145, 0.155)           # b.painted's, for the gun and the mount
DISTANCES = (6.0, 15.0, 32.0, 0.0)           # metres up to which each level is drawn

# The belt: a round's place in the feed (source x, y), then as the weight of its end pulls it: out of the feed, taut down to
# the edge of the cradle's side, over it and straight down.
FEED_X, FEED_Y = 0.114, 0.077
PITCH = 0.0145
WAY = ((0.030, 0.0), (0.028, 55.0), (0.054, 0.0), (0.0145, 35.0))     # straight for metres, or a bend: radius, degrees
FIRST, LOOSE, HANGING = 0.0255, 7, 9         # metres along it of the innermost round; rounds up to the edge; rounds below it
BELT_DISTANCES = (6.0, 20.0)                 # not drawn farther off
RECOIL = 0.012                               # how far the gun slides back in the cradle, metres
# The gunner's eye shakes a little: frame, degrees up, degrees to the side. The mount takes up most of the recoil, so this is a
# quarter of the donor's. It swings to both sides of the line of the sights: the next shot of a burst comes after 2.5 frames.
SHAKE = ((0, 0.0, 0.0), (1, 0.5, 0.15), (2, -0.25, -0.2), (3, 0.1, 0.1), (5, 0.0, 0.0), (16, 0.0, 0.0))
FRAMES = 16                                  # of the shot, as the donor's


def slid(o, start, end, metres):
    """Shortens a leg along its own line (source points `start` -> `end`): what is past its middle moves up it."""
    p, q = (Vector((v[0], -v[2], v[1])) for v in (start, end))
    along = q - p
    length = along.length
    along.normalize()
    for v in o.data.vertices:
        if (v.co - p).dot(along) > 0.45 * length:
            v.co -= along * metres


def pose(parts):
    """The legs shorter by SHORTER in height."""
    foot, hinge = (0.655, -0.825, 0.0), (0.305, -0.110, 0.0)
    share = SHORTER / (hinge[1] - foot[1])
    length = math.dist(foot, hinge)
    d = [(f - s) / length for f, s in zip(foot, hinge)]
    for n in ('front_leg_extension', 'front_foot'):
        for v in parts[n].data.vertices:
            v.co -= Vector((d[0], -d[2], d[1])) * share * length
    for n, side in (('rear_leg_l', -1), ('rear_leg_r', 1)):
        start, end = (-0.136, -0.280, 0.139 * side), (-0.330, -0.825, 0.460 * side)
        slid(parts[n], start, end, SHORTER / (start[1] - end[1]) * math.dist(start, end))


def arc():
    """The elevating arc: hangs from the cradle's rear, about the hinge, so that it stays in the gear at every elevation."""
    radius, half, length = ARC
    cx, cy = 0.284, -0.043
    first = math.radians(2.0)
    bm = bmesh.new()
    rings = []
    for i in range(7):
        t = first + length * i / 6
        ring = []
        for r, s in ((-half, -half), (half, -half), (half, half), (-half, half)):
            ring.append(bm.verts.new((cx - (radius + r) * math.cos(t), s, cy - (radius + r) * math.sin(t))))
        rings.append(ring)
    for p, q in zip(rings, rings[1:]):
        for k in range(4):
            bm.faces.new((p[k], p[(k + 1) % 4], q[(k + 1) % 4], q[k]))
    bm.faces.new(rings[0])
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new('arc')
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new('arc', me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(b.source_material('steel', (0.040, 0.040, 0.042), (0.8, 0.5, 1.0)))
    return o


def mark(o, value):
    o.data.attributes.new('part', 'INT', 'FACE').data.foreach_set('value', [value] * len(o.data.polygons))
    return o


def part_of(o, value):
    flags = [v.value for v in o.data.attributes['part'].data]
    x = b.duplicate(o)
    b.drop_faces(x, [i for i, v in enumerate(flags) if v != value])
    return x


def minus(p, q):
    return tuple(x - y for x, y in zip(p, q))


# ---- the belt ----------------------------------------------------------------------------------------------

def along_belt(s, way=None):
    """The place `s` metres along the belt: source (z, y) and the turn downwards."""
    z, y, t = 0.0, FEED_Y, 0.0
    for size, degrees in way or WAY:
        turn = math.radians(degrees)
        length = size * turn if degrees else size
        part = min(s, length)
        if degrees:
            u = t + part / size
            z -= size * (math.sin(u) - math.sin(t))
            y -= size * (math.cos(t) - math.cos(u))
            t = u
        else:
            z -= part * math.cos(t)
            y -= part * math.sin(t)
        s -= part
        if s <= 0:
            return z, y, t
    return z, y - s, t


def round_pose(s, way=None, hinge=None):
    """Position in BARREL00_00's space, and rotation, of the round `s` along the belt. `hinge`: VERT00's source x and y."""
    hinge = hinge or (VERT[2] - AHEAD, VERT[1] - UP)
    z, y, t = along_belt(s, way)
    c, d = math.cos(t), math.sin(t)
    return (z, y - hinge[1], FEED_X - hinge[0]), h5.matrix_quat([[c, d, 0], [-d, c, 0], [0, 0, 1]])


def load_round(a):
    """A round and its link about the round's middle, lying as in the feed: source x to the muzzle, the belt along z."""
    parts = b.load_source(a, 'Gurt34')
    co = [v.co for v in parts['round'].data.vertices]                    # Blender's y is along the round, x along the belt
    lo, hi = min(c.y for c in co), max(c.y for c in co)
    width = [max(abs(c.x) for c in co if abs(c.y - end) < 0.004) for end in (lo, hi)]
    middle = (min(c.z for c in co) + max(c.z for c in co)) / 2
    tip = 1 if width[1] < width[0] else -1
    for o in parts.values():
        for v in o.data.vertices:
            v.co = Vector((tip * (v.co.y - (lo + hi) / 2), -tip * v.co.x, v.co.z - middle))
    print('round: %.1f mm long, tip at the %s' % ((hi - lo) * 1000, 'far end' if tip > 0 else 'near end'))
    return parts


def turned_round(o, link, sides=7):
    """The round as a plain turned shape, unrolled on the texture with one seam. Its link is a thin sleeve about the case:
    painted on; only its hinge to the next one stands out, as a small box."""
    co = [(v.co.x, math.hypot(v.co.y, v.co.z)) for v in o.data.vertices]
    lo, hi = min(x for x, _ in co), max(x for x, _ in co)
    outline = {}
    for x, r in co:
        outline[round(x, 4)] = max(r, outline.get(round(x, 4), 0.0))
    # Base, end of the link, shoulder, neck, bullet, tip.
    rings = [(lo + (hi - lo) * share, max(1.04 * float(np.interp(lo + (hi - lo) * share, *zip(*sorted(outline.items())))), 0.0006))
             for share in (0.0, 0.62, 0.70, 0.76, 0.90, 1.0)]
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('u')
    loops = [[bm.verts.new((x, r * math.cos(t), r * math.sin(t))) for t in (2 * math.pi * k / sides for k in range(sides))]
             for x, r in rings]
    around = 2 * math.pi * rings[0][1]
    for i in range(len(rings) - 1):
        for k in range(sides):
            n = (k + 1) % sides
            f = bm.faces.new((loops[i][k], loops[i + 1][k], loops[i + 1][n], loops[i][n]))
            for l, (q, j) in zip(f.loops, ((i, k), (i + 1, k), (i + 1, k + 1), (i, k + 1))):
                l[uv].uv = (rings[q][0] - lo, around * j / sides)
    f = bm.faces.new(loops[0])
    for l in f.loops:
        l[uv].uv = (l.vert.co.y - 0.02, l.vert.co.z)
    side = 1 if max(v.co.y for v in link.data.vertices) > -min(v.co.y for v in link.data.vertices) else -1
    hinge = [v.co for v in link.data.vertices if v.co.y * side > 0.0066]
    box = [[f(c[k] for c in hinge) for f in (min, max)] for k in range(3)]
    box[1][0 if side > 0 else 1] = 0.0045 * side         # into the case
    corners = [[bm.verts.new((x, box[1][j], box[2][k])) for j, k in ((0, 0), (1, 0), (1, 1), (0, 1))] for x in box[0]]
    for k in range(4):
        n = (k + 1) % 4
        f = bm.faces.new((corners[0][k], corners[0][n], corners[1][n], corners[1][k]))
        for l, uv_at in zip(f.loops, ((0, k), (0, k + 1), (1, k + 1), (1, k))):
            l[uv].uv = (0.1 + uv_at[0] * (box[0][1] - box[0][0]), 0.006 * uv_at[1])
    print('hinge', [[round(v, 4) for v in b_] for b_ in box])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    me = bpy.data.meshes.new('round')
    bm.to_mesh(me)
    bm.free()
    x = bpy.data.objects.new('round_turned', me)
    bpy.context.scene.collection.objects.link(x)
    return x


def pack(o, margin):
    for x in bpy.context.selected_objects:
        x.select_set(False)
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    bpy.ops.uv.pack_islands(rotate=True, margin_method='FRACTION', margin=margin, shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')


def build_belt(a):
    parts = load_round(a)
    low = turned_round(parts['round'], parts['link'])
    low.name = 'belt'
    b.shade(low, 85)
    pack(low, 0.008)
    # (`shade`: thinned, the links bare what they covered.)
    sources = list(parts.values())
    px = b.painted(b.bake(low, sources, a.size or BELT_TEXTURE, 0.0015, 0.0045), sources, 0.27, 'w_%sbelt' % b.MODEL, shade=1.0)
    b.save_bmp(px, os.path.join(a.out, 'Maps', 'w_%sbelt.bmp' % b.MODEL))
    far = b.duplicate(low)
    b.decimate(far, 0.45)
    b.shade(far, 120)
    for o in parts.values():
        bpy.data.objects.remove(o)
    return low, far


def strip(o, count=HANGING):
    """The hanging rounds as one mesh, about the topmost of them: source y down, turned as they hang."""
    copies = []
    for i in range(count):
        x = b.duplicate(o)
        for v in x.data.vertices:                        # as along_belt's quarter turn: the belt's -z becomes -y
            p, y, z = v.co.x, v.co.z, -v.co.y
            v.co = Vector((p, y, z - i * PITCH))         # source (x, z - i * PITCH, -y)
        x.data.update()
        copies.append(x)
    joined = b.join(copies, o.name + '_strip')
    b.shade(joined, 85)
    return joined


# ---- the model ---------------------------------------------------------------------------------------------

def visual(like, name, parent, pos, lods):
    f = dict(like, name=name, parent=parent, pos=tuple(pos), rot=(0.0, 0.0, 0.0, 1.0), scale=(1.0, 1.0, 1.0), params='')
    f['lods'] = lods
    return f


def case_place(shift=0.0):
    """Where CARDUM00 is (source, on a mount that holds the gun `shift` farther ahead)."""
    if CASES is None:
        return b.PORT[0] + shift, b.PORT[1], b.PORT[2]
    x, y, z = CASES
    return x + shift, b.SIGHT_LINE + (y - b.SIGHT_LINE) * LENS, z * LENS


def closed_inside(level, eye):
    """Puts the WALLS into the gun's nearest level."""
    data, group = level['vertices'], level['groups'][0]
    verts = [struct.unpack_from('<8f', data, i) for i in range(0, len(data), 32)]
    faces = list(struct.iter_unpack('<3H', group['faces']))

    def crossings(points, axis, value):
        """Where the edges between `points` (pairs) meet the plane: whole vertices, interpolated."""
        for p, q in points:
            if (p[axis] - value) * (q[axis] - value) < 0:
                u = (value - p[axis]) / (q[axis] - p[axis])
                yield tuple(x + u * (y - x) for x, y in zip(p, q))

    # The order of a face's corners against its normal, from a face that is there.
    a, b_, c = (Vector(verts[i][:3]) for i in faces[0])
    order = (b_ - a).cross(c - a).dot(Vector(verts[faces[0][0]][3:6])) > 0
    new, extra = [], []
    first, last, step = WALLS
    for k in range(round((last - first) / step) + 1):
        z = eye[2] + first + k * step
        cut = []
        for f in faces:
            corners = [verts[i] for i in f]
            ends = list(crossings([(corners[i], corners[(i + 1) % 3]) for i in range(3)], 2, z))
            if len(ends) == 2:
                cut.append(ends)
        middle = [p for p in crossings(cut, 0, 0.0) if p[1] < eye[1]]
        top = max(middle, key=lambda p: p[1])
        start = len(verts) + len(new)
        rows = 0
        bottom = eye[1] - WALL_DROP
        for share in (0.0, 0.03, 0.08, 0.2, 0.34, 0.6, 1.0):
            y = top[1] - 0.0004 + (bottom - top[1]) * share
            xs = [p[0] for p in crossings(cut, 1, y) if abs(p[0]) < 0.026]
            if not xs or min(xs) > 0 or max(xs) < 0:
                continue
            for x in (min(xs) + 0.0003, max(xs) - 0.0003):
                new.append((x, y, z, 0.0, 0.0, -1.0, top[6], top[7]))
            rows += 1
        assert rows > 3, 'no receiver %.0f mm from the eye' % ((z - eye[2]) * 1000)
        for i in range(start, start + 2 * rows - 2, 2):
            for t in ((i, i + 1, i + 2), (i + 1, i + 3, i + 2)):
                p, q, w = (Vector(new[j - len(verts)][:3]) for j in t)
                extra.append(t if ((q - p).cross(w - p).z < 0) == order else (t[0], t[2], t[1]))
    group['faces'] += b''.join(struct.pack('<3H', *t) for t in extra)
    level['vertices'] += b''.join(struct.pack('<8f', *v) for v in new)


def without_bipod(gun):
    """Takes the bipod off: its ring stays, without the legs' joint below it."""
    for n in BIPOD:
        bpy.data.objects.remove(gun.pop(n))
    ring = gun['bipod_head']
    bm = bmesh.new()
    bm.from_mesh(ring.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < 0.030], context='VERTS')
    bm.to_mesh(ring.data)
    bm.free()


MADE_READY = [without_bipod]                 # what is done to the gun before it goes on the mount


def build(a):
    b.reset().cycles.samples = 4
    low_round, far_round = build_belt(a)
    gun, lafette = b.load_gun(a), b.load_source(a, MOUNT)
    for change in MADE_READY:
        change(gun)
    pose(lafette)
    moving = {**{n: 'gun' for n in RECOILS}, **{n: 'cradle' for n in CRADLE}, **{n: 'gear' for n in TURNS}}
    members = {g: {} for g in GROUPS}
    members['gun'] = {n: (o, GUN_KEEP.get(n, 0.6)) for n, o in gun.items()}
    for n, o in lafette.items():
        members[moving.get(n, 'mount')][n] = (o, KEEP.get(n, RECOIL_KEEP if n in RECOILS else MOUNT_KEEP))
    members['cradle']['arc'] = (arc(), 1.0)
    rounds = b.solids(gun)
    if SHIFT:
        for o in (*gun.values(), *rounds.values()):
            for v in o.data.vertices:
                v.co.x += SHIFT

    # The nearest level: what is seen of each group by itself, reduced, on two textures.
    near = {}
    for g, parts in members.items():
        seen = b.visible_faces([o for o, _ in parts.values()], 40)
        near[g] = mark(b.join([b.reduced(o, seen[o.name], keep) for o, keep in parts.values()], g + '_0'), GROUPS.index(g))
    sources = {g: [o for o, _ in parts.values()] for g, parts in members.items()}
    atlas = {}
    for name, groups, mean in (('w_%slaf' % b.MODEL, ('gun',), MEANS[0]),
                               ('w_%slafm' % b.MODEL, ('cradle', 'gear', 'mount'), MEANS[1])):
        o = b.join([near[g] for g in groups], name)
        b.shade(o, 52)
        b.unwrap(o, 0.003, angle=78)
        parts = [s for g in groups for s in sources[g]]
        px = b.painted(b.bake(o, parts, a.size or NEAR_TEXTURE, 0.0025, 0.0070), parts, mean, name, nicks=NICKS)
        b.save_bmp(px, os.path.join(a.out, 'Maps', name + '.bmp'))
        for g in groups:
            atlas[g] = o
    levels = {g: [part_of(atlas[g], GROUPS.index(g))] for g in GROUPS}
    for g in GROUPS:                                     # the second level: the same texture
        x = b.duplicate(levels[g][0])
        b.decimate(x, NEAR_LEVEL.get(g, 0.26))
        b.shade(x, 65)
        levels[g].append(x)

    # The far levels: simplified solids of what is left to see, on one small texture.
    shapes = {g: [rounds.get(n, o) for n, (o, _) in parts.items() if n not in ('barrel', 'grip_screws', 'arc')]
              for g, parts in members.items()}
    far = []
    for i, (targets, voxel, _) in enumerate(FAR):
        for k, g in enumerate(GROUPS):
            o = b.blocky(shapes[g], voxel, targets[k], '%s_%d' % (g, i + 2))
            b.shade(o, 60)
            far.append(mark(o, i * len(GROUPS) + k))
    both = b.join(far, 'far')
    layout(both)
    core = b.black_core()
    core.location.x += SHIFT
    parts = [s for g in GROUPS for s in sources[g] if s != gun['barrel'] or b.BARREL_SEEN] + [core]
    # (Rays from 2 cm out: these levels lie deep in the source, and nearer ones start inside the pads.)
    px = b.painted(b.bake(both, parts, 2 * (a.size or FAR_TEXTURE), 0.020, 0.050), parts, 0.185, 'w_%slaflod' % b.MODEL, halved=True)
    b.save_bmp(px, os.path.join(a.out, 'Maps', 'w_%slaflod.bmp' % b.MODEL))
    for i in range(len(FAR)):
        for k, g in enumerate(GROUPS):
            levels[g].append(part_of(both, i * len(GROUPS) + k))

    rig = h.load(os.path.join(a.game, 'w_mg42Crouch.4ds'))
    mats = rig['materials']
    rig['materials'] = [b.textured(mats[i], 'w_%s%s.bmp' % (b.MODEL, name)) for i, name in ((1, 'laf'), (0, 'lafm'), (2, 'belt'), (3, 'laflod'))]
    old = {f['name']: f for f in rig['frames']}
    seat = old['SEAT00']['pos']
    base = old['lafeta']['pos']

    def lods(g, origin):
        near_material = 1 if g == 'gun' else 2
        return [b.level(o, b.placer(UP, AHEAD, origin), near_material if i < 2 else 4, DISTANCES[i])
                for i, o in enumerate(levels[g])]

    frames = [visual(old['lafeta'], 'lafeta', 0, base, lods('mount', base)),
              dict(old['SEAT00']),
              dict(old['HORT00'], parent=2, pos=minus(HORT, seat)),
              visual(old['lafeta'], 'zavora', 3, (0, 0, 0), lods('gear', HORT)),
              dict(old['VERT00'], parent=3, pos=minus(VERT, HORT)),
              visual(old['lafeta'], 'koliba', 5, (0, 0, 0), lods('cradle', VERT)),
              dict(visual(old['BARREL00_00'], 'BARREL00_00', 5, (0, 0, 0), lods('gun', VERT)),
                   params='itemid%d,%s' % (ITEM, LIMITS))]
    barrel = len(frames)
    closed_inside(frames[-1]['lods'][0], b.placer(UP, AHEAD, VERT)(EYE, b.SIGHT_LINE, 0))

    def dummy(name, pos, rot=(0.0, 0.0, 0.0, 1.0), parent=barrel, like=None):
        frames.append(dict(old[like or name], name=name, parent=parent, pos=tuple(pos), rot=rot))

    def at(x, y, z):                                     # source point -> the barrel's space
        return b.placer(UP, AHEAD, VERT)(x, y, z)

    dummy('SHDUM00', at(b.MUZZLE + SHIFT, b.BORE, 0))
    dummy('CARDUM00', at(*case_place(SHIFT)), b.eject_rotation(), like='SHDUM00')
    dummy('CAMERAFPV', at(EYE, b.SIGHT_LINE, 0))
    donor = [sum(old[n]['pos'][k] for n in ('SEAT00', 'HORT00', 'VERT00', 'BARREL00_00', 'CAMERA3RD')) for k in range(3)]
    dummy('CAMERA3RD', minus(donor, VERT), old['CAMERA3RD']['rot'])
    # The left hand on the elevating wheel, the right one on the remote trigger. Both stay with the gear.
    for name, x, y, z in (('LWS', -0.170, -0.120, -0.100), ('RWS', -0.170, -0.120, 0.085)):
        dummy(name, b.placer(UP, AHEAD, HORT)(x, y, z), old[name]['rot'], parent=3)

    round_lods = [b.level(o, b.placer(0, 0), 3, d) for o, d in zip((low_round, far_round), BELT_DISTANCES)]
    hanging = [b.level(strip(o), b.placer(0, 0), 3, d) for o, d in zip((low_round, far_round), BELT_DISTANCES)]
    belt = {}
    for i in range(LOOSE):
        name = 'naboj%02d' % (i + 1)
        belt[name] = FIRST + i * PITCH
        pos, rot = round_pose(belt[name])
        frames.append(dict(visual(old['naboj01'], name, barrel, pos, round_lods), rot=rot))
    belt['ammo07'] = FIRST + LOOSE * PITCH
    frames.append(visual(old['ammo07'], 'ammo07', barrel, round_pose(belt['ammo07'])[0], hanging))
    rig['frames'] = frames
    h.save(rig, os.path.join(a.out, 'Models', 'w_%sCrouch.4ds' % b.MODEL))
    total = [0] * 4
    for f in frames:
        if f.get('lods'):
            n = b.count(f)
            print('%-12s %s' % (f['name'], n))
            for i, v in enumerate(n):
                total[i] += v
    print('w_%sCrouch: %s vertices' % (b.MODEL, total))
    build_shot(a, {f['name']: f for f in frames}, belt)


def layout(o):
    """b.unwrap's, with the far levels' texture scales by level."""
    for k, v in enumerate(o.data.attributes['part'].data):
        v.value = v.value // len(GROUPS) * 100 + v.value % len(GROUPS)
    kept = [v.value for v in o.data.attributes['part'].data]
    o.data.attributes['part'].data.foreach_set('value', [v // 100 * 2 for v in kept])       # what b.unwrap reads
    b.unwrap(o, 0.005, {i: spec[2] for i, spec in enumerate(FAR)})
    o.data.attributes['part'].data.foreach_set('value', [v // 100 * len(GROUPS) + v % 100 for v in kept])


def build_shot(a, frames, belt, model='Crouch', recoil=RECOIL, shake=None, place=round_pose):
    """One shot: the gun recoils in the cradle, the belt moves on by a round. `place`: of a round, by its metres along the belt.

    The donor's first-person camera also tips up by 2 degrees. It has no sights to look over, only a crosshair; here that
    put the top of the rear sight in the middle of the picture, where the front sight's tip belongs, for as long as the
    gun fires. So this eye stays where it is while the gun comes back, along the line of the sights, and only SHAKEs. (No
    roll: the game takes only the direction from the camera's frame.)
    """
    path = os.path.join(a.game, 'w_mg42%s_f00_00.5DS' % model)
    donor = h5.load(path)
    info = {o['name']: h5.tracks(donor, o) for o in donor['objects']}

    def values(name, track):
        return [(t, h5.key(donor, name, track, t)) for t in info[name][track][0]]

    still = (0.0, 0.0, 0.0, 1.0)
    rest = frames['BARREL00_00']['pos']
    objects = [('BARREL00_00', {'rot': [(0, still), (FRAMES, still)],
                                'pos': [(0, rest), (1, (rest[0], rest[1], rest[2] - recoil)), (5, rest), (FRAMES, rest)]})]
    eye = frames['CAMERAFPV']['pos']

    def turned(up, side):
        x, y = (math.sin(math.radians(v) / 2) for v in (up, side))
        return (x, y, 0.0, math.sqrt(1 - x * x - y * y))

    objects.append(('CAMERAFPV', {'rot': [(t, turned(up, side)) for t, up, side in shake or SHAKE],
                                  'pos': [(0, eye), (1, (eye[0], eye[1], eye[2] + recoil)), (5, eye), (FRAMES, eye)]}))
    if 'CAMERA3RD' in info:
        moves = values('CAMERA3RD', 'pos')
        eye, first = frames['CAMERA3RD']['pos'], moves[0][1]
        objects.append(('CAMERA3RD', {'rot': values('CAMERA3RD', 'rot'),
                                      'pos': [(t, tuple(e + p - q for e, p, q in zip(eye, v, first))) for t, v in moves]}))
    for name, s in belt.items():
        steps = [(t, place(s - PITCH * u)) for t, u in ((0, 0), (1, 0.3), (2, 0.65), (3, 0.9), (4, 1), (5, 0), (FRAMES, 0))]
        keys = {'pos': [(t, p) for t, (p, _) in steps]}
        if name != 'ammo07':
            keys['rot'] = [(t, q) for t, (_, q) in steps]
        else:                                            # straight up; its first round then enters the bend
            top = steps[0][1][0]
            keys['pos'] = [(t, (top[0], top[1] + PITCH * u, top[2]))
                           for t, u in ((0, 0), (1, 0.3), (2, 0.65), (3, 0.9), (4, 1), (5, 0), (FRAMES, 0))]
        objects.append((name, keys))
    data = h5.build(FRAMES, objects, donor['raw'][6:14])
    with open(os.path.join(a.out, 'Models', 'w_%s%s_f00_00.5DS' % (b.MODEL, model)), 'wb') as f:
        f.write(data)


def main():
    a = b.parse_args()
    for d in ('Models', 'Maps'):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    if a.stage == 'belt':                                # by itself, to try it out
        b.reset()
        print([b.triangles(o) for o in build_belt(a)])
    else:
        build(a)


if __name__ == '__main__':
    main()

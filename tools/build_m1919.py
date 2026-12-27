"""Builds the stationary Browning M1919A4s, in place of the game's own and with their names, item (34) and gunner's poses:

    w_1919Crouch    on the M2 tripod with steep legs, as the game's stands on its walls
    w_1919Lie       on the tripod as low as it is, the gunner lies (needs Tables/anim.sav, below)
    w_1919Stand     on long legs, the gunner stands
    la_Jeepsas      the SAS Jeep: only the gun, its mount and its belt are new
    cla_jeepsas     the Jeep's wreck, with the burnt gun

    blender -b --factory-startup -P tools/build_m1919.py -- --glb DIR --game MODELS --out DIR [--size N]

--glb   holds M1919A4, M1919Mounts and Belt1917 (_textured.glb, _BaseColor / _ORM / _Normal .png)
--game  the unpacked game's w_1919Crouch.4ds, w_1919Crouch_f00_00.5DS, la_Jeepsas.4ds (the one in Patch.dta: the game loads
        that), la_Jeepsas_f01_00.5DS and cla_jeepsas.4ds
--out   gets Models/ (the five models and a shot for each gun) and Maps/w_m1919gun.bmp, w_m1919mnt.bmp (all mounts),
        w_m1919belt.bmp, w_m1919lod.bmp (far levels), w_m1919bur.bmp and w_m1919bul.bmp (burnt)

What moves the parts, NN the seat (00 on the ground, 01 in the Jeep):
    lafeta / Box04      stand still: the tripod; the bracket on the Jeep's cowl
    HORTNN > vidlice    turns with the gun: the pintle; the Jeep's fork
    VERTNN > truhlik    the Jeep only: the ammunition box on its tray, turns and tilts but does not recoil
    BARRELNN_00         the gun; a shot pushes it back a little
    zaver               the bolt's handle, goes back and forth with every shot
    naboj01-06, ammo    the belt's rounds, and what hangs down from them

In the sources +X is ahead, 0 the receiver's rear face, the bore at y 0.06; every set of M1919Mounts stands aside by a few metres (SETS).
The Jeep's other frames stay as they are. docs/Weapon_Pipeline.md explains the steps ("A gun on a vehicle").

The game takes a gunner's pose from Tables/anim.sav by the item's projectile type and the stance. The Browning's type has no lying one:
w_1919Lie needs a table whose slot 7 (type 1 + 3 x stance 2) names the MG 42's, '(mg42lie'.
"""
import json
import math
import os
import struct
import sys
import tempfile
import zlib

import bmesh
import bpy
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_mg34 as b           # noqa: E402
import build_mg34_ground as g    # noqa: E402
import build_mg34_lafette as l   # noqa: E402
import hd2_4ds as h              # noqa: E402
import hd2_5ds as h5             # noqa: E402

ITEM = 34
PIVOT = (0.3495, 0.026)                      # the pin the gun turns about (source x, y)
SIGHT, EYE = 0.148, -0.150                   # the line of the sights, and the first-person eye on it
MUZZLE = 0.887
FEED = (0.3037, 0.088)                       # the middle of a round in the feedway
# The real gun drops its cases from its underside, where the gunner never sees them. They are drawn over the gun, so they start where
# the gunner sees the receiver's right edge, below the bolt's handle, and fly to the right (tools/build_mg34_lafette.py, case_place).
CASES, EJECT = (0.250, 0.046, 0.071), (1.0, 0.15, 0.35)
RECOIL, FRAMES = 0.008, 10
BOLT = ((0, 0.0), (1, 0.095), (2, 0.0), (FRAMES, 0.0))       # the handle's way back
SHAKE = ((0, 0.0, 0.0), (1, 0.6, 0.18), (2, -0.3, -0.24), (3, 0.12, 0.12), (5, 0.0, 0.0), (FRAMES, 0.0, 0.0))

# ---- the belt: out of the feedway and its tray, a bend, straight down ----
l.WAY = ((0.046, 0.0), (0.024, 90.0))
l.PITCH, l.FIRST, l.LOOSE = 0.0155, 0.006, 6
l.FEED_X, l.FEED_Y = FEED
# The empty cloth on the other side: metres to the bend, its radius, pieces.
EMPTY = ((0.036, 0.0), (0.014, 86.0)), 8

ROUNDS = ['naboj%02d' % (i + 1) for i in range(l.LOOSE)]       # the loose rounds' frames
IN_BOX = 14, FEED[0], -0.050, -0.082         # the Jeep's belt lying in its box: rounds, and where the first one lies (source x, y, z)

# ---- the shared functions' values for this gun ----
b.MODEL, b.BORE_END = 'm1919', 0.0045
b.SIGHT_LINE = b.FRONT_TIP = SIGHT            # (the source's front sight needs no raising)
b.BARREL_SEEN, b.CORE = True, (0.595, 0.44)
b.WORLD_TURNED = {'barrel_jacket': 10, 'muzzle_bearing': 10}
b.PORT, b.EJECT = CASES, EJECT
l.EYE, l.CASES = EYE, CASES

# The sets of M1919Mounts: source z they stand at, and their parts.
SETS = {
    'pintle': (0.0, ('pintle', 'pintle_pin')), 'low': (0.0, ('tripod_head', 'legs_low', 'traversing_bar')), 'steep': (-2.0, ('legs_steep', 'steep_bar')),
    'long': (-4.0, ('legs_long', 'long_struts')), 'bracket': (-6.0, ('jeep_bracket', 'jeep_knob')), 'fork': (-6.0, ('jeep_fork', 'jeep_pin')),
    'box': (-6.0, ('ammo_tray', 'ammo_box')),
}
HEAD = 'head'                                # the tripod's, for the steep and the long legs
GUN = ('gun', 'handle')
MOUNTS = (HEAD,) + tuple(SETS)
GROUPS = GUN + MOUNTS
KEEP = {'barrel_jacket': 0.62, 'barrel': 0.5, 'muzzle_bearing': 0.6, 'grip_screws': 0.5, 'legs_low': 0.85, 'legs_steep': 0.8, 'legs_long': 0.8, 'jeep_pin': 0.75}
TEXELS = {'long': 0.45, 'steep': 0.75, 'bracket': 1.3, 'fork': 1.4, 'box': 1.2, 'pintle': 1.3}      # the layout's scale
SECOND = {'gun': 0.30, 'handle': 0.35, 'pintle': 0.4, 'fork': 0.35}                                 # the second level's share (the others: SECOND_MOUNT)
SECOND_MOUNT = 0.36
# The far levels: triangles by group (of the tripods: the sides of a leg), voxel, texture scale, and what becomes the outline of a solid: thin
# sheet, and on the last level all of the mounts. A group that is not there is left out.
FAR = (({'gun': 520, 'pintle': 40, HEAD: 60, 'low': 6, 'steep': 6, 'long': 6, 'bracket': 90, 'fork': 90, 'box': 40}, 0.0050, 0.6, ('box',)),
       ({'gun': 150, 'pintle': 12, HEAD: 20, 'low': 4, 'steep': 4, 'long': 4, 'bracket': 24, 'fork': 24, 'box': 12}, 0.0075, 0.35,
        ('pintle', HEAD, 'bracket', 'fork', 'box')))
TRIPODS = ('low', 'steep', 'long')
TEXTURES = {'gun': (2048, 0.150), 'mnt': (2048, 0.200)}
WEAR = 0.45                                  # bright edges: the sources have some already, and this gun is all edges
BURNT = ((1.0, 0.93, 0.86), 0.42)            # colour, brightness
WRECK_DISTANCES = (12.0, 32.0, 0.0)


class Ground:
    def __init__(self, model, seat, seat_params, bore, rear, limits, camera, legs, hanging, shake):
        self.model, self.seat, self.seat_params = model, seat, seat_params
        self.up, self.ahead = bore - b.BORE, rear        # the bore above the ground, the receiver's rear face ahead of the origin
        self.limits, self.camera = limits, camera        # CAMERA3RD: place in the model, rotation
        self.legs, self.hanging, self.shake = legs, hanging, shake


# The grip is where the game's Browning has it: the gunner's body does not follow the gun. The places of the lying and the standing gunner are
# those of the MG 42s with these poses.
GUNS = (
    Ground('Crouch', None, None, 0.831, -0.049, 'up30,down35,left45,right45', None, (HEAD, 'steep'), 5, 1.0),
    Ground('Lie', (0.0, -0.002, -1.205), 'SEAT68,name7101', 0.242, -0.218, 'up8,down12,left45,right45',
           ((0.0, 1.290, -3.591), (-0.017, 0.0, 0.0, 0.99986)), ('low',), 5, 1.0),
    Ground('Stand', (0.081, 0.0, -0.640), 'SEAT28,name7101', 1.424, 0.139, 'up15,down5,left30,right30',
           ((0.081, 1.832, -3.174), (0.0, 0.0, 0.0, 1.0)), (HEAD, 'long'), 5, 1.0),
)
JEEP_BORE, JEEP_REAR = 1.122, 0.0585         # the same for the Jeep; its cowl's top is then the bracket's foot


# ---- meshes ------------------------------------------------------------------------------------------------

def load(a):
    """The parts of each group, {group: {part: object}}."""
    gun, mounts = b.load_source(a, 'M1919A4'), b.load_source(a, 'M1919Mounts')
    groups = {'gun': gun, 'handle': {'bolt_handle': gun.pop('bolt_handle')}}
    groups[HEAD] = {}
    for name, (_, parts) in SETS.items():
        groups[name] = {n: mounts[n] for n in parts}
    x = groups[HEAD]['head_alone'] = b.duplicate(mounts['tripod_head'])       # (by itself: under the low legs it is partly hidden)
    x.name = 'head_alone'
    for v in x.data.vertices:
        v.co.y += 8.0
    return groups


def aside(group):
    return -8.0 if group == HEAD else SETS[group][0] if group in SETS else 0.0


def kept_visible_faces(a, objects):
    """b.visible_faces, which takes minutes for all these mounts: kept in the temporary folder as long as the sources are the same."""
    crc = 0
    for n in ('M1919A4', 'M1919Mounts'):
        with open(os.path.join(a.glb, n + '_textured.glb'), 'rb') as f:
            crc = zlib.crc32(f.read(), crc)
    path = os.path.join(tempfile.gettempdir(), 'm1919_seen_%08x.json' % crc)
    if os.path.exists(path):
        with open(path) as f:
            return {n: set(v) for n, v in json.load(f).items()}
    seen = b.visible_faces(objects, 40)
    with open(path, 'w') as f:
        json.dump({n: sorted(v) for n, v in seen.items()}, f)
    return seen


def lying_rounds(piece, count, x, y, z):
    """A layer of the belt lying in the box, beside each other from z on (source)."""
    copies = []
    for i in range(count):
        o = b.duplicate(piece)
        for v in o.data.vertices:                        # Blender's y is the source's -z
            v.co.x += x
            v.co.y += -(z - i * l.PITCH)
            v.co.z += y
        copies.append(o)
    return b.join(copies, 'lying')


def rod(points, sides, name, reach=0.0):
    """A plain rod along a cloud of points (n x 3), as thick as they are at its two halves; `reach`: longer at the end nearer the head."""
    middle = points.mean(0)
    axis = np.linalg.svd(points - middle, full_matrices=False)[2][0]
    axis = axis * (1 if axis[2] > 0 else -1)             # up, to the head
    along = (points - middle) @ axis
    away = np.linalg.norm(points - middle - along[:, None] * axis, axis=1)
    side = np.cross(axis, (0.0, 1.0, 0.0) if abs(axis[1]) < 0.9 else (1.0, 0.0, 0.0))
    side /= np.linalg.norm(side)
    up = np.cross(axis, side)
    ends = []
    for at, half in ((along.min(), along < 0), (along.max() + reach, along >= 0)):
        radius = np.median(away[half]) * (1.1 if sides < 6 else 1.0)
        ends.append([middle + at * axis + radius * (math.cos(t) * side + math.sin(t) * up)
                     for t in (2 * math.pi * k / sides for k in range(sides))])
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(p) for e in ends for p in e], [], [(k, (k + 1) % sides, sides + (k + 1) % sides, sides + k) for k in range(sides)])
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def far_tripod(objects, sides, name):
    """A tripod from far away. Simplifying tears its thin legs to pieces, so they are plain rods here, on cones for feet."""
    made = []
    for o in objects:
        part = o.name.split('.')[0]
        p = np.array([v.co for v in o.data.vertices])
        if part == 'tripod_head':
            made.append(b.hull([o], 8 * sides, name + part))
            continue
        thin = 'legs' not in part
        if thin and sides < 6:
            continue
        if part.endswith('bar'):
            made.append(rod(p, 4, name + part))
            continue
        x, y = p[:, 0] - PIVOT[0], p[:, 1] - round(p[:, 1].mean())       # (every set stands aside by whole metres)
        out = np.hypot(x, y) > (0.03 if thin else 0.06)
        for k, leg in enumerate((x > 0, (x < 0) & (y > 0), (x < 0) & (y < 0))):
            q = p[out & leg]
            foot = q[:, 2] < q[:, 2].min() + 0.045
            if thin:
                made.append(rod(q, 3, '%s%s%d' % (name, part, k)))
                continue
            made.append(rod(q[~foot], sides, '%s%s%d' % (name, part, k), 0.03))
            me = bpy.data.meshes.new(name)
            me.from_pydata([tuple(v) for v in q[foot]], [], [])
            cup = bpy.data.objects.new(name, me)
            made.append(b.hull([cup], 3 * sides, '%sfoot%d' % (name, k)))
    o = b.join(made, name)
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(o.data)
    bm.free()
    return o


def make_levels(a, groups):
    """All levels of every group, {group: [object of each level]}, and the four textures."""
    everything = [o for parts in groups.values() for o in parts.values()]
    seen = kept_visible_faces(a, everything)
    levels = {}
    for kind, members in (('gun', GUN), ('mnt', MOUNTS)):
        near = []
        for n in members:
            o = b.join([b.reduced(o, seen[o.name], KEEP.get(p, 1.0)) for p, o in groups[n].items()], n + '_0')
            near.append(g.tag(o, GROUPS.index(n), TEXELS.get(n, 1.0)))
        name = 'w_%s%s' % (b.MODEL, kind)
        o = b.join(near, name)
        b.shade(o, 45)
        b.unwrap(o, 0.002, angle=76)
        sources = [s for n in members for s in groups[n].values()]
        size, mean = TEXTURES[kind]
        px = b.painted(b.bake(o, sources, a.size or size, 0.0020, 0.0055), sources, mean, name, nicks=0.3, wear=WEAR)
        b.save_bmp(px, os.path.join(a.out, 'Maps', name + '.bmp'))
        if kind == 'gun':
            b.save_bmp(burnt(px, 2), os.path.join(a.out, 'Maps', 'w_%sbur.bmp' % b.MODEL))
        for n in members:
            first = l.part_of(o, GROUPS.index(n))
            second = b.duplicate(first)
            b.decimate(second, SECOND.get(n, SECOND_MOUNT))
            b.shade(second, 65)
            levels[n] = [first, second]

    solid = b.solids(groups['gun'])
    shapes = {n: list(parts.values()) for n, parts in groups.items()}
    shapes['gun'] = [solid.get(n, o) for n, o in groups['gun'].items() if n not in ('barrel', 'grip_screws', 'grip')] + [groups['gun']['grip']]
    far, order = [], []
    for i, (targets, voxel, texels, hulls) in enumerate(FAR):
        for n, amount in targets.items():
            name = '%s_%d' % (n, i + 2)
            o = far_tripod(shapes[n], amount, name) if n in TRIPODS else b.hull(shapes[n], amount, name) if n in hulls else \
                b.blocky(shapes[n], voxel, amount, name)
            b.shade(o, 60)
            far.append(g.tag(o, len(order), texels * (TEXELS['long'] if n == 'long' else 1.0)))
            order.append((i, n))
    both = b.join(far, 'far')
    b.unwrap(both, 0.004)
    sources = everything + [b.black_core()]
    px = b.painted(b.bake(both, sources, 2 * (a.size or 512), 0.020, 0.050), sources, 0.185, 'w_%slod' % b.MODEL, halved=True)
    b.save_bmp(px, os.path.join(a.out, 'Maps', 'w_%slod.bmp' % b.MODEL))
    b.save_bmp(burnt(px, 1), os.path.join(a.out, 'Maps', 'w_%sbul.bmp' % b.MODEL))
    for k, (i, n) in enumerate(order):
        levels[n].append(l.part_of(both, k))
    return levels


def burnt(px, smaller):
    """The texture after a fire: soot over it, rust in patches."""
    if smaller > 1:
        n = px.shape[0] // smaller
        px = px.reshape(n, smaller, n, smaller, 3).mean((1, 3))
    n = px.shape[0]
    rng = np.random.default_rng(3)
    cloud = np.zeros((n, n))
    for cells, weight in ((8, 0.40), (24, 0.35), (80, 0.25)):
        grid = rng.random((cells + 1, cells + 1))
        at = np.linspace(0, cells, n, endpoint=False)
        i, f = at.astype(int), (at % 1)
        rows = grid[i] * (1 - f)[:, None] + grid[i + 1] * f[:, None]
        cloud += weight * (rows[:, i] * (1 - f) + rows[:, i + 1] * f)
    rust = np.clip((cloud - 0.52) / 0.10, 0, 1)[..., None] * 0.55
    grey = px.mean(2, keepdims=True)
    colour, bright = BURNT
    black = (0.35 * px + 0.65 * grey) * colour * bright
    return black * (1 - rust) + (0.35 + grey) * np.array((0.27, 0.155, 0.085)) * rust


def build_belt(a):
    """A round in its loop of cloth, and an empty piece of the belt; one texture for both."""
    parts = b.load_source(a, 'Belt1917')
    round_ = [parts[n] for n in ('case', 'bullet', 'cloth_loop')]
    seen = b.visible_faces(list(parts.values()), 40)
    near = [g.tag(b.join([b.reduced(o, seen[o.name], 1.0) for o in round_], 'round'), 0, 1.0),
            g.tag(b.reduced(parts['cloth_empty'], seen['cloth_empty'], 1.0), 1, 1.0)]
    o = b.join(near, 'belt')
    b.shade(o, 50)
    b.unwrap(o, 0.008)
    sources = list(parts.values())
    name = 'w_%sbelt' % b.MODEL
    px = b.painted(b.bake(o, sources, a.size or 512, 0.0010, 0.0030), sources, 0.36, name, shade=0.6, nicks=0.3)
    b.save_bmp(px, os.path.join(a.out, 'Maps', name + '.bmp'))
    made = []
    for part, near, share in ((0, 0.62, 0.45), (1, 1.0, 1.0)):
        first = l.part_of(o, part)
        if near < 1:                                     # (18 of them hang at the gun)
            b.decimate(first, near)
            b.shade(first, 50)
        if part:                                         # (the empty piece lies 12 cm ahead of the round in the source)
            for v in first.data.vertices:
                v.co.x -= 0.120
        far = b.duplicate(first)
        if share < 1:
            b.decimate(far, share)
            b.shade(far, 70)
        made.append((first, far))
    return made


# ---- the models --------------------------------------------------------------------------------------------

def merged(parts):
    """Levels as one: the same place, their faces by material."""
    out = dict(parts[0], vertices=b''.join(p['vertices'] for p in parts), groups=[])
    base, by_material = 0, {}
    for p in parts:
        for q in p['groups']:
            faces = by_material.setdefault(q['material'], [])
            faces += [i + base for i in struct.unpack('<%dH' % (len(q['faces']) // 2), q['faces'])]
        base += len(p['vertices']) // 32
    assert base < 65536
    out['groups'] = [{'faces': struct.pack('<%dH' % len(f), *f), 'material': m} for m, f in by_material.items()]
    return out


class Place:
    """Where the gun is in a model: the bore's height, the receiver's rear face, the pivot's x, and the materials' numbers."""

    def __init__(self, levels, up, ahead, side, near_gun, near_mount, belt, far):
        self.levels, self.up, self.ahead, self.side = levels, up, ahead, side
        self.materials = {'gun': near_gun, 'mnt': near_mount, 'belt': belt, 'far': far}
        self.pivot = (side, PIVOT[1] + up, PIVOT[0] + ahead)

    def lods(self, groups, frame, distances=l.DISTANCES, skip=0):
        """The levels of `groups` in the space of a frame at `frame` (in the model)."""
        made = []
        count = max(len(self.levels[n]) for n in groups) - skip
        for i in range(count):
            parts = []
            for n in groups:
                if i + skip < len(self.levels[n]):
                    material = self.materials['far' if i + skip > 1 else 'gun' if n in GUN else 'mnt']
                    origin = (frame[0] - self.side + aside(n), frame[1], frame[2])
                    parts.append(b.level(self.levels[n][i + skip], b.placer(self.up, self.ahead, origin), material, distances[i]))
            made.append(merged(parts))
        return made

    def on_gun(self, x, y, z, direction=False):
        """A source point in the space of the gun's frame, which is at the pivot."""
        return b.placer(self.up, self.ahead, (0.0, self.pivot[1], self.pivot[2]))(x, y, z, direction)


def belt_place(s):
    return l.round_pose(s, None, PIVOT)


def empty_strip(piece):
    """The empty cloth, out of the feedway's other side and down, in the gun's space (source)."""
    way, count = EMPTY
    copies = []
    for i in range(count):
        z, y, t = l.along_belt(0.010 + i * l.PITCH, way)
        x = b.duplicate(piece)
        c, s = math.cos(t), math.sin(t)
        for v in x.data.vertices:                        # Blender's y is the source's -z
            across, up = -v.co.y, v.co.z
            v.co.y, v.co.z = -(-z + across * c + up * s), y - across * s + up * c
            v.co.x += FEED[0]
        x.data.update()
        copies.append(x)
    o = b.join(copies, 'empty')
    b.shade(o, 70)
    return o


def gun_frames(place, old, like, parent, number, hanging, belt_meshes, names):
    """The gun's children: dummies, handle, belt. `old`: the donor's frames; `like`: a visual of it; `parent`: BARREL's number."""
    (round_near, round_far), (empty_near, empty_far) = belt_meshes
    frames = []

    def dummy(name, pos, rot=(0.0, 0.0, 0.0, 1.0), like_name=None):
        frames.append(dict(old[like_name or name], name=name, parent=parent, pos=tuple(pos), rot=tuple(rot)))

    dummy('SHDUM' + number, place.on_gun(MUZZLE, b.BORE, 0))
    dummy('CARDUM' + number, place.on_gun(*l.case_place()), b.eject_rotation(), 'SHDUM' + number)
    dummy(names['eye'], place.on_gun(EYE, SIGHT, 0))
    frames.append(l.visual(like, names['handle'], parent, (0, 0, 0), place.lods(('handle',), place.pivot, l.DISTANCES[:1] + (12.0,))))
    ends = l.BELT_DISTANCES
    rounds = [b.level(o, b.placer(0, 0), place.materials['belt'], d) for o, d in zip((round_near, round_far), ends)]
    belt = {}
    for i in range(l.LOOSE):
        name = names['rounds'][i]
        belt[name] = l.FIRST + i * l.PITCH
        pos, rot = belt_place(belt[name])
        frames.append(dict(l.visual(like, name, parent, pos, rounds), rot=rot))
    belt[names['strip']] = l.FIRST + l.LOOSE * l.PITCH
    frames.append(l.visual(like, names['strip'], parent, belt_place(belt[names['strip']])[0],
                           [b.level(l.strip(o, hanging), b.placer(0, 0), place.materials['belt'], d) for o, d in zip((round_near, round_far), ends)]))
    cloth = b.placer(0.0, 0.0, (0.0, PIVOT[1], PIVOT[0]))
    frames.append(l.visual(like, 'pas_prazdny', parent, (0, 0, 0), [b.level(empty_strip(empty_near), cloth, place.materials['belt'], ends[1])]))
    return frames, belt


def materials(rig, slots, burnt_ones=False):
    """Puts the new textures into the materials `slots` (numbers from 1), on the donor's gun material."""
    like = next(m for m in rig['materials'] if m['diffuse_map'].upper() == 'W_1919FPV.BMP')
    names = ('bur', 'mnt', 'belt', 'bul') if burnt_ones else ('gun', 'mnt', 'belt', 'lod')
    for i, slot in enumerate(slots):
        rig['materials'][slot - 1] = b.textured(like, 'w_%s%s.bmp' % (b.MODEL, names[i] if i < 4 else names[0]))


def world(frames, number):
    """A frame's place in the model (no frame of these rigs above the gun is turned)."""
    p = [0.0, 0.0, 0.0]
    while number:
        f = frames[number - 1]
        p = [x + y for x, y in zip(p, f['pos'])]
        number = f['parent']
    return tuple(p)


def totals(name, frames, wanted=None):
    total = [0] * 4
    for f in frames:
        if f.get('lods') and (wanted is None or f['name'] in wanted):
            n = b.count(f)
            print('  %-12s %s' % (f['name'], n))
            for i, v in enumerate(n):
                total[i] += v
    print('%s: %s vertices' % (name, total))


def build_ground(a, gun, levels, belt_meshes):
    rig = h.load(os.path.join(a.game, 'w_1919Crouch.4ds'))
    old = {f['name']: f for f in rig['frames']}
    number = {f['name']: i for i, f in enumerate(rig['frames'], 1)}
    side = gun.seat[0] if gun.seat else 0.0
    place = Place(levels, gun.up, gun.ahead, side, 1, 2, 3, 4)
    materials(rig, range(1, 5))
    del rig['materials'][4:]
    seat = dict(old['SEAT00'], pos=gun.seat or old['SEAT00']['pos'], params=gun.seat_params or old['SEAT00']['params'])
    # What the donor has on its gun, in the model: the hands keep their distance from the grip, which is where the donor's is.
    camera = gun.camera or (world(rig['frames'], number['CAMERA3RD']), old['CAMERA3RD']['rot'])
    like = old['BARREL00_00']
    frames = [l.visual(like, 'lafeta', 0, (0, 0, 0), place.lods(gun.legs, (0, 0, 0))),
              seat,
              dict(old['HORT00'], parent=2, pos=l.minus(place.pivot, seat['pos'])),
              l.visual(like, 'vidlice', 3, (0, 0, 0), place.lods(('pintle',), place.pivot)),
              dict(old['VERT00'], parent=3, pos=(0.0, 0.0, 0.0)),
              dict(l.visual(like, 'BARREL00_00', 5, (0, 0, 0), place.lods(('gun',), place.pivot)),
                   params='matid12,itemid%d,%s,hs180,vs180' % (ITEM, gun.limits))]
    frames[0]['params'] = old['lafeta']['params']
    barrel = len(frames)
    more, belt = gun_frames(place, old, like, barrel, '00', gun.hanging, belt_meshes,
                            {'eye': 'cameraFPV', 'handle': 'Zaver', 'rounds': ROUNDS, 'strip': 'pas01'})
    frames += more
    frames.append(dict(old['CAMERA3RD'], parent=barrel, pos=l.minus(camera[0], place.pivot), rot=camera[1]))
    donor = GUNS[0]                                      # the hands' places are the crouching donor's, from its own grip
    shift = (0.0, gun.up - donor.up, gun.ahead - donor.ahead)
    for name in ('LWS', 'RWS'):
        at = world(rig['frames'], number[name])
        frames.append(dict(old[name], parent=barrel, pos=tuple(p + q - r for p, q, r in zip(at, shift, (0.0, *place.pivot[1:])))))
    if 'steep' in gun.legs:
        # The game keeps soldiers out of one box about all of the gun. These feet stand on a wall, 40 cm up; the donor's small triangle
        # on the ground brings the box down there. Without it a soldier who leaves the gun gets under the box, and is stuck.
        ground = old['stupacka01']
        frames.append(dict(ground, parent=0, lods=[dict(d, groups=[dict(q, material=2) for q in d['groups']]) for d in ground['lods']]))
    if gun.model == 'Lie':
        # A soldier who lies can turn only over a low gun, and the raised sight makes the game's box too high (37 cm): the box leaves the gun out.
        next(f for f in frames if f['name'] == 'BARREL00_00')['rflags'] |= h.VISUAL_NOT_IN_BOX
    rig['frames'] = frames
    name = 'w_1919' + gun.model
    h.save(rig, os.path.join(a.out, 'Models', name + '.4ds'))
    totals(name, frames)
    build_shot(a, 'w_1919Crouch_f00_00.5DS', name + '_f00_00.5DS', {f['name']: f for f in frames}, belt, 'BARREL00_00', 'cameraFPV', 'Zaver', gun.shake)


def build_jeep(a, levels, belt_meshes):
    """The Jeep: its own frames keep their numbers, places and meshes; the gun's take the new meshes, and the new frames come last."""
    rig = h.load(os.path.join(a.game, 'la_Jeepsas.4ds'))
    frames = rig['frames']
    old = {f['name']: dict(f) for f in frames}
    number = {f['name']: i for i, f in enumerate(frames, 1)}
    live = {f['name']: f for f in frames}
    side = world(frames, number['BARREL01_00'])[0]
    place = Place(levels, JEEP_BORE - b.BORE, JEEP_REAR, side, 34, 35, 36, 37)
    materials(rig, range(34, 41))                        # (nothing but the old gun used these seven)
    seat, post = world(frames, number['SEAT01']), world(frames, number['Box04'])
    at = world(frames, number['CAMERA3RD0'])
    barrel = number['BARREL01_00']
    live['HORT01']['pos'] = l.minus(place.pivot, seat)
    live['VERT01']['pos'] = live['BARREL01_00']['pos'] = (0.0, 0.0, 0.0)
    live['BARREL01_00']['lods'] = place.lods(('gun',), place.pivot)
    live['Box04']['lods'] = place.lods(('bracket',), post)
    more, belt = gun_frames(place, old, old['BARREL01_00'], barrel, '01', 6, belt_meshes,
                            {'eye': 'CAMERAFPVStatic', 'handle': 'zaver', 'rounds': ['Object01'] + ROUNDS[1:], 'strip': 'ammo'})
    for f in more:
        if f['name'] in live:
            # Only what hung on the old gun may take a new mesh: Object03, for one, is the Jeep's bonnet.
            assert frames[number[f['name']] - 1]['parent'] == barrel, f['name']
            live[f['name']].update({k: f[k] for k in ('pos', 'rot', 'lods') if k in f})
        else:
            frames.append(f)
    live['CAMERA3RD0']['pos'] = l.minus(at, place.pivot)
    # The Jeep's own hands were beside the old gun's; the tripod gun's hold the pistol grip, with the seated gunner too.
    donor = h.load(os.path.join(a.game, 'w_1919Crouch.4ds'))['frames']
    for i, f in enumerate(donor, 1):
        if f['name'] in ('LWS', 'RWS'):
            x, y, z = world(donor, i)
            live[f['name']].update(pos=place.on_gun(z - GUNS[0].ahead, y - GUNS[0].up, x), rot=f['rot'])
    like = old['BARREL01_00']
    frames += [l.visual(like, 'vidlice', number['HORT01'], (0, 0, 0), place.lods(('fork',), place.pivot)),
               l.visual(like, 'truhlik', number['VERT01'], (0, 0, 0), place.lods(('box',), place.pivot))]
    lying = b.level(lying_rounds(belt_meshes[0][1], *IN_BOX), place.on_gun, place.materials['belt'], 0.0)
    frames[-1]['lods'][0] = merged([frames[-1]['lods'][0], lying])
    names = [f['name'] for f in frames]
    assert len(set(names)) == len(names), sorted(n for n in names if names.count(n) > 1)
    h.save(rig, os.path.join(a.out, 'Models', 'la_Jeepsas.4ds'))
    totals('la_Jeepsas', frames, {'BARREL01_00', 'Box04', 'vidlice', 'truhlik'} | {f['name'] for f in more})
    build_shot(a, 'la_Jeepsas_f01_00.5DS', 'la_Jeepsas_f01_00.5DS', {f['name']: f for f in frames}, belt, 'BARREL01_00', 'CAMERAFPVStatic', 'zaver', 1.0)
    build_wreck(a, place)


def build_wreck(a, place):
    """The wreck's gun, hanging in its fork as the game's does."""
    rig = h.load(os.path.join(a.game, 'cla_jeepsas.4ds'))
    first = len(rig['materials'])
    rig['materials'] += [dict(rig['materials'][0])] * 4
    materials(rig, range(first + 1, first + 5), True)
    del rig['materials'][first + 1:first + 3]            # the mount and the gun share the burnt texture of the far levels
    place.materials = {'gun': first + 1, 'mnt': first + 2, 'far': first + 2}
    live = {f['name']: f for f in rig['frames']}
    gun, post = live['BARREL01_00'], live['Box04']
    gun['pos'] = place.pivot
    gun['lods'] = place.lods(('gun',), place.pivot, WRECK_DISTANCES, 1)
    post['lods'] = place.lods(('bracket', 'fork'), post['pos'], (15.0, 0.0), 2)
    h.save(rig, os.path.join(a.out, 'Models', 'cla_jeepsas.4ds'))
    totals('cla_jeepsas', rig['frames'], {'BARREL01_00', 'Box04'})


def build_shot(a, donor_name, name, frames, belt, barrel, eye, handle, shake):
    """One shot: the gun jumps back, the bolt's handle goes back and forth, the belt moves on by a round. The gunner's eye stays where it is and only
    shakes a little: the donor's tips up, off the line of the sights."""
    donor = h5.load(os.path.join(a.game, donor_name))
    still = (0.0, 0.0, 0.0, 1.0)

    def moved(f, ahead, up=0.0):
        x, y, z = f['pos']
        return (x, y + up, z + ahead)

    def turned(up, side):
        x, y = (math.sin(math.radians(v * shake) / 2) for v in (up, side))
        return (x, y, 0.0, math.sqrt(1 - x * x - y * y))

    kick = ((0, 0.0), (1, RECOIL), (3, 0.0), (FRAMES, 0.0))
    objects = [(barrel, {'rot': [(0, still), (FRAMES, still)], 'pos': [(t, moved(frames[barrel], -d)) for t, d in kick]}),
               (eye, {'rot': [(t, turned(u, s)) for t, u, s in SHAKE], 'pos': [(t, moved(frames[eye], d)) for t, d in kick]}),
               (handle, {'pos': [(t, moved(frames[handle], -d)) for t, d in BOLT]})]
    steps = ((0, 0), (1, 0.45), (2, 1), (3, 0), (FRAMES, 0))     # (at the third frame every round is where the next one was)
    for part, s in belt.items():
        if part in ('pas01', 'ammo'):
            objects.append((part, {'pos': [(t, moved(frames[part], 0.0, l.PITCH * u)) for t, u in steps]}))
        else:
            poses = [(t, belt_place(s - l.PITCH * u)) for t, u in steps]
            objects.append((part, {'pos': [(t, p) for t, (p, _) in poses], 'rot': [(t, q) for t, (_, q) in poses]}))
    with open(os.path.join(a.out, 'Models', name), 'wb') as f:
        f.write(h5.build(FRAMES, objects, donor['raw'][6:14]))


def main():
    a = b.parse_args('ground,jeep')
    for d in ('Models', 'Maps'):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    b.reset().cycles.samples = 4
    belt_meshes = build_belt(a)
    levels = make_levels(a, load(a))
    if 'ground' in a.stage:
        for gun in GUNS:
            build_ground(a, gun, levels, belt_meshes)
    if 'jeep' in a.stage:
        build_jeep(a, levels, belt_meshes)


if __name__ == '__main__':
    main()

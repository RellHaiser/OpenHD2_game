"""Builds the carried MG 34 with its Gurttrommel 34 belt drum: first-person model, carried model and textures.

    blender -b --factory-startup -P tools/build_mg34.py -- --glb DIR --game MODELS --out DIR [--stage fpv,world,picture]

--glb   holds MG34_textured.glb and Gurttrommel34_textured.glb with their _BaseColor / _ORM / _Normal .png
--game  the unpacked game's models: the rig comes from the Degtyarev (w_degFPV, w_deg), whose first-person
        animations the MG 34 uses, and the right hand's grip from the Bren (the same carry mode, a pistol grip)
--out   gets Models/w_mg34FPV.4ds, Models/w_mg34.4ds and Maps/w_mg34gun.bmp, w_mg34drum.bmp, w_mg34lod.bmp,
        wi_ge-mg34.bmp (the inventory's picture)

The source has +X to the muzzle, +Y up, +Z to the gun's right (glTF), in metres; the bore is at y 0.06.
docs/Weapon_Pipeline.md explains the steps.
"""
import argparse
import math
import os
import struct
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hd2_4ds as h      # noqa: E402
import hd2_5ds as h5     # noqa: E402
import paint             # noqa: E402
import surf              # noqa: E402

# ---- which gun (tools/build_mg42.py sets its own values over these) ----
SOURCE, MODEL = 'MG34', 'mg34'      # the source's files, and what the game's files are named after
DRUM_SHIFT = (0.0, 0.0, 0.0)        # the drum's source is made to this gun's

# ---- where the gun sits on the donor's rig (source x, y, z -> frame's x = z, y = y + UP, z = x + AHEAD) ----
SIGHT_LINE = 0.1358                  # source height of the line level with the rear notch's shoulders
FRONT_TIP = 0.1320                   # the front post's height in the source; raised to the sight line
FPV_UP = 0.056 - SIGHT_LINE          # the aimed pose holds the weapon 0.056 below the eye
FPV_AHEAD = -0.200                   # the trigger under the donor's trigger finger
WORLD_UP, WORLD_AHEAD = -0.050, -0.051   # the pistol grip in the donor's right hand; the bore at the donor's height
BORE = 0.060
MUZZLE = 0.884
# Where the cases leave and which way. The real port is on the underside, but cases thrown down, as the Bren's and the
# Degtyarev's are, are never seen: below the picture in first person, on the ground at once when prone. So they start
# beside the receiver, ahead of the port, and fly right, up and forward.
PORT = (0.180, 0.045, 0.032)         # source
EJECT = (0.6, 0.9, 1.0)              # in the frame's space
# The magazine frame in fpv_weapon's space, as every animation holds it when it is on the gun.
MAGAZINE = (0.0014, 0.0253, 0.0979)  # (turned half around the vertical)
DRUM_CENTRE = (0.118, 0.055, -0.085) # source
BUTT, BACK_LINK = (-0.335, 0.040), 0.224   # the butt's end in the source; the frame `backlink`, z
CORE = (0.495, 0.46)                 # black_core: its middle along the bore, and its length
BORE_END = 0.0                       # radius of the disc that ends a blind bore: too deep for visible_faces' rays, but light would show without it
BARREL_SEEN = False                  # it is painted where the far levels' jackets are open: the core is then two plates behind it

# Share of the triangles each part keeps. The player sees the top and the left side from behind.
FPV_KEEP = {
    'barrel_jacket': 0.80, 'bipod_head': 0.70, 'front_bushing': 0.80, 'muzzle_booster': 0.75, 'aa_sight_band': 0.70,
    'barrel': 0.6, 'grip_screws': 0.6, 'buttstock': 0.7, 'stock_ferrule': 0.6,
}
DRUM_KEEP = {'drum_body': 0.75, 'drum_lid': 0.80, 'sliding_door': 0.80, 'carry_handle': 0.65}
# Sizes of the textures, and the share of texels a part has that is far from the eye or behind it.
FPV_TEXTURE, DRUM_TEXTURE, WORLD_TEXTURE = 2048, 1024, 1024
FPV_TEXELS = {'buttstock': 0.45, 'stock_ferrule': 0.45, 'bipod_leg_l': 0.5, 'bipod_leg_r': 0.5, 'bipod_head': 0.6, 'grip_panels': 0.7,
              'grip_frame': 0.7, 'grip_screws': 0.7, 'muzzle_booster': 0.7, 'front_bushing': 0.7, 'barrel': 0.5}
# The first-person hand is a fist around the narrow grips of 2003: at its true 34 mm the fingertips are inside this grip.
GRIP_WIDTH = 0.82
# Gun and drum triangles; voxel size of the simplified shape (0: part by part, below); metres up to which it is drawn.
WORLD_LEVELS = ((0, 180, 0, 5.0), (520, 90, 0.005, 12.0), (210, 40, 0.005, 25.0), (110, 16, 0.005, 0.0))
# The nearest level part by part: sides of a turned shape, or triangles and the voxel size.
WORLD_TURNED = {'barrel_jacket': 12, 'muzzle_booster': 10, 'stock_ferrule': 10}
WORLD_HULLS = {}                     # a sheet box with holes as one solid shape: its triangles, and the box (source) it lies in
WORLD_PARTS = {
    'receiver': (380, 0.0020), 'top_cover': (170, 0.0015), 'front_bushing': (150, 0.0012), 'aa_sight_band': (60, 0.0015),
    'bipod_head': (90, 0.0015), 'bipod_leg_l': (60, 0.0012), 'bipod_leg_r': (60, 0.0012), 'buttstock': (130, 0.0025),
    'cocking_handle': (50, 0.0010), 'front_sight': (24, 0.0006), 'grip_panels': (80, 0.0012), 'grip_frame': (40, 0.0012),
    'rear_sight': (90, 0.0008), 'rear_sight_base': (50, 0.0010), 'trigger': (16, 0.0008), 'trigger_guard': (70, 0.0008),
}


def parse_args(stages='fpv,world,picture'):
    ap = argparse.ArgumentParser()
    ap.add_argument('--glb', required=True)
    ap.add_argument('--game', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--stage', default=stages)
    ap.add_argument('--size', type=int, help='sides of the textures, smaller for a quick look')
    return ap.parse_args(sys.argv[sys.argv.index('--') + 1:])


# ---- source ------------------------------------------------------------------------------------------------

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    import addon_utils
    addon_utils.enable('io_scene_gltf2')
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 12
    scene.cycles.use_denoising = False
    return scene


MAPS = ('base', 'orm', 'normal', 'position')
SOCKETS = {}                                             # material: (its emission, {map: the socket that gives it})


def source_material(name, base, orm, normal=None):
    """A material that shows one of MAPS at a time (show). `base`, `orm`, `normal`: a picture's path, or a colour."""
    mat = bpy.data.materials.new(name + '_source')
    mat.use_nodes = True
    t = mat.node_tree
    t.nodes.clear()

    def colour(value, data):
        if isinstance(value, str):
            n = t.nodes.new('ShaderNodeTexImage')
            n.image = bpy.data.images.load(value)
            n.image.colorspace_settings.name = 'Non-Color' if data else 'sRGB'
        else:
            n = t.nodes.new('ShaderNodeRGB')
            n.outputs[0].default_value = (*value, 1)
        return n.outputs[0]

    place = t.nodes.new('ShaderNodeNewGeometry')
    facing = place.outputs['Normal']
    if normal:
        bump = t.nodes.new('ShaderNodeNormalMap')
        t.links.new(colour(normal, True), bump.inputs['Color'])
        facing = bump.outputs[0]
    emit, out = t.nodes.new('ShaderNodeEmission'), t.nodes.new('ShaderNodeOutputMaterial')
    t.links.new(emit.outputs[0], out.inputs['Surface'])
    SOCKETS[mat.name] = emit, dict(zip(MAPS, (colour(base, False), colour(orm, True), facing, place.outputs['Position'])))
    show(mat, 'base')
    return mat


def lit(mat):
    """Shows a source's colour with its shade and light from above, for the inventory's picture: painted() is for textures."""
    t, (emit, sockets) = mat.node_tree, SOCKETS[mat.name]

    def node(kind, operation, *inputs):
        n = t.nodes.new(kind)
        n.operation = operation
        for socket, v in zip(n.inputs, inputs):
            if isinstance(v, tuple):
                socket.default_value = v
            else:
                t.links.new(v, socket)
        return n.outputs['Vector' if operation != 'DOT_PRODUCT' else 'Value']
    red = node('ShaderNodeVectorMath', 'DOT_PRODUCT', sockets['orm'], (1.0, 0.0, 0.0))
    up = node('ShaderNodeVectorMath', 'DOT_PRODUCT', sockets['normal'], (0.0, 0.0, 0.42))
    light = node('ShaderNodeVectorMath', 'ADD', up, (0.78, 0.78, 0.78))
    shaded = node('ShaderNodeVectorMath', 'MULTIPLY', light, node('ShaderNodeVectorMath', 'MULTIPLY', red, red))
    t.links.new(node('ShaderNodeVectorMath', 'MULTIPLY', sockets['base'], shaded), emit.inputs['Color'])


def show(mat, which):
    emit, sockets = SOCKETS[mat.name]
    mat.node_tree.links.new(sockets[which], emit.inputs['Color'])


def load_source(a, name):
    """The glb's meshes in world space, {part: object}, with the source's maps."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=os.path.join(a.glb, name + '_textured.glb'))
    new = [o for o in bpy.data.objects if o not in before]
    mat = source_material(name, *(os.path.join(a.glb, '%s_%s.png' % (name, m)) for m in ('BaseColor', 'ORM', 'Normal')))
    parts = {}
    for o in new:
        if o.type == 'MESH':
            m = o.matrix_world.copy()
            o.parent = None
            o.matrix_world = m
            o.data.transform(m)
            o.matrix_world.identity()
            o.data.materials.clear()
            o.data.materials.append(mat)
            parts[o.name.split('.')[0]] = o
    for o in new:
        if o.type != 'MESH':
            bpy.data.objects.remove(o)
    if 'front_sight' in parts:
        for v in parts['front_sight'].data.vertices:     # Blender's z is the source's y
            if v.co.z > 0.1:
                v.co.z = 0.1 + (v.co.z - 0.1) * (SIGHT_LINE - 0.1) / (FRONT_TIP - 0.1)
    return parts


def load_gun(a):
    return load_source(a, SOURCE)


def load_drum(a):
    """The Gurttrommel 34, where it hangs at this gun."""
    parts = load_source(a, 'Gurttrommel34')
    x, y, z = DRUM_SHIFT
    for o in parts.values():
        for v in o.data.vertices:
            v.co += Vector((x, -z, y))
    return parts


# ---- meshes ------------------------------------------------------------------------------------------------

def sphere(n):
    """n directions, evenly spread."""
    g = math.pi * (3 - math.sqrt(5))
    return [Vector((math.cos(g * i) * math.sqrt(1 - z * z), math.sin(g * i) * math.sqrt(1 - z * z), z))
            for i in range(n) for z in [1 - (2 * i + 1) / n]]


def visible_faces(objects, rays=48):
    """Which faces something outside can see: {object name: set of face numbers}."""
    verts, faces = [], []
    for o in objects:
        base = len(verts)
        verts += [v.co.copy() for v in o.data.vertices]
        faces += [[base + i for i in p.vertices] for p in o.data.polygons]
    tree = BVHTree.FromPolygons(verts, faces)
    dirs = sphere(rays * 2)
    seen = {}
    for o in objects:
        keep = seen[o.name] = set()
        co = o.data.vertices
        for p in o.data.polygons:
            if BORE_END and o.name.split('.')[0] == 'barrel' and p.normal.x > 0.9 and \
                    math.hypot(p.center.y, p.center.z - BORE) < BORE_END:
                keep.add(p.index)
                continue
            # Points all over the face and close to its edge: of a large one often only a rim is to be seen.
            points = [p.center] + [p.center.lerp(co[i].co, 0.7) for i in p.vertices]
            ring = [p.center.lerp(co[i].co, 0.96) for i in p.vertices]
            for q, w in zip(ring, ring[1:] + ring[:1]):
                steps = min(16, max(1, math.ceil((w - q).length / 0.003)))
                points += [q.lerp(w, k / steps) for k in range(steps)]
            n = p.normal
            for d in dirs:
                if d.dot(n) > 0.05 and any(tree.ray_cast(q + n * 2e-5, d)[0] is None for q in points):
                    keep.add(p.index)
                    break
    return seen


def reduced(o, keep_faces, share):
    """A copy of part `o`: only the faces seen, welded, flat faces joined, reduced to `share` of its triangles."""
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.index not in keep_faces], context='FACES')
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-5)
    bmesh.ops.dissolve_degenerate(bm, dist=2e-5, edges=bm.edges)
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(1.0), verts=bm.verts, edges=bm.edges)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    me = bpy.data.meshes.new(o.name + '_low')
    bm.to_mesh(me)
    bm.free()
    me.uv_layers.clear() if hasattr(me.uv_layers, 'clear') else [me.uv_layers.remove(u) for u in list(me.uv_layers)]
    low = bpy.data.objects.new(o.name + '_low', me)
    bpy.context.scene.collection.objects.link(low)
    if share < 1:
        decimate(low, share)
    return low


def apply_modifiers(o):
    bpy.context.view_layer.objects.active = o
    for m in list(o.modifiers):
        with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o]):
            bpy.ops.object.modifier_apply(modifier=m.name)


def decimate(o, share):
    m = o.modifiers.new('d', 'DECIMATE')
    m.ratio = share
    m.use_collapse_triangulate = True
    before = triangles(o)
    apply_modifiers(o)
    print('  %s: %d of %d triangles' % (o.name, triangles(o), before))


def join(objects, name):
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in objects:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    if len(objects) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = name
    return o


def shade(o, angle=42):
    """Smooth, with an edge sharper than `angle` kept sharp; larger faces lead the normals."""
    me = o.data
    me.shade_smooth()
    me.set_sharp_from_angle(angle=math.radians(angle))
    m = o.modifiers.new('n', 'WEIGHTED_NORMAL')
    m.keep_sharp = True
    apply_modifiers(o)


def unwrap(o, margin, scales=None, angle=66):
    """A layout of its own, in islands that turn by up to `angle` (more: fewer seams). `scales`: {level: size of its islands}, by the face attribute "part"."""
    for x in bpy.context.selected_objects:
        x.select_set(False)
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(angle), island_margin=0, area_weight=0.0, correct_aspect=False)
    bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.average_islands_scale()
    if scales or 'texels' in o.data.attributes:
        bpy.ops.object.mode_set(mode='OBJECT')
        uv = o.data.uv_layers.active.data
        size = [scales[v.value // 2] for v in o.data.attributes['part'].data] if scales else \
            [v.value for v in o.data.attributes['texels'].data]
        for p, share in zip(o.data.polygons, size):
            for l in p.loop_indices:
                uv[l].uv *= share
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.select_all(action='SELECT')
    bpy.ops.uv.pack_islands(rotate=True, margin_method='FRACTION', margin=margin, shape_method='CONCAVE')
    bpy.ops.object.mode_set(mode='OBJECT')


# ---- textures ----------------------------------------------------------------------------------------------

def bake(low, sources, size, out, depth):
    """The sources' maps on `low`'s own layout, {map: size x size x 3}, row 0 at the bottom, and the texels it uses.
    Rays start `out` above the low surface and end `depth` from there."""
    img = bpy.data.images.new(low.name, size, size, float_buffer=True, is_data=True)
    mat = bpy.data.materials.new(low.name)
    mat.use_nodes = True
    n = mat.node_tree.nodes.new('ShaderNodeTexImage')
    n.image = img
    mat.node_tree.nodes.active = n
    low.data.materials.clear()
    low.data.materials.append(mat)
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in sources:
        o.hide_render = False
        o.select_set(True)
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    maps = {}
    for which in MAPS:
        for m in {m for o in sources for m in o.data.materials}:
            show(m, which)
        bpy.ops.object.bake(type='EMIT', use_selected_to_active=True, cage_extrusion=out, max_ray_distance=depth,
                            margin=3, margin_type='EXTEND', use_clear=True)
        px = np.empty(size * size * 4, 'f4')
        img.pixels.foreach_get(px)
        maps[which] = px.reshape(size, size, 4)[..., :3].copy()
    return maps, island_mask(low, size)


def island_mask(o, size):
    """The texels the layout uses."""
    mask = np.zeros((size, size), bool)
    me = o.data
    me.calc_loop_triangles()
    uv = np.array([l.uv[:] for l in me.uv_layers.active.data]) * size
    for t in me.loop_triangles:
        a, b, c = uv[list(t.loops)]
        lo = np.clip(np.floor(np.minimum(np.minimum(a, b), c)).astype(int), 0, size - 1)
        hi = np.clip(np.ceil(np.maximum(np.maximum(a, b), c)).astype(int), 0, size - 1)
        x, y = np.meshgrid(np.arange(lo[0], hi[0] + 1) + .5, np.arange(lo[1], hi[1] + 1) + .5)
        d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
        if abs(d) < 1e-9:
            continue
        u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / d
        v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / d
        mask[lo[1]:hi[1] + 1, lo[0]:hi[0] + 1] |= (u >= 0) & (v >= 0) & (u + v <= 1)
    return mask


class Edges:
    """A source's mesh for surf.edges: welded, in the game's axes."""
    def __init__(self, o):
        co = np.array([v.co[:] for v in o.data.vertices])
        _, first, same = np.unique(np.round(co / 2e-6).astype(np.int64), axis=0, return_index=True, return_inverse=True)
        self.v = game_axes(co[first])
        same = same.reshape(-1)
        self.f = [[int(same[i]) for i in p.vertices] for p in o.data.polygons]


def game_axes(v):
    """Blender's (x, -z, y) of a source point -> the game's (z, y, x)."""
    return np.stack((-v[..., 1], v[..., 2], v[..., 0]), -1)


def srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, 12.92 * x, 1.055 * x ** (1 / 2.4) - 0.055)


def grown(mask):
    """A texel more all around."""
    for ax in (0, 1):
        mask = mask | np.roll(mask, 1, ax) | np.roll(mask, -1, ax)
    return mask


def painted(baked, sources, mean, name, sharp=0.35, shade=0.0, halved=False, nicks=1.0, wear=1.0):
    """The game's one texture from the sources' maps (docs/Weapon_Pipeline.md, "What to paint in"): the source's own colours,
    with uneven steel, broken wear, light from above and dark gaps. `mean`: how bright. `shade`: the darkest the covered
    places get, for what a reload shows. `halved`: baked at twice the size, for a texture whose texels are wider than the wear
    on the edges, which would come out as dots. `nicks`, `wear`: surf.metal's."""
    maps, mask = baked
    size = mask.shape[0]
    used = grown(mask)
    base = srgb(maps['base'][used].astype(float)) * 255
    covered, rough, metal = maps['orm'][used].astype(float).T
    n = game_axes(maps['normal'][used].astype(float))
    n /= np.maximum(np.linalg.norm(n, axis=1), 1e-6)[:, None]
    p = game_axes(maps['position'][used].astype(float))
    black = (base.max(1) < 1) & (covered < 0.01)         # black_core
    missed = ~p.any(1)                                   # a ray that found nothing: filled from around it, below
    covered = np.maximum(covered, shade)
    noise = surf.par(paint.noise)
    d = np.asarray(surf.edges(None, [Edges(o) for o in sources], p), float)
    steel = metal > 0.5
    colour = surf.metal(base, p, n, covered, d, noise, steel, nicks=0.0 if halved else nicks, wear=wear)
    # Wood and bakelite: their own grain, rubbed lighter at the edges, a dull shine.
    other = base * (0.88 + 0.24 * noise(p, 60, 3))[:, None]
    rubbed = surf.ss(1.2, 0.1, d * 1e3) * surf.ss(0.28, 0.72, noise(p, 200, 1)) * 0.30
    other += (base * 0.9 + 22 - other) * rubbed[:, None]
    other *= ((0.32 + 0.68 * covered ** 1.15) * (0.95 + 0.18 * n[:, 1]))[:, None]
    other += (surf._studio_spec(n, rough) * covered * 18)[:, None] * (1.05, 0.95, 0.80)
    colour = np.where(steel[:, None], colour, other)
    colour[black] = 0
    px = np.zeros((size, size, 3))
    px[used] = np.clip(colour / 255, 0, 1)
    used[used] = ~missed
    px[~used] = 0
    if halved:
        size //= 2
        weight = used.reshape(size, 2, size, 2).sum((1, 3))
        px = px.reshape(size, 2, size, 2, 3).sum((1, 3)) / np.maximum(weight, 1)[..., None]
        used, mask = weight > 0, mask.reshape(size, 2, size, 2).any((1, 3))
    px = bled(px, used, 60 if halved else 12)            # (coarse levels lie deep in the source, where many rays miss)
    soft = px.copy()
    for ax in (0, 1):
        soft = (np.roll(soft, 1, ax) + 2 * soft + np.roll(soft, -1, ax)) / 4
    px = np.clip(px + sharp * (px - soft), 0, 1)         # sharpened: the game filters it again
    weights = (0.299, 0.587, 0.114)
    first = (px @ weights)[mask].mean()
    for _ in range(8):                                   # to the wanted brightness; the lightest places stay as they are
        now = (px @ weights)[mask].mean()
        k = mean / now
        px = px * k / (1 + (k - 1) * px)
    lum = (px @ weights)[mask]
    chroma = (px.max(2) - px.min(2))[mask]
    print('%s: mean %.2f (was %.2f) p5 %.2f p95 %.2f colour %.2f (%.0f%% of the texture used)' % (
        name, lum.mean(), first, *np.percentile(lum, (5, 95)), chroma.mean(), 100 * mask.mean()))
    return px


def bled(px, used, steps):
    """Colours carried past the edges of the layout's pieces, or the game's smaller copies mix in the black between them."""
    px, used = px.copy(), used.copy()
    for _ in range(steps):
        total, count = np.zeros_like(px), np.zeros(used.shape)
        for step, ax in ((1, 0), (-1, 0), (1, 1), (-1, 1)):
            total += np.roll(px * used[..., None], step, ax)
            count += np.roll(used, step, ax)
        new = ~used & (count > 0)
        px[new] = total[new] / count[new][:, None]
        used |= new
    return px


def save_bmp(px, path):
    height, width = px.shape[:2]
    rows = (np.clip(px[..., ::-1], 0, 1) * 255 + 0.5).astype(np.uint8)       # blue first, row 0 at the bottom
    assert width % 4 == 0
    data = rows.tobytes()
    with open(path, 'wb') as f:
        f.write(struct.pack('<2sIHHI', b'BM', 54 + len(data), 0, 0, 54))
        f.write(struct.pack('<IiiHHIIiiII', 40, width, height, 1, 24, 0, len(data), 2835, 2835, 0, 0))
        f.write(data)


# ---- 4ds ---------------------------------------------------------------------------------------------------

def level(o, place, material, metres=0.0, turned=False):
    """A 4ds mesh level from object `o`. `place` turns a source point (x, y, z) into the frame's space.
    Blender holds the source's (x, y, z) as (x, -z, y)."""
    me = o.data
    me.calc_loop_triangles()
    if hasattr(me, 'calc_normals_split'):
        me.calc_normals_split()
    uv = me.uv_layers.active.data
    normals = me.corner_normals
    index, verts, faces = {}, [], []
    for t in me.loop_triangles:
        tri = []
        for l in t.loops:
            v = me.loops[l].vertex_index
            n = normals[l].vector
            key = (v, round(n.x, 2), round(n.y, 2), round(n.z, 2), round(uv[l].uv.x, 5), round(uv[l].uv.y, 5))
            if key not in index:
                index[key] = len(verts)
                c = me.vertices[v].co
                p = place(c.x, c.z, -c.y)
                q = place(n.x, n.z, -n.y, True)
                verts.append(struct.pack('<8f', *p, *q, uv[l].uv.x, 1 - uv[l].uv.y))
            tri.append(index[key])
        if len(set(tri)) == 3:
            faces.append(struct.pack('<3H', *reversed(tri)))      # the mirrored space turns the faces around
    assert len(verts) < 65535
    return {'distance': metres * metres, 'unk': 0, 'vertices': b''.join(verts),
            'groups': [{'faces': b''.join(faces), 'material': material}]}


def placer(up, ahead, origin=(0, 0, 0), turned=False):
    """source (x, y, z) -> the frame's space, about a frame at `origin` (`turned`: half around the vertical)."""
    def place(x, y, z, direction=False):
        p = (z, y, x) if direction else (z - origin[0], y + up - origin[1], x + ahead - origin[2])
        return (-p[0], p[1], -p[2]) if turned else p
    return place


def textured(donor, name):
    m = dict(donor)
    m['diffuse_map'] = name.upper()
    return m


def by_name(model, name):
    return next(f for f in model['frames'] if f['name'].lower() == name.lower())


def count(f):
    return [len(l['vertices']) // 32 for l in f['lods']]


# ---- the two models ----------------------------------------------------------------------------------------

def build_fpv(a):
    reset()
    gun, drum = load_gun(a), load_drum(a)
    for n in ('grip_frame', 'grip_panels', 'grip_screws'):
        for v in gun[n].data.vertices:
            v.co.y *= GRIP_WIDTH
    handle = gun.pop('cocking_handle')
    seen = visible_faces(list(gun.values()) + [handle])
    # The drum by itself, as the reload takes it off the gun; more rays, for the inside behind the belt's narrow slot.
    seen.update(visible_faces(list(drum.values()), 400))
    low = {n: reduced(o, seen[o.name], FPV_KEEP.get(n, 1.0)) for n, o in gun.items()}
    low['cocking_handle'] = reduced(handle, seen[handle.name], 1.0)
    for n, o in low.items():
        share = [FPV_TEXELS.get(n, 1.0)] * len(o.data.polygons)
        if n == 'barrel_jacket':                         # its inside, seen through the holes
            for i, f in enumerate(o.data.polygons):
                if f.normal.dot(f.center - Vector((f.center.x, 0, BORE))) < 0:
                    share[i] = 0.3
        o.data.attributes.new('texels', 'FLOAT', 'FACE').data.foreach_set('value', share)
    drum_low = join([reduced(o, seen[o.name], DRUM_KEEP.get(n, 1.0)) for n, o in drum.items()], 'drum')
    # One layout for the gun and its handle, which is a part of its own on the rig.
    cock = low.pop('cocking_handle')
    cock.data.attributes.new('is_cock', 'INT', 'FACE').data.foreach_set('value', [1] * len(cock.data.polygons))
    body = join(list(low.values()) + [cock], 'gun')
    # The drum's inside is seen in the reload: not black.
    for o, size, name, mean, dark, sources in (
            (body, a.size or FPV_TEXTURE, 'w_%sgun' % MODEL, 0.165, 0.0, list(gun.values()) + [handle]),
            (drum_low, a.size or DRUM_TEXTURE, 'w_%sdrum' % MODEL, 0.155, 0.35, list(drum.values()))):
        shade(o)
        unwrap(o, 0.0015)
        px = painted(bake(o, sources, size, 0.0015, 0.00375), sources, mean, name, shade=dark)
        save_bmp(px, os.path.join(a.out, 'Maps', name + '.bmp'))
    flags = [d.value for d in body.data.attributes['is_cock'].data]
    cock = duplicate(body)
    for o, want in ((body, 0), (cock, 1)):
        drop_faces(o, [i for i, v in enumerate(flags) if v != want])

    rig = h.load(os.path.join(a.game, 'w_degFPV.4ds'))
    plain, flash_mat = rig['materials'][0], rig['materials'][1]
    rig['materials'] = [textured(plain, 'w_%sgun.bmp' % MODEL), flash_mat, textured(plain, 'w_%sdrum.bmp' % MODEL)]
    up, ahead = FPV_UP, FPV_AHEAD
    f = by_name(rig, 'fpv_weapon')
    base = f['pos']
    f['lods'] = [level(body, placer(up, ahead), 1)]
    c = by_name(rig, 'cock')
    c['lods'] = [level(cock, placer(up, ahead, c['pos'], True), 1)]
    m = by_name(rig, 'magazine')
    m['lods'] = [level(drum_low, placer(up, ahead, MAGAZINE, True), 3)]
    m['pos'] = tuple(p + q for p, q in zip(base, MAGAZINE))
    m['rot'] = (0.0, 1.0, 0.0, 0.0)
    # The donor's animations hold these four at the Degtyarev's muzzle and port. They find frames by exact name,
    # the game in any case: with capitals the frames stay where they are put here.
    bore = BORE + up
    for name, pos in (('blsdum', (0.0, bore, MUZZLE + ahead + 0.05)), ('flash', (0.0, bore, MUZZLE + ahead + 0.105)),
                      ('cardum', (PORT[2], PORT[1] + up, PORT[0] + ahead)), ('shdum', (0.0, bore, -0.135))):
        d = by_name(rig, name)
        d['pos'], d['name'] = pos, name.capitalize()
    by_name(rig, 'Cardum')['rot'] = eject_rotation()
    h.save(rig, os.path.join(a.out, 'Models', 'w_%sFPV.4ds' % MODEL))
    print('w_%sFPV: gun %s, handle %s, drum %s vertices' % (MODEL, count(f), count(c), count(m)))


def eject_rotation():
    """The rotation of `cardum`: cases fly along its y axis and lie along its z axis."""
    y = Vector(EJECT).normalized()
    z = (Vector((0, 0, 1)) - y * y.z).normalized()
    return h5.matrix_quat([list(y.cross(z)), list(y), list(z)])


def drop_faces(o, numbers):
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bm.faces.ensure_lookup_table()
    normals = o.data.corner_normals
    kept = {}
    for f in bm.faces:
        kept[f.index] = [normals[l.index].vector.copy() for l in f.loops]
    gone = set(numbers)
    order = [i for i in range(len(bm.faces)) if i not in gone]
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in numbers], context='FACES')
    bm.to_mesh(o.data)
    bm.free()
    o.data.normals_split_custom_set([n for i in order for n in kept[i]])


def turned(o, sides, tolerance=0.0012):
    """A round part about the bore as a plain turned shape: its outline, `sides` around. Holes are left to the texture."""
    tree = BVHTree.FromPolygons([v.co for v in o.data.vertices], [p.vertices[:] for p in o.data.polygons])
    lo, hi = min(v.co.x for v in o.data.vertices), max(v.co.x for v in o.data.vertices)
    outline = []
    for i in range(81):
        x = lo + 1e-4 + (hi - lo - 2e-4) * i / 80
        radii = []
        for k in range(24):
            d = Vector((0, math.cos(k * math.pi / 12), math.sin(k * math.pi / 12)))
            hit = tree.ray_cast(Vector((x, 0, BORE)) + d * 0.1, -d, 0.1)
            radii.append(0.1 - hit[3] if hit[0] else 0.0)
        outline.append((x, sorted(radii)[16]))           # what most of the way round has: neither holes nor lugs

    def simplify(points):
        (x0, r0), (x1, r1) = points[0], points[-1]
        off = [abs(r - (r0 + (r1 - r0) * (x - x0) / (x1 - x0))) for x, r in points]
        k = off.index(max(off))
        return simplify(points[:k + 1])[:-1] + simplify(points[k:]) if off[k] > tolerance else [points[0], points[-1]]

    rings = simplify(outline)
    bm = bmesh.new()
    loops = [[bm.verts.new((x, r * math.cos(t), BORE + r * math.sin(t)))
              for t in (2 * math.pi * (k + 0.5) / sides for k in range(sides))] for x, r in rings]
    for a, b in zip(loops, loops[1:]):
        for k in range(sides):
            bm.faces.new((a[k], a[(k + 1) % sides], b[(k + 1) % sides], b[k]))
    bm.faces.new(loops[0])
    bm.faces.new(loops[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.triangulate(bm, faces=bm.faces)
    me = bpy.data.meshes.new(o.name + '_turned')
    bm.to_mesh(me)
    bm.free()
    out = bpy.data.objects.new(o.name + '_turned', me)
    bpy.context.scene.collection.objects.link(out)
    return out


def triangles(o):
    o.data.calc_loop_triangles()
    return len(o.data.loop_triangles)


def duplicate(o):
    c = o.copy()
    c.data = o.data.copy()
    bpy.context.scene.collection.objects.link(c)
    return c


def blocky(objects, voxel, target, name):
    """One closed, simple shape of all the objects: what is left of a gun some metres away."""
    o = join([duplicate(o) for o in objects], name)
    m = o.modifiers.new('r', 'REMESH')
    m.mode, m.voxel_size, m.adaptivity = 'VOXEL', voxel, 0.0
    apply_modifiers(o)
    decimate(o, target / triangles(o))
    return o


def hull(objects, target, name):
    """The drum is thin sheet, which `blocky` tears: its outline as one solid shape."""
    bm = bmesh.new()
    for o in objects:
        bm.from_mesh(o.data)
    result = bmesh.ops.convex_hull(bm, input=bm.verts)
    keep = {f for f in result['geom'] if isinstance(f, bmesh.types.BMFace)}
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f not in keep], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bmesh.ops.triangulate(bm, faces=bm.faces)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    decimate(o, min(1.0, target / triangles(o)))
    return o


def solids(gun):
    """The plain shapes that stand for a gun's round and boxy parts from some metres away, {part: object}."""
    shapes = {n: turned(gun[n], sides) for n, sides in WORLD_TURNED.items()}
    for n, (target, lo, hi) in WORLD_HULLS.items():
        o = duplicate(gun[n])
        bm = bmesh.new()
        bm.from_mesh(o.data)
        x, y, z = ((lo[0], hi[0]), (-hi[2], -lo[2]), (lo[1], hi[1]))
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not all(p <= c <= q for c, (p, q) in zip(v.co, (x, y, z)))], context='VERTS')
        bm.to_mesh(o.data)
        bm.free()
        shapes[n] = hull([o], target, n + '_solid')
        bpy.data.objects.remove(o)
    return shapes


def black_core():
    if BARREL_SEEN:
        plates = []
        for size in ((CORE[1], 0.001, 0.042), (CORE[1], 0.042, 0.001)):
            bpy.ops.mesh.primitive_cube_add(size=1, location=(CORE[0], 0, BORE))
            bpy.context.active_object.scale = size
            bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
            plates.append(bpy.context.active_object)
        o = join(plates, 'core')
        o.data.materials.append(source_material('black', (0, 0, 0), (0, 0, 0)))
        return o
    bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=0.017, depth=CORE[1], location=(CORE[0], 0, BORE),
                                        rotation=(0, math.pi / 2, 0))
    o = bpy.context.active_object
    o.data.materials.append(source_material('black', (0, 0, 0), (0, 0, 0)))
    return o


def build_world(a):
    reset()
    gun, drum = load_gun(a), load_drum(a)
    rounds = solids(gun)
    shapes = {n: rounds.get(n, o) for n, o in gun.items() if n not in ('barrel', 'grip_screws')}
    levels = []                                          # the gun and the drum of each level
    for i, (gun_tris, drum_tris, voxel, _) in enumerate(WORLD_LEVELS):
        if voxel:
            pair = [blocky(list(shapes.values()), voxel, gun_tris, 'gun%d' % i)]
        else:
            pair = [join([blocky([gun[n]], size, tris, n + '_far') for n, (tris, size) in WORLD_PARTS.items()] +
                         [duplicate(o) for o in rounds.values()], 'gun0')]
        shell = hull([drum[n] for n in ('drum_body', 'drum_lid', 'sliding_door')], drum_tris, 'drum%d' % i)
        if not voxel:
            shell = join([shell] + [hull([drum[n]], 36, n + '_far') for n in ('lid_lever', 'carry_handle', 'lid_latch')], 'drum0')
        pair.append(shell)
        for k, o in enumerate(pair):
            shade(o, 50 if not voxel else 60)
            o.data.attributes.new('part', 'INT', 'FACE').data.foreach_set('value', [i * 2 + k] * len(o.data.polygons))
            levels.append(o)
    # One small texture for both and all levels: laid out and baked together, then taken apart.
    both = join(levels, 'both')
    unwrap(both, 0.003, {0: 1.0, 1: 0.6, 2: 0.35, 3: 0.25})
    # A black core in place of the barrel: a ray that finds nothing would take the colour of the hole's rim.
    sources = [o for n, o in gun.items() if n != 'barrel' or BARREL_SEEN] + list(drum.values()) + [black_core()]
    # The coarse levels lie deep in the source: their rays start further out, or the drum shows the red of its inside.
    flags = [v.value for v in both.data.attributes['part'].data]
    baked = []
    for coarse, out, depth in ((False, 0.006, 0.030), (True, 0.035, 0.065)):
        x = duplicate(both)
        drop_faces(x, [n for n, v in enumerate(flags) if (v >= 4) != coarse])
        baked.append(bake(x, sources, 2 * (a.size or WORLD_TEXTURE), out, depth))
        bpy.data.objects.remove(x)
    (maps, mask), (far_maps, far_mask) = baked
    near = grown(mask)
    maps = {k: np.where(near[..., None], v, far_maps[k]) for k, v in maps.items()}
    px = painted((maps, mask | far_mask), sources, 0.185, 'w_%slod' % MODEL, halved=True)
    save_bmp(px, os.path.join(a.out, 'Maps', 'w_%slod.bmp' % MODEL))

    rig = h.load(os.path.join(a.game, 'w_deg.4ds'))
    bren = h.load(os.path.join(a.game, 'w_bren.4ds'))
    mats = rig['materials']
    rig['materials'] = [textured(mats[0], 'w_%slod.bmp' % MODEL), mats[3], mats[4]]
    root, mag = by_name(rig, 'w_deg'), by_name(rig, 'mag2')
    root['name'] = 'w_' + MODEL
    centre = (DRUM_CENTRE[2], DRUM_CENTRE[1] + WORLD_UP, DRUM_CENTRE[0] + WORLD_AHEAD)
    mag['pos'] = centre
    root['lods'], mag['lods'] = [], []
    for i, spec in enumerate(WORLD_LEVELS):
        for k, (f, place) in enumerate(((root, placer(WORLD_UP, WORLD_AHEAD)),
                                        (mag, placer(WORLD_UP, WORLD_AHEAD, centre)))):
            x = duplicate(both)
            drop_faces(x, [n for n, v in enumerate(flags) if v != i * 2 + k])
            f['lods'].append(level(x, place, 1, spec[3]))
    bore = BORE + WORLD_UP
    flash = by_name(rig, 'flash')
    for g_ in flash['lods'][0]['groups']:
        g_['material'] = {5: 3, 4: 2}[g_['material']]
    for name, pos in (('blsdum', (0.0, bore, MUZZLE + WORLD_AHEAD)), ('flash', (0.0, bore, MUZZLE + WORLD_AHEAD + 0.158)),
                      ('cardum', (PORT[2], PORT[1] + WORLD_UP, PORT[0] + WORLD_AHEAD)), ('shdum', (0.0, bore, 0.040)),
                      ('backlink', (0.0, bore, BACK_LINK)), ('BUTT', (0.0, BUTT[1] + WORLD_UP, BUTT[0] + WORLD_AHEAD))):
        by_name(rig, name)['pos'] = pos
    by_name(rig, 'cardum')['rot'] = eject_rotation()
    # The hands: the Bren's, whose pistol grip and carry mode are the same, moved to this grip.
    right, left = by_name(rig, 'RW'), by_name(rig, 'LW')
    from_right = [p - q for p, q in zip(by_name(bren, 'LW')['pos'], by_name(bren, 'RW')['pos'])]
    right['pos'] = (-0.003, -0.008 + WORLD_UP, -0.012 + WORLD_AHEAD)
    left['pos'] = tuple(p + q for p, q in zip(right['pos'], from_right))
    for f, n in ((right, 'RW'), (left, 'LW')):
        f['rot'] = by_name(bren, n)['rot']
    h.save(rig, os.path.join(a.out, 'Models', 'w_%s.4ds' % MODEL))
    print('w_%s: gun %s, drum %s vertices' % (MODEL, count(root), count(mag)))


def build_picture(a):
    """The inventory picture: the gun from its right, muzzle up, on the menu's paper."""
    scene = reset()
    load_gun(a)
    load_drum(a)
    for name in (SOURCE, 'Gurttrommel34'):
        lit(bpy.data.materials[name + '_source'])
    width, height, k = 256, 128, 4
    cam = bpy.data.objects.new('camera', bpy.data.cameras.new('camera'))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type, cam.data.ortho_scale = 'ORTHO', 1.36
    cam.location = (0.285, -3, 0.012)
    cam.rotation_euler = (math.pi / 2, math.radians(24), 0)
    scene.render.film_transparent = True
    scene.view_settings.view_transform = 'Standard'
    scene.render.resolution_x, scene.render.resolution_y = width * k, height * k
    scene.render.image_settings.color_mode = 'RGBA'
    path = os.path.join(bpy.app.tempdir, 'picture.png')
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    px = np.array(bpy.data.images.load(path).pixels[:]).reshape(height, k, width, k, 4)
    alpha = px[..., 3:].mean((1, 3))
    gun = (px[..., :3] * px[..., 3:]).mean((1, 3))       # by its own cover, as the edges are averaged
    noise = np.random.RandomState(34)
    paper = np.array((196, 187, 166)) / 255 + noise.normal(0, 0.022, (height, width, 1))
    shadow = np.roll(np.roll(alpha, -2, 0), 2, 1) * 0.35
    save_bmp(paper * (1 - np.maximum(shadow, 0)) * (1 - alpha) + gun, os.path.join(a.out, 'Maps', 'wi_ge-%s.bmp' % MODEL))


def main():
    a = parse_args()
    for d in ('Models', 'Maps'):
        os.makedirs(os.path.join(a.out, d), exist_ok=True)
    if 'fpv' in a.stage:
        build_fpv(a)
    if 'world' in a.stage:
        build_world(a)
    if 'picture' in a.stage:
        build_picture(a)


if __name__ == '__main__':
    main()

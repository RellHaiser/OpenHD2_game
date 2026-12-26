"""bake.py : headless Blender UV-pack, weighted-normal, and Cycles map baker for HD2 weapon scripts.

A weapon script defines `build(level) -> [Part]` and `FRAMES`. This script generates packed UVs,
area-weighted split normals (when `WEIGHTED = True`), Cycles Position/Normal/Part-ID/AO maps
(for `tools/paint.py`), and a frame-grouped `.npz` mesh archive (for `tools/weapon_kit.py`).

Supports 3 or 4 carried world LODs (`WORLD_LODS = 4` packs LOD0 into the top 66% of the atlas).
Game axes: +X right, +Y up, +Z forward (to the muzzle), metres.

Usage:
    blender -b --factory-startup -P tools/bake.py -- <gun.py> <out_mesh.npz> <out_maps.npz> <size> world|fpv
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np

_PDIR = os.path.dirname(os.path.abspath(__file__))
if _PDIR not in sys.path:
    sys.path.insert(0, _PDIR)

a = sys.argv[sys.argv.index("--") + 1 :]
SIZE = int(a[3])
FPV = a[4] == "fpv"


class Part:
    def __init__(s, name, v, f):
        s.name, s.v, s.f = name, np.array(v, float), [list(x) for x in f]


def loft(name, rings, cap=(1, 1)):
    n = len(rings[0])
    v = [p for r in rings for p in r]
    f = [[i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j]
         for i in range(len(rings) - 1) for j in range(n)]
    if cap[0]:
        f.append(list(range(n))[::-1])
    if cap[1]:
        f.append([(len(rings) - 1) * n + j for j in range(n)])
    return Part(name, v, f)


def cyl(name, y, z0, z1, r0, r1=None, n=8, x=0, cap=(1, 1)):
    r1 = r1 or r0
    A = [(j + 0.5) * 2 * math.pi / n for j in range(n)]
    return loft(name, [[(x + r * math.cos(t), y + r * math.sin(t), z) for t in A]
                       for z, r in ((z0, r0), (z1, r1))], cap)


def slab(name, prof, w, x=0, bev=0):
    p = np.array(prof, float)
    c = p.mean(0)

    def ring(X, k):
        q = c + (p - c) * k
        return [(X, yy, zz) for zz, yy in q]

    if bev:
        k = 1 - bev / np.linalg.norm(p - c, axis=1).mean()
        return loft(name, [ring(x - w / 2, k), ring(x - w / 2 + bev, 1), ring(x + w / 2 - bev, 1), ring(x + w / 2, k)])
    return loft(name, [ring(x - w / 2, 1), ring(x + w / 2, 1)])


def box(name, x0, x1, y0, y1, z0, z1):
    return slab(name, [(z0, y0), (z1, y0), (z1, y1), (z0, y1)], x1 - x0, (x0 + x1) / 2)


def tube(name, path, r, n=4, closed=False, rx=None):
    P = np.array(path, float)
    m = len(P)
    R = []
    for i in range(m):
        t = (P[(i + 1) % m] - P[i - 1]) if closed or 0 < i < m - 1 else (P[1] - P[0] if i == 0 else P[-1] - P[-2])
        t /= np.linalg.norm(t)
        u = np.array([1.0, 0, 0])
        u = u - t * (u @ t)
        if np.linalg.norm(u) < 0.2:
            u = np.array([0, 0, 1.0]) - t * t[2]
        u /= np.linalg.norm(u)
        w = np.cross(t, u)
        k = 1
        if closed or 0 < i < m - 1:
            d = P[i] - P[i - 1]
            d /= np.linalg.norm(d)
            k = 1 / max(0.5, abs(d @ t))
        R.append([P[i] + u * (rx or r) * math.cos(q) + w * r * k * math.sin(q)
                  for q in [(j + 0.5) * 2 * math.pi / n for j in range(n)]])
    if closed:
        R.append(R[0])
        return loft(name, R, (0, 0))
    return loft(name, R)


G = {k: v for k, v in globals().items()}
G["__file__"] = os.path.abspath(a[0])
exec(compile(open(a[0], encoding="utf-8").read(), a[0], "exec"), G)

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.device = "CPU"
sc.cycles.samples = 32
sc.view_settings.view_transform = "Raw"

BS = SIZE * 2
names = []
obs = []
mat = bpy.data.materials.new("m")
mat.use_nodes = True
nt = mat.node_tree
nt.nodes.clear()
O = nt.nodes.new("ShaderNodeOutputMaterial")
E = nt.nodes.new("ShaderNodeEmission")
nt.links.new(E.outputs[0], O.inputs[0])
I = nt.nodes.new("ShaderNodeTexImage")
geo = nt.nodes.new("ShaderNodeNewGeometry")
at = nt.nodes.new("ShaderNodeAttribute")
at.attribute_name = "pid"
ao = nt.nodes.new("ShaderNodeAmbientOcclusion")
ao.inputs["Distance"].default_value = 0.03
ao.samples = 8
bv = nt.nodes.new("ShaderNodeBevel")
bv.samples = 6
bv.inputs["Radius"].default_value = 0.0016
dt = nt.nodes.new("ShaderNodeVectorMath")
dt.operation = "DOT_PRODUCT"
nt.links.new(bv.outputs[0], dt.inputs[0])
nt.links.new(geo.outputs["True Normal"], dt.inputs[1])

_WREG4 = [(0, 0.34, 1, 1), (0, 0, 0.48, 0.33), (0.50, 0, 0.78, 0.33), (0.80, 0, 1, 0.33)]
_WREG3 = [(0, 0.30, 1, 1), (0, 0, 0.60, 0.29), (0.62, 0, 1, 0.29)]
REG = [(0, 0, 1, 1)] if FPV else (G.get("WORLD_REG") or (_WREG4 if G.get("WORLD_LODS", 3) == 4 else _WREG3))
WNS = {}

for k in range(len(REG)):
    V, F, pid = [], [], []
    for p in G["build"](-1 if FPV else k):
        if p.name not in names:
            names.append(p.name)
        F += [[i + len(V) for i in f] for f in p.f]
        pid += [names.index(p.name)] * len(p.f)
        V += [(q[0], q[2], q[1]) for q in p.v]
    me = bpy.data.meshes.new("l%d" % k)
    me.from_pydata(V, [], F)
    at_ = me.attributes.new("pid", "FLOAT", "FACE")
    at_.data.foreach_set("value", [float(x) for x in pid])
    me.materials.append(mat)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4 or G.get("WEIGHTED")])
    bm.to_mesh(me)
    bm.free()

    ob = bpy.data.objects.new("l%d" % k, me)
    sc.collection.objects.link(ob)
    me.uv_layers.new(name="UV")
    bpy.context.view_layer.objects.active = ob
    for o in bpy.data.objects:
        o.select_set(o is ob)
    flat = np.isin(
        [int(round(x.value)) for x in me.attributes["pid"].data],
        [i for i, n_ in enumerate(names) if n_ in G.get("FLAT", ())],
    )
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="DESELECT")
    bpy.ops.object.mode_set(mode="OBJECT")
    me.polygons.foreach_set("select", ~flat)
    me.update()
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(G.get("UVANGLE", 50)), island_margin=G.get("UVMARGIN", 0.004))
    if G.get("WEIGHTED"):
        bpy.ops.uv.select_all(action="SELECT")
        bpy.ops.uv.average_islands_scale()
        bpy.ops.uv.pack_islands(
            rotate=True, rotate_method="ANY", shape_method="CONCAVE",
            margin_method="FRACTION", margin=G.get("UVMARGIN", 0.004),
        )
    bpy.ops.object.mode_set(mode="OBJECT")

    g = REG[k]
    U = np.zeros(len(me.loops) * 2, "f4")
    me.uv_layers[0].data.foreach_get("uv", U)
    U = U.reshape(-1, 2) * [g[2] - g[0], g[3] - g[1]] + [g[0], g[1]]
    if flat.any():
        U *= 0.965
        li = np.concatenate([np.arange(p.loop_start, p.loop_start + p.loop_total) for p, q in zip(me.polygons, flat) if q])
        vi = np.zeros(len(me.loops), "i4")
        me.loops.foreach_get("vertex_index", vi)
        U[li] = 0.985 + 0.004 * np.c_[(vi[li] % 3) - 1, (vi[li] // 3 % 3) - 1]
    me.uv_layers[0].data.foreach_set("uv", U.astype("f4").ravel())
    obs.append(ob)

    if G.get("WEIGHTED"):
        import sculta as SC
        WN = SC.normals(
            np.array([q.co[:] for q in me.vertices]),
            np.array([p.vertices[:] for p in me.polygons]),
        ).reshape(-1, 3)
        me.normals_split_custom_set([tuple(q) for q in WN])
        ob["wn"] = 1
        WNS[k] = WN


def bake(sock, kind="EMIT", n=1):
    sc.cycles.samples = n
    im = bpy.data.images.new("b", BS, BS, float_buffer=True, alpha=True, is_data=True)
    im.generated_color = (0, 0, 0, 0)
    I.image = im
    nt.nodes.active = I
    for l in list(E.inputs[0].links):
        nt.links.remove(l)
    nt.links.new(sock, E.inputs[0])
    for k, ob in enumerate(obs):
        for o in obs:
            o.select_set(o is ob)
            o.hide_render = o is not ob
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type=kind, use_clear=k == 0, margin=0)
    x = np.zeros(BS * BS * 4, "f4")
    im.pixels.foreach_get(x)
    return x.reshape(BS, BS, 4)[::-1]


pos = bake(geo.outputs["Position"])[..., [0, 2, 1]]
nrm = bake(geo.outputs["Normal"])[..., [0, 2, 1]]
# Covered is what has a normal: the alpha is 1 everywhere, as Blender (4.1) clears the image to opaque black.
mask = np.linalg.norm(nrm, axis=-1) > 0.5
ids = np.rint(bake(at.outputs["Fac"])[..., 0]).astype(int)
AO = bake(ao.outputs["AO"], n=5)[..., 0]
edge = np.zeros(mask.shape, "f4") if G.get("WEIGHTED") else np.clip((1 - bake(dt.outputs["Value"], n=5)[..., 0]) * 4, 0, 1)
print("BAKED cover %.2f" % mask.mean())
np.savez(
    a[2],
    pos=pos[mask].astype("f4"),
    nrm=nrm[mask].astype("f4"),
    ids=ids[mask].astype("i2"),
    AO=AO[mask].astype("f4"),
    edge=edge[mask].astype("f4"),
    mask=mask,
    names=np.array(names),
)

R = {"names": np.array(names)}
for k, ob in enumerate(obs):
    me = ob.data
    W_ = G.get("WEIGHTED")
    if not W_:
        me.set_sharp_from_angle(angle=math.radians(50))
    me.calc_loop_triangles()
    L = len(me.loops)
    N = WNS[k] if W_ else np.array([c.vector[:] for c in me.corner_normals])
    U = np.zeros(L * 2, "f4")
    me.uv_layers[0].data.foreach_get("uv", U)
    U = U.reshape(-1, 2)
    VI = np.zeros(L, "i4")
    me.loops.foreach_get("vertex_index", VI)
    X = np.array([q.co[:] for q in me.vertices])[VI]
    A = np.c_[X[:, [0, 2, 1]], N[:, [0, 2, 1]], U[:, 0], 1 - U[:, 1]]
    pd = np.zeros(len(me.polygons))
    me.attributes["pid"].data.foreach_get("value", pd)
    T = np.array([list(t.loops)[::-1] for t in me.loop_triangles])
    tp = pd[[t.polygon_index for t in me.loop_triangles]].astype(int)
    T0, FR = G["FRAMES"]["fpv" if FPV else "world"]
    A[:, :3], A[:, 3:6] = T0(A[:, :3], A[:, 3:6])
    used = set(sum([q for q in FR.values() if q], []))
    for fr, q in FR.items():
        sel = np.isin(tp, [names.index(n) for n in names if (n in q if q else n not in used)])
        t = T[sel]
        if not len(t):
            continue
        u, iv = np.unique(t, return_inverse=True)
        B = A[u]
        _, ix, i2 = np.unique(np.round(B, 5), axis=0, return_index=True, return_inverse=True)
        R["v|%s|%d" % (fr, k)] = B[ix]
        R["f|%s|%d" % (fr, k)] = i2.reshape(-1)[iv.reshape(-1)].reshape(-1, 3)
        print("LOD", k, fr, len(ix), "v", len(t), "t")
np.savez(a[1], **R)

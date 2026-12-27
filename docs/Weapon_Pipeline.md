# Making weapons

How to change a weapon of the game, or add one, from a modelling tool (Sculta, Blender or another that writes `.glb`) to the game.
There are four cases, and they differ only in the steps marked for them:

| | Carried by a soldier | On the map or a vehicle |
|---|---|---|
| **Update** | A1: new meshes in the game's `w_x.4ds` and `w_xFPV.4ds` | A2: new meshes in the gun's or the vehicle's model |
| **New** | B1: two models, an item, its ammunition, picture, text, first-person animations | B2: a model with a gunner's rig, and an item for it |

The rule for all of them: **the rig comes from a weapon of the game, only the meshes are new.** Hands, reloads and effects are
animations and frame names made for that weapon, and the donor's rig keeps them working.

Models, textures and tables for the game do not go in this repository, but in the companion mod or a mod of your own. Only a script
that builds them does (`tools/build_*.py`).

`tools/build_mg34.py` is a worked example of A1: the MG 34 with its belt drum, from two textured `.glb` files to both models, the textures and
the inventory's picture, on the Degtyarev's rig. It runs in Blender without the add-on, and paints a source with base colour, ORM and normal maps with
`tools/surf.py` (`painted`). `tools/build_mg34_reload.py` makes its reload.
`tools/build_mg34_lafette.py` is the example of B2.
`tools/build_mg42.py` is one of A2 (the game's stationary MG 42s with new models) and of B1 (a carried MG 42). It uses the MG 34's scripts and only sets
what is different about the gun: a second weapon of a kind needs a page of numbers, not another script.
`tools/build_m1919.py` is the example of A2 with a vehicle: the game's Browning on its tripod, and the one on the SAS Jeep ([A gun on a vehicle](#a-gun-on-a-vehicle)).

Much of the advice on textures, checks and grips comes from Readher's remakes of the Colt M1911A1, the Parabellum P08 and the Tokarev TT-33. The scripts made
for them are in `tools/` too, and take a weapon from a description in Python to finished models: [With the scripts](#with-the-scripts). The steps below also say
what they do, so that it can be done by hand.

- [Limits](#limits)
- [The steps](#the-steps)
- [Hullyeah](#hullyeah): checks, repairs, lower levels
- [With the scripts](#with-the-scripts): Readher's tools from the shape to the model
- [Frame names: carried weapons](#frame-names-carried-weapons), [static and vehicle guns](#frame-names-static-and-vehicle-guns)
- [A gun on a vehicle](#a-gun-on-a-vehicle)
- [Animations](#animations)
- [Textures](#textures)
- [The tables](#the-tables)
- [Testing in the game](#testing-in-the-game)
- [What is not known yet](#what-is-not-known-yet)

## Limits

| | Limit | Where it comes from |
|---|---|---|
| Vertices, nearest level of the whole model | **30,000 at most, 18,000 for a pistol or submachine gun** | Our own rule |
| Vertices in one mesh level | 65,535 | `.4ds`: 16-bit indices |
| Levels of detail | 10 a mesh | The engine |
| Materials in one mesh level | 255 | `.4ds` |
| Model name of a carried item | 19 characters, without `.4ds` | `items.sav` |
| Texture size | 2048×2048 in first person, 1024×1024 carried, 4096×2048 for a large mounted gun | Our own rule: [Textures](#textures) |
| Texture maps | Colour, optional opacity, optional environment. **No normal, roughness or metal maps** | `.4ds` materials |
| Animation | 25 frames a second; rotation, position and scale of whole frames | `.5ds` |
| Seats of a vehicle | 6 | The game's menu for getting in |

Vertices are counted as the file holds them: a corner with two normals or two texture coordinates is two vertices. A modelling tool's own
count is lower, often half of it, so take the number `tools/weapon_check.py` prints.

**The limit is a ceiling and not something to fill.** Spend vertices on what the player sees in first person: sights, the curves of receiver and slide,
serrations, hammer or bolt, trigger guard, muzzle, the edges of the grips. Keep what is hidden inside simple.

| Model | The game's own | Suggested | Ours |
|---|---|---|---|
| First person (`w_xFPV`), one level | 820 to 2,750 vertices | 10,000 to 18,000 for pistols and submachine guns, 18,000 to 30,000 for rifles and machine guns | M1911A1 11,521, P08 10,987, TT-33 10,662, MG 34 17,875 |
| Carried (`w_x`), up to 5 m and in the equipment screen | 290 to 640 | up to 3,000 vertices | pistols 2,000 to 2,800, MG 34 2,863 |
| … 5 to 12 m | 80 to 180 | 800 triangles | pistols 720 to 786 |
| … 12 to 25 m | 40 to 115 | 250 to 300 triangles | pistols 312 to 336 |
| … beyond 25 m | | 100 to 130 triangles | pistols 104 to 132 |
| Static or vehicle gun, nearest level | 1,070 to 2,880 vertices | up to 25,000, 30,000 at most | MG 34 on its Lafette 17,942, up to 6 m; M1919A4 on its tripod 24,491, on the Jeep 27,098 |
| … next levels | | about a half, an eighth and a twentieth of it | 8,546 up to 15 m, 2,209 up to 32 m, 774 beyond |

Every soldier in view draws a carried model, while only one first-person model is ever drawn: spend the vertices and the texture there. A static gun is
its own first-person model, so its nearest level may be fine and the next must be coarser.

The file holds a level's distance **squared** (25 for 5 m), and 0 for the last level, which is then always drawn; with
another number there the part is not drawn beyond it. The add-on takes metres.

## The steps

### 1. Choose the donor

Take the game's weapon that is held, loaded and fired most like the new one: bolt action, box magazine from below, drum from above, belt.
It gives the rig, the animations and the first numbers of the item.

```
python tools/dump4ds.py w_98KFPV.4ds --mtl
python tools/render4ds.py w_98KFPV.4ds out.png --views side,top --mark blsdum,shdum
python tools/hd2_5ds.py "#FPVK98OReload.5DS"
```

`dump4ds.py` prints the parts and dummies to match, `hd2_5ds.py` the parts an animation moves. **List the moving parts before you model:**
each has to be an object of its own. Then:

- See which of them are visuals and which only dummies: `pojistka` is the slide stop on the Colt, but an empty dummy on the Tokarev.
- **Measure the room in the hand** before you decide how thick the grip is: `FPV_hands.4ds` in the first frame of the donor's idle animation
  (`#FPV…Idle1`). The hands close around the narrow grips of 2003, and a true grip of 30 mm lets fingers and thumb come through it
  ([Animations](#animations)).
- Lay the donor's outline and the moving parts' places in that frame over a photograph from the side, so that trigger, sights, barrel and magazine line up.

### 2. Model it

- True scale in metres. In the game +X is right, +Y up and +Z forward, to the muzzle. Sculta works in millimetres.
- One object for each part the donor animates, **named exactly as the donor's**, capitals too. Everything that does not move is joined into one
  object, `fpv_weapon` in first person. An object that is a part of its own only in the real weapon costs a draw call and gives nothing.
- Each moving part's origin where the donor's is (the bolt's axis, the magazine's catch): the animation's keys are for that point.
- **In the pose of the shot's first frame.** The Colt's and the Tokarev's hammers are cocked there and swing forward on frame 1; the P08's toggle lies flat.
- Real holes and thin edges where the player's eye is: the notch of the rear sight, the bore with its crown, serrations, the ejection port with the chamber
  behind it, the magazine well that a reload shows. In the carried model a cooling jacket's holes belong in the texture's opacity map or painted dark.
- Look at it from six sides without a texture, and let [Hullyeah](#hullyeah) inspect it, before any time goes into the texture.
- Keep the high-detail model: the levels and the texture are made from it.

### 3. Prepare it in Blender

1. Import the `.glb`. Turn it so that the **muzzle points to Blender's +Y** and the top to +Z, and apply rotation and scale. Blender's +Y is
   the game's +Z (forward).
2. Reduce to the budget; join, name and set the origins as in step 2.
3. Bake the texture ([Textures](#textures)), or let `tools/bake.py` and `tools/paint.py` do it ([With the scripts](#with-the-scripts)).
4. Make the lower levels, closed simple shapes without holes. Which way depends on the model:
   - **Made in Sculta:** best written in the model's own script, as solid shapes with fewer details for each level. Decimating the detailed mesh as it is
     does not work: its edges are split and its walls thin, and it falls into shards.
   - **Quickest, for any model:** Hullyeah's `weld`, `voxel_remesh` and `decimate` in one command ([Hullyeah](#hullyeah)).
   - **In Blender, a long gun or one of many separate pieces:** Decimate alone stops early (the MG 34 at 867 triangles, for a target of 190). Join the pieces into one
     closed shape first (Blender's Remesh, voxels of 5 mm) and decimate that. Thin sheet, such as a drum's shell, is torn by it: take its convex
     hull. A round barrel jacket is best made anew, as a turned shape of 12 sides.

   In the `ls3d_tools` add-on a level is a child object marked *LOD*. The *draw distance* is the one up to which **that** level is drawn; the last
   level has 0.
5. Mark sharp edges (from about 48°) and **split them (Edge Split), and shade everything smooth**, with normals weighted by face area: see the note on
   normals below.
6. Give each material a texture in the add-on's panel.
7. Export with `ls3d_tools` to `.4ds`.

What the add-on (0.0.2) does to a file:

- **Normals.** It works them out again from the mesh, one per vertex; it does not read those of a `.4ds` it imports. A `.glb`'s hard edges are
  split already and come out well (22,347 vertices in and out, half of the normals within 0.01°, nine tenths within 9°). A `.4ds` that is
  imported and exported again is shaded wrongly at every hard edge: a third of the K98's normals are more than 15° off. So do not take
  the game's models through Blender to change something small; change them with a script and `tools/hd2_4ds.py`.
- **Flags.** New objects get the visual flags 0x2A00, right for first person. The game's carried models have 0x1800 on the weapon. It drops
  material flag 0x8000, which the flash materials have.
- **Order.** It sorts the frames by name. The game does not mind, but a comparison with the original does.

### 4. Put the meshes on the donor's rig

A script that takes the frames from the donor and the meshes from the export. The rig stays as it is to the last bit, flash and flags included:

```python
import copy, sys
sys.path.insert(0, 'tools')
import hd2_4ds as h

def graft(stock, new, out):
    """The stock file's frames (grips, muzzle, magazine ...) with the new file's meshes."""
    rig, art = h.load(stock), h.load(new)
    meshes = {f['name'].lower(): f for f in art['frames'] if f.get('lods')}
    first = len(rig['materials'])
    rig['materials'] += art['materials']
    for f in rig['frames']:
        source = meshes.pop(f['name'].lower(), None)
        if source and f['type'] == h.FRAME_VISUAL and f['name'].lower() != 'flash':
            f['instance'], f['lods'] = 0, copy.deepcopy(source['lods'])
            for lod in f['lods']:
                for g in lod['groups']:
                    g['material'] += first if g['material'] else 0
    h.save(rig, out)
    return sorted(meshes)      # meshes that no stock frame took
```

Then:

- **Put the moving parts where the animation has them.** The game sets back only `fpv_weapon` and `magazine`; every other moving part goes where the
  animation puts it, whatever the model's own rest pose is, and in some of the game's models the two differ. So take each part's place relative to
  `fpv_weapon` in the first frame of the shot, and move the mesh, made in the gun's own space, by the inverse of it. Then all parts meet as modelled.
  (`tools/weapon_kit.py`'s `graft_fpv` and `graft_world` do this directly from `bake.py`'s `.npz` output.)
- Move the dummies that no longer fit the new shape: `blsdum` and `flash` to the muzzle, `cardum` to the ejection port, `RW`, `LW` and
  `BUTT` to the grips and the stock, `backlink`.
- Empty the donor's visuals that have no new mesh (`f['instance'], f['lods'] = 0, []`), or its old parts stay in the gun.
- Leave the environment map (`MTL_ENVMAP`) off materials whose light is painted in, unless you want the chrome look: it washes out dark steel.
- For a new carried weapon, name the file and rename the root frame of the carried model to the same name.
- Do it in a script with the numbers in it, as `tools/build_mg34_lafette.py`, `tools/build_m1919_sight.py` and
  `tools/build_halftrack_mg42.py` do, so that the next version of the mesh needs no work by hand.

### 5. Check it

```
python tools/weapon_check.py w_x.4ds w_xFPV.4ds --maps MyMod/Maps
python tools/weapon_check.py w_xFPV.4ds --anim "#FPVK98AimShot.5DS" "#FPVK98OReload.5DS"
```

It reports the vertices, missing or misnamed frames, faces and materials that point nowhere, textures that are not there, and the
animation tracks that find no part. An `ERROR` is something the game cannot use. A `WARN` is an effect that will be missing: some of the
game's weapons have a few (the K98 ejects no cases in first person), so compare with the donor's. A model must also come through `hd2_4ds.py` unchanged:
`h.dumps(h.loads(data)) == data`.

Then look at it. Five pictures find most mistakes before the game does, and a build script should make them each time. `render_view` and `save_sheet` in
`tools/weapon_kit.py` render them without the game, with the hands too ([With the scripts](#with-the-scripts)):

| Picture | What to look for |
|---|---|
| Close-ups from left, right, behind and in front | Seams, serrations, markings, sights, muzzle, texture |
| In the hands: idle, the last round's shot (slide or bolt back), the middle of the reload | Place of the parts, magazine in the hand, dark insides |
| The grip close up, from left, right and behind | **No finger or thumb through the grip** |
| The shot, frames 0, 1, 2 and 3 | The hammer falls forwards, the way of slide, bolt and trigger |
| All levels of the carried model from the side | The same outline, no holes or shards, a readable texture |

### 6. Tables, texts, pack, test

A1 needs no table. The others: [The tables](#the-tables). Lay the files out as the game's folder has them and pack them:

```
MyMod\Models\w_x.4ds, w_xFPV.4ds
MyMod\Maps\w_xFPV.bmp, wi_x.bmp, ii_x.bmp
MyMod\Tables\items.sav, FpvAnims.sav
MyMod\Text\<language>\...

python rw_data/tools/dta_pack.py MyMod Mods/MyMod.dta --key blank
```

A loose file in the game's folders is taken before one in an archive: try it loose, pack it later, and then remove the loose files.

**Delete the texture's cache after every change.** Beside each loose texture the game writes a cache file (`wi_x_1.565`, `w_x_5.DX1` ...), and it
uses that one as long as its size fits, without looking at the dates. A changed picture of the same size does not show until
`<name>_*.565` and `<name>_*.DX*` are gone.

## Hullyeah

[Hullyeah](https://github.com/wrong-nebula/hullyeah) is a command-line tool that inspects, repairs and reduces meshes (`.glb`, `.obj`, `.stl`). It is not needed,
but quick. What follows was run with 0.4.0 on the MG 34 (1.2 m), its drum and the original game's Colt. Get the Windows archive from its releases and check it
against `SHA256SUMS-native.txt`, or build it (`cargo build --release`, into `target/release`), and keep the program out of this repository. Run the
commands in Git Bash. The single ones work in PowerShell too, but 5.1 takes the inner quotation marks away, so there a file name must have no spaces.

**Inspect** a model before anything else is done with it:

```bash
hullyeah inspect --unit m gun.glb
hullyeah eval -e 'm = load("gun.glb") | weld(eps=1e-5, preserve_parts=true) | audit(gap_tol=0.004, crease=45) | assert(watertight) | assert(floating_parts == 0)'
```

**`weld` comes first:** a `.glb` holds every hard edge split, so without it even a sound model has thousands of open edges, and `inspect`, which does not
weld, always shows `WT=open`. Take only its size and list of parts.

In what `eval` prints, `WT=ok`, `NM=0` and `B=0` are a closed mesh without fins and open edges, `floating_parts` finds a pin or sight that
touches nothing, and the size in metres shows a wrong scale. A failed `assert` ends with exit code 3. `assert(within_intersections == 0)` is only for a part that should be one solid: a gun joined from
overlapping pieces fails it, which does no harm in the game.

**Pictures** without Blender, from `eval`: `--render clay.png` (three views and the texture layout), `--zebra zebra.png` (curvature and contact shadows).

**Lower levels**, each straight from the detailed model:

```bash
for level in 0:2000 1:800 2:280 3:120; do
  hullyeah eval -e "
    m = load(\"gun.glb\")
      | weld(eps=1e-4)
      | repair_non_manifold()
      | fix_normals()
      | voxel_remesh(res=160, smooth=1, project=true)
      | decimate(tris=${level#*:})
      | uv_pack(angle=45, margin=0.01)
  " --glb lod${level%:*}.glb --render lod${level%:*}.png
done
```

All three models came out closed, in one piece and with the triangles asked for, or near it (the drum stopped at 280). They were judged from
pictures: none has been in the game yet.

- **Do not make a level from the file of another.** The `.glb` is written in the model's original parts and with split texture seams, so `decimate` finds open
  edges everywhere: the MG 34 fell into 606 pieces at 800 triangles. A `weld` in between does not mend it, and `lod()` has the same fault (a stock of 3 triangles).
- **A level comes out as several objects**, one for each original part. Join them in Blender.
- **There are more vertices than the triangles suggest,** because of the seams: 2,000 triangles have 2,300 to 3,400 vertices, 800 have 1,000 to 1,600.
- **`voxel_remesh` and `decimate` drop the texture coordinates.** Without `uv_pack` after them a level has none. Every level then has a layout of its own, so
  arrange all of them in the carried model's one texture and bake it anew.
- **`res` is the number of voxels along the longest side**, 160 at most. A pistol of 22 cm gets voxels of 2.3 mm from 96; the MG 34 of 1.2 m gets 7.6 mm from 160,
  and still has its sights and trigger guard at 800 triangles. They are gone at 120.
- **For the nearest level of a detailed gun, leave `voxel_remesh` out.** Welded and decimated to 2,000 triangles, the MG 34 is crisper and keeps the jacket's
  holes. Below about 1,500 this breaks: the pieces stay separate, and at 800 the receiver was gone.
- `simplify_planar(angle=2.0, tol=1e-4)` takes needless triangles out of flat faces first.

## With the scripts

Readher's scripts need numpy and Pillow (`python -m pip install numpy pillow`; `bake.py` uses Blender's own numpy) and the unpacked game.

| Script | What it does |
|---|---|
| `sculta.py`, `shapes.py` | Run [Sculta](https://github.com/wrong-nebula/sculta) (`SCULTA_EXE`) and load its `.glb` in the game's axes; outlines in 2D |
| `bake.py` | In Blender: lays out the texture, bakes position, normals, parts and occlusion, and writes the meshes, first person (one level) or carried (3 or 4) |
| `paint.py`, `surf.py` | Paint the texture from what was baked: blued and bare steel, walnut, wear, scratches, stamps |
| `weapon_kit.py` | Puts the meshes on the donor's rig (`graft_fpv`, `graft_world`), renders the check pictures (`render_view`, `save_sheet`), runs Hullyeah (`HULLYEAH_EXE`) |
| `hands.py` | The first-person hands for those pictures |

A weapon is a Python file, which `bake.py` and `paint.py` both read. It works in metres and in the game's axes (+X right, +Y up, +Z to the muzzle):

```python
WORLD_LODS = 4                                  # carried levels, 3 without it

def build(level):                               # -1 is first person, 0 to 3 the carried levels
    n = {-1: 24, 0: 12, 1: 8, 2: 6, 3: 4}[level]
    parts = [cyl('barrel', .0555, -.02, .10, .0065, n=n),
             slab('grip', [(-.075, -.065), (-.035, -.065), (-.015, .045), (-.062, .045)], .024),
             slab('slide', [(-.075, .045), (.092, .045), (.092, .066), (-.075, .066)], .023)]
    if level < 2:
        parts.append(slab('mag', [(-.072, -.072), (-.036, -.072), (-.022, .02), (-.058, .02)], .016))
    return parts

def as_built(points, normals):                  # moves the meshes, if they are not built where the donor's are
    return points, normals

FRAMES = {'fpv': (as_built, {'fpv_weapon': None, 'gunlock': ['slide'], 'magazine': ['mag']}),
          'world': (as_built, {'gun': None})}   # the frame and its parts; None: all others

def paint(pos, nrm, ids, names, AO, edge, noise):
    import surf
    wood = ids == names.index('grip')
    edge_distance = .0014 * (1 - edge)          # metres
    colour = surf.metal(np.full((len(pos), 3), 52.0), pos, nrm, AO, edge_distance, noise, ~wood)
    colour[wood] = surf.walnut(pos, nrm, AO, edge_distance, noise, (0, 1, .2), (0, .05), 5)[wood]
    return colour
```

`cyl`, `slab`, `box`, `tube`, `loft`, `Part` and `np` are there without an import. The frames' names are the donor's **in lower case**. Then:

```bash
blender -b --factory-startup -P tools/bake.py -- gun.py f_mesh.npz f_maps.npz 2048 fpv
blender -b --factory-startup -P tools/bake.py -- gun.py w_mesh.npz w_maps.npz 1024 world
python tools/paint.py gun.py f_maps.npz W_XFPV.BMP
python tools/paint.py gun.py w_maps.npz W_X.BMP
```

And in a build script, here on the Colt's rig:

```python
import sys
sys.path.insert(0, 'tools')
import numpy as np
import weapon_kit as kit

models = 'C:/HD2_Unpacked/MODELS'               # or the variable HD2_MODELS_DIR; HD2_MAPS_DIR for the hands' textures
kit.graft_fpv(models + '/w_coltfpv.4ds', 'f_mesh.npz', 'W_XFPV.BMP', 'w_xFPV.4ds', '#FPVColtShot')
mesh = np.load('w_mesh.npz')
levels = [(mesh['v|gun|%d' % k], mesh['f|gun|%d' % k]) for k in range(4)]
kit.graft_world(models + '/w_colt.4ds', levels, 'W_X.BMP', 'w_x.4ds', np.eye(4), root_name='w_x')
kit.save_sheet([kit.render_view('w_xFPV.4ds', 'W_XFPV.BMP'),
                kit.render_view('w_xFPV.4ds', 'W_XFPV.BMP', yaw=0, clip_base='#FPVColtShot', with_hands=True, models_dir=models)], 'check.png')
```

- **`graft_fpv` names the donor's meshes that stay in the gun**, such as the Colt's `pojistka`. Give them a part of the new gun or empty them.
- `graft_world` takes the levels' distances squared, as the file holds them: 25, 144, 625 and 0 for 5, 12 and 25 m.
- `dummies` moves `blsdum`, `cardum`, `RW` and the others; what is not given stays where the donor has it.
- With `WEIGHTED = True` the normals are weighted by face area, as [Sculta's models](#3-prepare-it-in-blender) need them, and `edge` is empty: take the distances from `surf.edges`.
- The result still goes through `weapon_check.py`.

## Frame names: carried weapons

Upper and lower case do not matter for the names the game looks for, but they **do for the names an animation moves**. Use the donor's spelling.

This has a use: the donor's animations often hold tracks for `flash`, `shdum`, `blsdum` and `cardum`, which put them back at the donor's muzzle and
port. Written `Flash`, `Shdum`, `Blsdum` and `Cardum`, the game still finds them and the animation leaves them where the new weapon has them.

### The model in the soldier's hands, `w_x.4ds`

| Frame | Type | What it is |
|---|---|---|
| the file's own name (`w_x`) | visual | The weapon. Without it the item has no model. All others are below it |
| `RW`, `LW` | dummy | Where the right and left hand hold it; their rotation turns the hand |
| `BUTT` | dummy | The stock at the shoulder. Pistols and some machine guns have none |
| `shdum` | dummy | Where shots start |
| `blsdum` | dummy | The muzzle blast |
| `flash` | visual | The muzzle flash, hidden but for a shot |
| `cardum` | dummy | Where cartridge cases leave. They fly along its **y** axis at 1.5 m/s or more and lie along its z axis. Only the player's own are shown. Thrown down, as from the Bren, they are never seen: point it right and up, and forward if it is close to the eye |
| `backlink` | dummy | Where it hangs on the back. Without it, it is not shown there |
| `projectile`, `mag1`, `mag2` or `mag3` | visual or dummy | The round or magazine a reload moves. The first of them that is there, in this order, decides: `projectile` and `mag1` use one reload animation of the body, `mag2` and `mag3` another. With none, the first is used |

### The first-person model, `w_xFPV.4ds`

| Frame | Type | What it is |
|---|---|---|
| `fpv_weapon` | visual | The weapon. Without it nothing is drawn |
| `magazine` | visual or dummy | **Beside** `fpv_weapon`, not below it |
| `flash`, `blsdum`, `shdum`, `cardum` | as above | Below `fpv_weapon` |
| the moving parts (`cock`, `gunlock`, `ammo`, …) | visual | As the donor's animations name them |

Only `fpv_weapon`, its **direct** children and `magazine` are animated: a part below another part moves with it, but never by itself.

## Frame names: static and vehicle guns

`NN` is the seat's number: always `00` on a static gun, `00` to `05` in a vehicle.

| Frame | Type | What it is |
|---|---|---|
| `SEATNN` | dummy | Where the gunner stands or sits. Its properties say how: `SEAT28,name7101` |
| `HORTNN` | dummy | Turns with the gun to the sides. Needed |
| `VERTNN` | dummy | Below it: turns up and down. Needed |
| `BARRELNN_00`, `BARRELNN_01` … | visual | The gun. The first one's properties are the gun's: `itemid33,up15,down5,left30,right30,matid12,hs180,vs180` |
| `SHDUM` | dummy | Below each barrel: where its shots start. **A barrel without one is left out** |
| `CARDUM`, `BLSDUM` | dummy | Below the barrel |
| `VIEWNN` | visual | The gunsight, shown when aiming |
| `AIMNN` | dummy | The aiming point |
| `cameraFPV`, `camera3RD` | dummy | The gunner's cameras |
| `LWS`, `RWS` | dummy | The hands on the gun |

- **Properties of the seat:** each digit after `SEAT` sets one thing: 0 at the controls, 1 sits, 2 stands, 3 crouches, 4 not drawn, 5 keeps
  the weapon in the hands, 6 lies, 7 astride, 8 has the gun. On a static gun `SEAT28` is the standing machine gunner. In a vehicle a standing gunner who holds the grips is `SEAT128`; the
  header of `tools/build_halftrack_mg42.py` says why. `name7101` is the number of the seat's text, `NO3RD` keeps it in first person.
- **Properties of the barrel:** the item, the limits in degrees, and the turning speed in degrees a second (`hs` to the sides, `vs` up and
  down). A limit that is left out is no limit.
- **The item decides the gunner's pose:** the game takes it from the weapon component's projectile type, 0 for the MG 42's gunner, 1 for the
  Browning's and the Type 97's. With 2, as the tank's MG 34 and all carried weapons have, there is none. So a new gun's item is a copy of the
  mounted MG 42 (33) or Browning (34) with its own name, picture, sounds and ammunition: `tools/add_mounted_mg34.py`.
- **First person shows this same model** from `cameraFPV`, so its nearest level is seen as close as a carried weapon's. With the camera on the
  line of the gun's own sights it needs no `VIEWNN`. In first person a shot goes along the `SHDUM`, so the line of the sights must be parallel to
  its z axis. The donors' shot animations tip `cameraFPV` up by 2 degrees: with real sights leave that out, or the sights are off the middle of
  the picture for as long as the gun fires. A shake of half a degree that swings to both sides of the line of the sights is fine (`SHAKE` in
  `tools/build_mg34_lafette.py`); a burst starts the animation anew every 2.5 frames, so it has to swing back by then. Roll does nothing: the
  game takes only the direction from that frame.
- **Nothing nearer than 0.1 m to that camera is drawn**, on a static gun (a carried weapon has its own range, from 0.01 m). A receiver that runs
  under the eye is cut open there, and with less than about 7 cm between it and the line of the sights the hole is in the picture. The stock MG 42
  has 9 cm. Where the real sights are lower, put walls inside the receiver at that distance: `closed_inside` in
  `tools/build_mg34_lafette.py`. `weapon_check.py` looks for such holes.
- **The gunner's body does not follow the gun.** The game puts it at the seat in the pose of its stance and only pulls the hands to `LWS` and `RWS`.
  So keep the donor's bore, grip and butt where they are, to the centimetre, and fit bipod or mount to that. The wrist comes to 8 cm from these
  dummies: look at the hands with the gunner's animation (`(mg42_stand.5DS`, `(mg42lie.5DS`, `(mg42crouch.5DS`; frames 2 and 3 are aimed ahead,
  down and up). The stock MG 42's left hand is beside the feed, in the way of a belt that hangs there.
- **To replace a stock gun (A2),** keep its model's name, its `itemid` and its limits: every mission that places it then has the new one, and no table
  changes. The limits can be wider than the real mount's. The MG 42's 30 degrees up and 35 down push a Lafette's gear into the cradle at the ends, which
  the gunner does not see. Narrower ones would change how the missions play. Look at the first-person view at both ends.
- **Cartridge cases at a static gun** are drawn as those of a weapon in the hands: with a field of view of 65 degrees, over everything, while the gun itself is
  seen with the mission's (80). A case is then seen a third farther out from the middle of the picture than its place on the gun. With `CARDUM` at the port the
  MG 42's cases came out of the receiver's top, too near to the eye. Choose the point where they are to be seen leaving, beside the gun's outline, and bring
  `CARDUM` nearer to the line of sight by 0.76, at the same distance ahead (`case_place` in `tools/build_mg34_lafette.py`).
- **A gun on its bipod** pivots at the legs' hinge: `HORT00` and `VERT00` are there, the legs a visual under the root that stands still. The ground is not
  where the stock feet are: in the trenches of Africa 1 it is from 10 cm below to 4 cm above them, on Africa 3's wall 10 cm above. Legs that dig in by a few
  centimetres look right on all of them. `tools/build_mg34_ground.py` makes a gun on its bipod, standing and prone, and one on a tripod.
- **Look at the farthest level of a mount.** Simplifying tears thin parts (a fork, a bipod's legs) to pieces, and the gun floats above its mount: take boxes
  or hulls about them there, as `far_shape` in that script, or plain rods for a tripod's legs (`far_tripod` in `tools/build_m1919.py`).
- **What does not turn with the gun** goes under other frames: a visual below `HORTNN` only turns to the sides, one below `VERTNN` turns and
  elevates but stays behind when the barrel recoils. The hands' `LWS` and `RWS` may be there too.
- **Files that go with it:** `<model>_fNN_MM.5DS` (a shot: the game plays it on the whole model, so it also moves the belt and the camera; the
  stock `.4ds` of the same name is only what it was made with), `C<model>` (destroyed; the MG 42 has none), `s<model>` (shadow; none either), and
  for a vehicle `DM<model>` (damage zones). A model with a new name needs its own. `tools/build_shadows.py` makes shadows.
- **Clearance:** `tools/gun_clearance.py` finds the angles at which gun, mount and vehicle touch. It is slow with more than a few thousand triangles;
  `BVHTree.overlap` in Blender does the same for a detailed gun in seconds.
- **The model must reach the ground.** The game keeps soldiers out of one box about all meshes of a static gun (`GetWeaponBox` in `src/game/static_weapon.cpp`). A gunner
  who leaves stands at the mission's checkpoint for the gun, which is often right at the model's origin, so inside the box, or half a metre behind the origin if there is
  none. Out of a box that goes down to the ground they walk freely. One that ends above it presses a lying soldier into the ground, and they are stuck. The stock Browning's
  feet stand on a wall 40 cm up, and only its `stupacka01`, a triangle of a few centimetres on the ground, brings the box down: keep it. `weapon_check.py` warns. The same
  happens to a sound model that a mission puts on something with the soldier on the floor below: try a lying gun on the ground, not on a counter.
- **A lying gun's box must be low**, at most 31 cm. The game sweeps the head and feet of a soldier who lies and turns (`C_HumanSpecialMoves::CanTurn`), and beside a higher box
  they cannot turn until they crouch. The MG 34 and MG 42 are 27 cm high, the M1919A4 with its sight up 37. A visual with the flag 0x1000 is left out of the box
  (`VISUAL_NOT_IN_BOX`), so the lying M1919A4's `BARREL00_00` has it. `weapon_check.py` warns.
- **A belt that hangs free** must end above the legs. It turns and tilts with the gun and they do not: the M1919A4's could hang down 6 to 10 cm below the pivot
  before a rear leg of its tripod came through it. Measure that over the limits before choosing the number of rounds.
- **Look through the sights once with a narrow picture** (a field of view of 14 degrees, from `cameraFPV`): the front blade's tip belongs in the middle of the
  notch or peep. In the wide picture a blade that is an inch too high goes unnoticed. The Browning's was, because its script had taken over the MG 34's
  correction of the front post: when a script builds on another gun's, go through every value that it does not set.
- **A new gun on a map** needs a mission that places it: an actor in the mission's `actors.bin`. The halftrack script replaces the model name
  of actors that are there with one of the same length, the easiest way to try a gun. The gun's ammunition is in the mission's `items.dat`,
  by the actor's name. `tools/add_mounted_mg34.py place` changes both. (Rotations in the mission files have w first, those in a `.4ds` last.)

## A gun on a vehicle

The gun is a part of the vehicle's model, a rig as above on a seat of its own: in the SAS Jeep `SEAT01` > `HORT01` > `VERT01` > `BARREL01_00`. To give
a vehicle a new gun, change those frames and leave the rest of the file alone (`build_jeep` in `tools/build_m1919.py`):

1. **Take the file that the game loads.** A vehicle can be in more than one archive, and the last one wins: `la_Jeepsas.4ds` is in `models.dta` and,
   with other values, in `Patch.dta`. An unpacked copy of `models.dta` alone gives the old one.
2. **List what belongs to the gun:** the seat's frames, the mount (here `Box04`, which hangs under the root and has no telling name), and the materials that only these
   use. Put the new textures into those materials: the numbers of all others stay right, and no old texture is loaded for nothing.
3. **Do not remove or reorder frames.** Parents are numbers, and the vehicle's animations find frames by name. Give the gun's frames new meshes and places, and
   **append** new ones (fork, ammunition box, rounds) at the end. Give no name twice, and look up what a name already is: `Object01` in the Jeep is the old gun's
   round, but `Object03` its bonnet, which the new gun's third round replaced at first. Afterwards compare the file with the original frame by
   frame: only the gun's own frames and its mount may differ.
4. **Fit the mount to the vehicle, and the gun to the gunner.** The grip and the bore stay where the old gun has them, because the gunner's pose does not follow. From there the
   mount goes down to the sheet it stands on. Measure that sheet in the vehicle's nearest level: the Jeep's cowl is at y 0.913 and ends at z 0.33.
5. **Three kinds of parts:** the bracket is fixed to the vehicle; the fork is under `HORTNN` and turns; an ammunition box beside the gun is under `VERTNN`. There it tilts with the gun, so
   the belt between the two keeps its shape, and it does not jump at the shot as it would under the barrel.
6. **The shot is the vehicle's animation**, `<vehicle>_fSS_BB.5DS`: seat, then barrel. It is played on the whole model, so it must only have tracks for the gun's
   frames. The names must be the vehicle's, which can differ from a static gun's: the Jeep's eye is `CAMERAFPVStatic`, and its `CAMERAFPV` the driver's.
7. **Turn the gun through its limits against the whole vehicle,** not only its mount: bonnet, windscreen, steering wheel, spare cans and the seats beside it.
   Compare with the old gun: what touched before may touch now. The Jeep's ammunition box went through the cowl from 17 degrees up and through the bracket's
   clamp to the left, until it was raised by 16 mm and the clamp moved to the front.
8. **The companions:** the wreck (`c<vehicle>`) has a gun of its own, which needs the new shape from a coarser level and a burnt texture, or the old gun appears when the vehicle
   blows up. Look into `DM<vehicle>` and `s<vehicle>` too. The Jeep's have no gun, so they stay.

A new gun on a vehicle that has none needs the frames too: `tools/build_halftrack_mg42.py` makes them.

## Animations

Use the donor's. An entry in `FpvAnims.sav` names a file, so several weapons can share one set. It works when:

- the parts have the donor's names, origins and place below `fpv_weapon`;
- the grip and the fore-end are where the donor's are, since the animation also moves the hands (`Bip01 …`). More than a centimetre or two
  is visible;
- **the grip is thin enough for the hand.** Compare it with `FPV_hands.4ds` in the idle pose. Pistol grips that fit are 22.3 mm (P08), 22.6 mm (TT-33) and
  25.0 mm (M1911A1) wide over the panels, with a slim web for the thumb;
- **the sights are where the aimed pose looks.** The eye is at the model's origin. Read `fpv_weapon`'s position from the donor's aimed shot
  (the Degtyarev's is 0.056 below the eye) and place the mesh so that the line over the rear notch is that far above its origin, with the front
  post's tip on the same line.

If only the names differ, `hd2_5ds.py` has `rename`; for a part that sits elsewhere `shift_positions`, and `scale_motion` for a shorter or
longer stroke.

**Look at the magazine's joint in the reload,** where the gun turns to show it: a round drum that only touches the feed leaves a gap one can see through.

**A magazine in another place needs a new reload.** The donor's hand goes where the donor's magazine was: the MG 34's drum hangs 18 cm behind the
Degtyarev's pan, and the hand carried nothing. `hd2_5ds.py` writes a new animation (`build`), and `tools/build_mg34_reload.py` shows how to make
one without an animator:

- take the hand's grip, one frame, from the donor, and fix the hand to the magazine at that grip. The arm moves as a whole from
  `Bip01 L Clavicle`, which is never in the picture;
- write down the ways of the gun, the magazine and the free hand as a few positions each, with a smooth curve between them;
- raise and roll the gun so that the magazine is in the picture;
- read the hits off the reload's sound (its loudest frames, 25 a second) and put the movements there;
- start and end in the idle pose, and keep the length of the reload it replaces.

## Textures

The game's 45 first-person weapon textures in `Maps.dta` and Sabre Squadron, measured (0 black, 1 white):

| | The game's | Two modern base colours, for comparison |
|---|---|---|
| Size | mostly 256×128, at most 512×512 | 2048 or 4096 square |
| Mean brightness | 0.19 (most 0.12 to 0.28) | 0.25 to 0.31 |
| Darkest twentieth | 0.00 (half of them) | 0.18 to 0.19 |
| Brightest twentieth | from 0.42 | 0.38 to 0.53 |
| Colourfulness (largest minus smallest channel) | 0.04 | |

So the game's are **dark, nearly grey, and have their light painted in**: black in the gaps, bright worn edges. The game has one colour texture and light at
the vertices, nothing for roughness, metal or relief. A base colour looks flat and pale here, because a modern renderer adds all that. So it has to be
in the picture.

### Size and tone

| | First person | Carried |
|---|---|---|
| Size | 2048×2048, up to 4096×2048 for a large mounted gun | 1024×1024, 512×512 at least: a texture of its own for all four levels, the nearest in the upper two thirds |
| Mean brightness | 0.12 to 0.20 | 0.17 to 0.22, so that it can be read at a distance |
| Darkest and brightest | gaps about 0.02, worn steel about 0.75 | the same |

A static gun is one model for both, and its far levels can share a small texture. At 2048 serrations, checkering, stamps and scratches stay sharp close to the eye;
the MG 34s had 512×512 at first, which was usable but blurred. Give less of the texture to what is far from the eye or behind it, such as the stock and
the bipod's legs. The engine takes any size up to the graphics card's limit, and scales a larger one down.

**Paint a carried gun's texture at twice its size and average it down.** One of its texels is about 1.5 mm wide, more than the wear on an edge, which otherwise comes
out as a row of dots.

A coarse level lies deep inside the detailed model. Start the bake's rays for it 2 to 3.5 cm out, or they find the inside: the MG 34's drum turned red from its
primer at 25 m. Fill the texels whose rays find nothing from around them, or they are black (`painted` in `tools/build_mg34.py`).

Save as BMP, 24-bit or 8-bit with a palette, sides powers of two. An opacity map is a second BMP. Leave a gap between the pieces of the layout (0.0025 of its width
at 2048).

### What to paint in

Bake ambient occlusion, position, normals and the parts' numbers from the detailed model, and build the colour from them. `tools/bake.py`, `tools/paint.py`
and `tools/surf.py` do it by script. In Substance Painter or Blender make the usual material and bake its light into the colour (a soft light from above, one from the side, strong
occlusion, a little less colour). A model that comes with a base colour and a normal map uses both here: the colour times the occlusion, and the normal
map's detail through the baked light. Sharpen a little after scaling down. Keep the colours weak, only wood may stay warm. The numbers in brackets are
colours from 0 to 255.

1. **A different finish for each part.** A gun in one grey looks like plastic. Make the frame 6 to 8 lighter or warmer than the slide, so that the seam shows; the
   small parts darker, or straw-coloured where the real ones are; bolt, chamber and muzzle bright machined steel; the magazine its own blue, with brass at the top.
2. **Uneven steel.** Noise in several sizes, from broad clouds along the barrel to fine grit and lengthwise machining marks, with warm brown patches of oil
   (62, 52, 44) and cool rubbed ones.
3. **Worn edges, broken up.** Along convex edges (from about 22°) a soft rubbed band of 0.1 to 1.4 mm (112, 115, 120), and bright steel on the crest itself
   (186, 189, 192), through a mask of chips. An even line looks like a cartoon. Add scratches, a hint of rust (96, 62, 40), and dark grime (18, 16, 14) where
   the occlusion is low. A mounted gun's cover is right before the eye, where bright specks look like snow: `surf.metal(..., nicks=0.2)`.
   A tube of 14 sides has edges of 26° all along it and comes out striped: paint from one of 28 sides, and keep the 14 in the model.
4. **Light from above.** Two soft lights, from (−0.28, 0.88, 0.38) and (0.42, 0.80, −0.42) in the gun's own axes, each with a broad and a narrow highlight. Rubbed metal
   and edges shine (roughness 0.1 to 0.3), dirt and parkerized steel hardly do (0.55 to 0.85), and gaps not at all.
5. **Small relief as light and shadow.** Checkering, ribs, medallions and stamps: the side to the light 1.4 times as bright, the other half as bright.
6. **Not too dark inside.** Barrel, magazine, top cartridge and toggle lie inside the gun when the occlusion is baked and come out nearly black, which shows as soon as
   the slide stays back or the magazine is out. Take at least 0.72 for their occlusion, but leave the bore dark.

Two traps. The light is painted on, so do not lay the left and the right side over the same piece of the texture. And a distance to the nearest edge that is only
baked up to a reach (1.4 mm) never gets above it: a mask that asks for more is empty.

For the lower levels, bake from the detailed model too, all levels in one texture. A ray that finds nothing takes a wrong colour: put something
black behind holes that the simple shape has only painted on (the MG 34's cooling jacket).

Put it beside a texture of the game before going on. Pictures for the inventory (`wi_x.bmp`, `ii_x.bmp`) are 64×32, 8-bit: draw them over the
donor's.

## The tables

### `Tables\items.sav`

500 slots; an empty one is a 0 of 4 bytes, a used one 508 bytes. The fields and their order are in `src/game/item_defs.cpp`. Copy the donor's
record and its ammunition's, and change the model names, picture, text, weight, team and the weapon's numbers.

- **Behaviour** (2 pistol, 3 submachine gun, 4 rifle, 5 machine gun (fires only when prone), 6 launcher, 8 mounted, 9 thrown, 12 assault rifle) and **carry mode**
  (1 submachine gun, 2 pistol, 3 rifle, 4 machine gun, 5 launcher) choose the body's animations. Recoil, bursts and how soldiers of the
  computer use it go by the behaviour. In OpenHD2 an item can have a recoil of its own, and its own rules for automatic fire and stance, in `items.toml` (below).
- **Ammunition** is an item of its own. Use an existing one if the calibre is there.
- **A mounted gun's item** (behaviour 8) has no models; its model is the gun or vehicle. The barrel's `itemid` points to it.
- **The number.** An item is its slot's number, in missions, saved games and on the network: never renumber one, and everyone in a game needs
  the same table. **Ammunition for a mounted gun should be below 256**, as should anything kept in a vehicle's or a static gun's store: the
  original game and the 1.12-compatible build have 8 bits for it in network games, so there the other players could not reload the gun.
  OpenHD2 itself takes any number since 1.14. Numbers go up to 499 in `items.sav`, and in OpenHD2 up to 32767: those from 500 up in `items.toml` only
  (below). A weapon for the original game or the 1.12-compatible build needs one up to 499.
- Some rules go by number: the names `giveitem` knows and, without a `holster_slot`, the holster. In OpenHD2 the holster and the aimed weapon's tilt are
  values of the item in `items.toml` (below).

### `Tables\OpenHD2\items.toml`

OpenHD2 (not the original game, nor the 1.12-compatible build) also reads items from a text file, over `items.sav`: [Data tables](Data_Tables.md). A new weapon can be
written there without touching `items.sav`, with its own `holster_slot`, `recoil` and `stance`, and `tools/tables/convert_items.py` shows a donor's values in this
form. `FpvAnims.sav` is needed all the same. For the original game the item has to be in `items.sav`: `tools/add_carried_mg42.py` adds one there, and its
animations to `FpvAnims.sav`.

**In multiplayer** a player gets a new weapon only on maps that list it: an `ITEM` line under the map's `ALLOWEDITEMS` in `mpmaplist.txt`. Its `team` must not be
`none`. Its ammunition comes with it.

- Set `holster_slot = 5` for a gun with a number after 238, or it does not count for the bag on the soldier's model, as the original's guns do.
- Give a gun with iron sights its `front_sight`, under `[items.<number>.scope]`: the metres from the eye to the front sight's tip, aimed. Without it the weapon
  does not tilt with the option "Aimed weapon tilt" (`SightsTilt`). The eye is at the model's origin, so it is the tip's z in the first frame of the
  aimed shot: 0.768 for the MG 34, 0.676 for the MG 42. [Data tables](Data_Tables.md) says how to check it in the game. **A new gun at the number of one of the original's needs
  a value of its own**, or it tilts by the old gun's.
- `test_item_table ITEMS.SAV ITEMS.TOML BASE.SAV` (built with the tests, `tools/tests`) shows which items the file makes the same as the `items.sav` you play with.

### `Tables\FpvAnims.sav`

One entry an item with animations, in a chunk with the number 100 + the item's. It has 13 events, all of which must be there for the original, empty or not: idle, idle empty, fire, fire last, aimed fire, aimed fire last,
reload, jammed, draw, put away, put away empty, aim in, aim out. Each holds up to four files with their share in percent. Copy the
donor's entry under the new number. The names end in `.I3D` in the table and are `.5DS` files.

### Texts

The item's name is a text number, in every language. Take one that is free in the game and in the other mods; 24000 to 24999 are the port's own.

## Testing in the game

| Look at | What it proves |
|---|---|
| Inventory and equipment screen | Item, picture, text, the carried model's nearest level and its texture |
| In hands: standing, crouched, prone, running; on the back; on the ground | Root name, grips, `BUTT`, `backlink`, levels |
| First person: draw, aim, fire, last round, reload, jam, put away | Part names, origins, sights, fingers on the grip, barrel and magazine not black |
| Third person: fire and reload | `flash`, `blsdum`, `cardum`, magazine |
| Walk away 5, 12, 25, 40 m | The levels change without a jump |
| Mounted: get in, both ends of every angle, fire, reload, get out; destroy it | Rig, limits, cameras, companion files |
| Save and load; a multiplayer game with a second player | Item number, both tables |
| `OpenHD2.RPT` | Files that were not found |

Begin with the meshes on a donor (A1), before any table is changed: if that looks right, what fails later is the table.

## What is not known yet

- Tried so far: 23,000 to 28,000 vertices with textures of 2048×2048 (the MG 34s and MG 42s) in the original game; the M1919A4 too, on its tripod and on the Jeep, and about 11,000 with 2048×2048 (Readher's
  pistols) in OpenHD2.
- Hullyeah's lower levels were made for three models, but none has been textured and seen in the game.
- Readher's scripts were run from the shape to the checked models with a simple trial pistol, in Blender 4.1. How the three pistols were built with them is not in
  this repository.
- A new weapon in `items.toml` has been checked with `test_item_table` (the MG 34s), but not in the game.
- There is no general tool here that writes `items.sav` or `FpvAnims.sav` (only the MGs' own, `tools/add_*_mg*.py`), nor one that takes an animation from
  Blender (`hd2_5ds.py` writes one from a script's keys).
- `weapon_check.py` cannot read models with skinned meshes, sectors or occluders (243 of the game's 5,214, no carried weapon among them).

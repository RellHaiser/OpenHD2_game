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
the inventory's picture, on the Degtyarev's rig. It runs in Blender without the add-on. `tools/build_mg34_reload.py` makes its reload.

- [Limits](#limits)
- [The steps](#the-steps)
- [Frame names: carried weapons](#frame-names-carried-weapons), [static and vehicle guns](#frame-names-static-and-vehicle-guns)
- [Animations](#animations)
- [Textures](#textures)
- [The tables](#the-tables)
- [Testing in the game](#testing-in-the-game)
- [What is not known yet](#what-is-not-known-yet)

## Limits

| | Limit | Where it comes from |
|---|---|---|
| Vertices, nearest level of the whole model | **22,000 at most, 18,000 for a rifle or submachine gun** | Our own rule |
| Vertices in one mesh level | 65,535 | `.4ds`: 16-bit indices |
| Levels of detail | 10 a mesh | The engine |
| Materials in one mesh level | 255 | `.4ds` |
| Model name of a carried item | 19 characters, without `.4ds` | `items.sav` |
| Texture maps | Colour, optional opacity, optional environment. **No normal, roughness or metal maps** | `.4ds` materials |
| Animation | 25 frames a second; rotation, position and scale of whole frames | `.5ds` |
| Seats of a vehicle | 6 | The game's menu for getting in |

Vertices are counted as the file holds them: a corner with two normals or two texture coordinates is two vertices. A modelling tool's own
count is often lower, so take the number `tools/weapon_check.py` prints.

Where the budget goes. The game's own models are far smaller, so the limits above are a generous ceiling and not something to fill:

| Model | The game's own | Suggested |
|---|---|---|
| First person (`w_xFPV`), one level | 820 to 2,750 | up to 18,000, 22,000 for a machine gun |
| Carried (`w_x`), nearest level | 290 to 640 | up to 3,000 |
| … next levels | about 80 to 180 at 5 to 11 m, then 40 to 115 | 800 at 5 m, 250 at 12 m, 100 beyond 25 m |
| Static or vehicle gun, nearest level | 1,070 to 2,880 | up to 18,000, used below 1 to 2 m only |
| … next levels | | 4,000, 1,000, 300 |

Every soldier in view draws a carried model, while only one first-person model is ever drawn: spend the vertices there. A static gun is its
own first-person model, so its nearest level may be fine and the next must be much coarser. The suggested numbers are not measured yet.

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
each has to be an object of its own.

### 2. Model it

- True scale in metres.
- One object for each part the donor animates, **named exactly as the donor's**, capitals too. Everything that does not move is joined into one
  object, `fpv_weapon` in first person. An object that is a part of its own only in the real weapon costs a draw call and gives nothing.
- Each moving part's origin where the donor's is (the bolt's axis, the magazine's catch): the animation's keys are for that point.
- Real holes and thin edges only where the player's eye is, at the sights and the receiver. A cooling jacket's holes belong in the texture's
  opacity map or painted dark in the carried model.
- Keep the high-detail model: the levels and the texture are made from it.

### 3. Prepare it in Blender

1. Import the `.glb`. Turn it so that the **muzzle points to Blender's +Y** and the top to +Z, and apply rotation and scale. Blender's +Y is
   the game's +Z (forward).
2. Reduce to the budget; join, name and set the origins as in step 2.
3. Bake the texture ([Textures](#textures)).
4. Make the lower levels. Decimate alone stops early on a weapon of many separate pieces (the MG 34 at 867 triangles, for a target of 190).
   Join the pieces into one closed shape first (Remesh, voxels of 5 mm) and decimate that. Thin sheet, such as a drum's shell, is torn by
   it: take its convex hull. A round barrel jacket is best made anew, as a turned shape of 12 sides. In the `ls3d_tools` add-on a level is a child object marked *LOD*. The
   *draw distance* is the one up to which **that** level is drawn; the last level has 0.
5. Mark sharp edges and **split them (Edge Split), and shade everything smooth**: see the note on normals below.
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

- Move the dummies that no longer fit the new shape: `blsdum` and `flash` to the muzzle, `cardum` to the ejection port, `RW`, `LW` and
  `BUTT` to the grips and the stock, `backlink`.
- Empty the donor's visuals that have no new mesh (`f['instance'], f['lods'] = 0, []`), or its old parts stay in the gun.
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
game's weapons have a few (the K98 ejects no cases in first person), so compare with the donor's. Look at it too, with `render4ds.py`.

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
- **What does not turn with the gun** goes under other frames: a visual below `HORTNN` only turns to the sides, one below `VERTNN` turns and
  elevates but stays behind when the barrel recoils. The hands' `LWS` and `RWS` may be there too.
- **Files that go with it:** `<model>_fNN_MM.5DS` (a shot: the game plays it on the whole model, so it also moves the belt and the camera; the
  stock `.4ds` of the same name is only what it was made with), `C<model>` (destroyed; the MG 42 has none), `s<model>` (shadow; none either), and
  for a vehicle `DM<model>` (damage zones). A model with a new name needs its own. `tools/build_shadows.py` makes shadows.
- **Clearance:** `tools/gun_clearance.py` finds the angles at which gun, mount and vehicle touch.
- **A new gun on a map** needs a mission that places it: an actor in the mission's `actors.bin`. The halftrack script replaces the model name
  of actors that are there with one of the same length, the easiest way to try a gun. The gun's ammunition is in the mission's `items.dat`,
  by the actor's name. `tools/add_mounted_mg34.py place` changes both.

## Animations

Use the donor's. An entry in `FpvAnims.sav` names a file, so several weapons can share one set. It works when:

- the parts have the donor's names, origins and place below `fpv_weapon`;
- the grip and the fore-end are where the donor's are, since the animation also moves the hands (`Bip01 …`). More than a centimetre or two
  is visible.
- **the sights are where the aimed pose looks.** The eye is at the model's origin. Read `fpv_weapon`'s position from the donor's aimed shot
  (the Degtyarev's is 0.056 below the eye) and place the mesh so that the line over the rear notch is that far above its origin, with the front
  post's tip on the same line.

If only the names differ, `hd2_5ds.py` has `rename`; for a part that sits elsewhere `shift_positions`, and `scale_motion` for a shorter or
longer stroke.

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

So the game's are **dark, nearly grey, and have their light painted in**: black in the gaps, bright worn edges. A base colour has neither,
because a modern renderer adds them, and it looks flat and pale here. To make one:

1. Bake into one picture: base colour × ambient occlusion (strong), plus the edges and worn metal lightened, plus soft light from above. The
   normal map's detail comes in through this light, since the game cannot use the map.
2. Lay out **one texture for the weapon**, the same for the first-person and the carried model.
3. Scale to **512×256 or 512×512**, 1024×512 at most for a machine gun with its mount. Sharpen a little after scaling.
4. Lower it to a mean of about 0.2, with the darkest parts at 0 and little colour. Wood may stay warm.
5. Save as BMP, 24-bit or 8-bit with a palette, sides powers of two. An opacity map is a second BMP.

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
  computer use it are fixed for each behaviour in the code ([Hardcoded game data](HD2_Hardcoded_Game_Data.md)).
- **Ammunition** is an item of its own. Use an existing one if the calibre is there.
- **A mounted gun's item** (behaviour 8) has no models; its model is the gun or vehicle. The barrel's `itemid` points to it.
- **The number.** An item is its slot's number, in missions, saved games and on the network: never renumber one, and everyone in a game needs
  the same table. **Ammunition for a mounted gun should be below 256**, as should anything kept in a vehicle's or a static gun's store: the
  original game and the 1.12-compatible build have 8 bits for it in network games, so there the other players could not reload the gun.
  OpenHD2 itself takes any number since 1.14. A carried weapon's number may be up to 499.
- Some rules go by number: the first-person sights' tilt (`FRONT_SIGHTS`), the holster and `giveitem`. A new item gets the default.

### `Tables\FpvAnims.sav`

One entry an item with 13 events, all of which must be there, empty or not: idle, idle empty, fire, fire last, aimed fire, aimed fire last,
reload, jammed, draw, put away, put away empty, aim in, aim out. Each holds up to four files with their share in percent. Copy the
donor's entry under the new number. The names end in `.I3D` in the table and are `.5DS` files.

### Texts

The item's name is a text number, in every language. Take one that is free in the game and in the other mods; 24000 to 24999 are the port's own.

## Testing in the game

| Look at | What it proves |
|---|---|
| Inventory and equipment screen | Item, picture, text, model |
| In hands: standing, crouched, prone, running; on the back; on the ground | Root name, grips, `BUTT`, `backlink`, levels |
| First person: draw, aim, fire, last round, reload, jam, put away | Part names, origins, sights |
| Third person: fire and reload | `flash`, `blsdum`, `cardum`, magazine |
| Walk away 5, 15, 40 m | The levels change without a jump |
| Mounted: get in, both ends of every angle, fire, reload, get out; destroy it | Rig, limits, cameras, companion files |
| Save and load; a multiplayer game with a second player | Item number, both tables |
| `OpenHD2.RPT` | Files that were not found |

Begin with the meshes on a donor (A1), before any table is changed: if that looks right, what fails later is the table.

## What is not known yet

- A first-person model of 17,900 vertices (the MG 34) works in the original game. Nothing between that and 22,000 has been tried.
- There is no tool here that writes `items.sav` or `FpvAnims.sav`, nor one that takes an animation from Blender (`hd2_5ds.py` writes one from a script's keys).
- `weapon_check.py` cannot read models with skinned meshes, sectors or occluders (243 of the game's 5,214, no carried weapon among them).

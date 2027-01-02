# Plan: ammunition belts and strips that move and run out

The goal: the belt of a mounted machine gun hangs by its weight, comes out of a box and gets shorter as the gun fires. The strip of a Breda M37 slides
through the gun, and each round comes out as an empty case.

**Status (2027-01-01): the strips of the Breda M37 and the Type 92 are built** (phase 2) and tried in single player, in the mods' test ranges and in Burma 1.
**So are the belts** (phases 3 and 4): all M1919A4s, MG 34s and MG 42s on tripods and bipods, the M2HBs, the twin .50, the TK vz. 37 and the Jeeps' guns. They
were tried in single player, in the test ranges and in Africa 1 and 3, Arctic 1 and 3 and Sicily 2. Nothing of it has been in a network game yet. **Of the tables**
(phase 1) item 216 has its 250 rounds, in OpenHD2_mod's `items.toml` files, and the stationary MG 34s with a belt (361) take it. Those with a drum, the lying one and the
BMW's, are an item of their own (369). **The drums** of the
carried MG 34 and MG 42 and of the BMW's MG 34 have their belt too (phase 5), tried in the M1919's and the BMW's test ranges. The belt-fed guns of other
vehicles have none of this. *Today* describes the code, the original's files and the models of
[OpenHD2_mod](https://github.com/RellHaiser/OpenHD2_mod) as they were before. *Design* is a proposal where it does not say *built*. What is settled is in
[Decisions](#decisions), what is not in [Open questions](#open-questions).

## Decisions

| Date | Question | Decision |
|---|---|---|
| 2026-12-31 | How many rounds do the stationary MG 34 and MG 42 have? | **250, from a box,** as the M1919A4. 50 and 75 are drums: the Gurttrommel's belt of 50, and the 75 of the Patronentrommel, which does not fit the MG 42 |
| 2026-12-31 | Do they share their ammunition? | **Yes, one belt item for both** |
| 2026-12-31 | Which item is that belt? | **216 itself, with 250 rounds.** The Ju 88's guns, which use it too, were to get a new item with the 75 rounds: dropped, see 2027-01-01 |
| 2026-12-31 | The MG 34 on the BMW R 75? | **It keeps the Gurttrommel with 50 rounds** and takes the carried MG 34's item (309) instead of the stationary one's (361). Since 2027-01-01 item 369 instead, see there |
| 2026-12-31 | Belts in drums: the BMW's, the carried MG 34 and MG 42? | **Last of all.** The drum hides nearly all of the belt. Built on 2027-01-01: a belt on a fixed way, without a chain |
| 2026-12-31 | Who changes the item tables? | RellHaiser |
| 2027-01-01 | Can it be switched off? | **Yes, by one setting for all guns,** `[Graphics] MovingBelts`. Nothing for it in `items.toml` |
| 2027-01-01 | And the guns of the Ju 88? | **They keep 216, with its 250 rounds.** Their models are all the belt-fed MG 81, without the MG 15's drum of 75. So no new item, and Africa 6's `items.dat` stays as it is |
| 2027-01-01 | The lying MG 34 and the BMW R 75's gun, when 361 takes 216? | **A new item, 369:** 361 with the drum of 50 rounds (201). The lying gun has the Gurttrommel now, as a box would slide over the ground with it, and needs the gunner's pose that comes with `projectile_type` 0, which 309 does not have. The BMW's gun then plays as before |

## Today

### Why the belts look wrong

- **Nothing bends except at a shot.** Five to nine rounds next to the feed are frames of their own (`naboj01` ...). Below them hangs one stiff piece
  (`pas01`, `ammo07`). Only the shot's `.5DS` moves them.
- **The belt is fixed to the gun.** It hangs along the gun's down, not the world's, so it slants when the gun tilts. Nor does it swing.
- **It ends in mid-air.** The M1919A4 has 250 rounds, 3.9 m of belt, and shows eleven.
- **It never runs out.** Each shot moves the belt on by a round and then puts it back. That looks endless, and the last round looks like the first.
- **The Breda's strip** is one mesh (`brpas`) with eleven rounds on the left and four empty cases on the right, whatever is left in the gun.

### What the game knows

- **The rounds left.** `C_SeatWeapon::GetRounds` has them on every machine: the other players' shots count them down too. During a reload it says 0.
- **Who joins a network game later** is not told the rounds of a stationary gun (`C_StaticWeapon::WriteState`), only when somebody next takes its
  seat. Until then he sees a full belt.
- **Several barrels share one item.** The PT boat's twin .50 fires left and right in turn from the same 250 rounds.

### The items

From the original's `items.sav` and OpenHD2_mod's `items.toml`:

| Gun | Item | Ammunition | Rounds | Between shots | Reload |
|---|---|---|---|---|---|
| MG 42, stationary | 33 | 216 | 75 | 100 ms | 4.5 s |
| MG 34, stationary (mod), and the BMW's | 361 | 201 | 50 | 100 ms | 4.5 s |
| MG 34, carried (mod) | 309 | 201 | 50 | 100 ms | 2.64 s |
| MG 42, carried (mod) | 362 | 446 | 50 | 100 ms | 2.64 s |
| MG 81 of the Ju 88 (the original calls 37 and 42 "MG 15") | 37, 42, 43, 55 | 216 | 75 | 100 ms | 4.5 s |
| M1919A4 | 34 | 202 | 250 | 200 ms | 4.5 s |
| Twin .50 | 35 | 218 | 250 | 100 ms | 4.0 s |
| M2HB | 36 | 203 | 100 | 200 ms | 4.0 s |
| TK vz. 37 | 40 | 219 | 200 | 100 ms | 4.5 s |
| Type 92 | 30 | 199 | 30 | 100 ms | 2.64 s |
| Breda M37 (mod) | 363 | 217 | 20 | 133 ms | 2.64 s |

A weapon holds as many rounds as its ammunition's item has (`C_WeaponItem::Init`), so one gun cannot have 250 rounds and another 75 from the same
item.

**The missions name the ammunition.** Each gun's spare belts are in the mission's `items.dat`, by the item's number. Item 216 is in 144 stores in 42
missions:

| Store of | Stores | Spare belts |
|---|---|---|
| a stationary MG 42 | 139 | 1 to 20, mostly about 9 |
| a halftrack | 4 | 5 to 8 |
| the Ju 88 of Africa 6 | 1 | 49 |

## Design

### The belt item of the MG 34 and MG 42

**216 itself becomes the belt of 250,** also for the four guns of the Ju 88, whose models are belt-fed.

- All 139 stores of the MG 42s stay right, and so do those of maps and missions made by others.
- No mission's `items.dat` has to change for it, nor is there a new item. The Ju 88's store in Africa 6 has 49 spare belts, so 12,250 rounds for 3,675.
- The stationary MG 34 (361) takes 216 as well. `tools/add_mounted_mg34.py place` in OpenHD2_mod changes the stored belts to 201 only for the lying gun (369),
  and the missions already made with the others need 216 back.

The other way round, a new item for the stationary guns, would leave 139 guns with belts that they cannot load, until their missions are changed.

**This changes how the guns play,** which is a decision of its own ([Q1](#open-questions)):

| | 75 rounds | 250 rounds |
|---|---|---|
| Fire without a pause | 7.5 s | 25 s |
| Then a reload of | 4.5 s | 4.5 s |
| Rounds at a gun with 9 spare belts | 750 | 2500 |

The Ju 88's guns in Africa 6 fire as long without a pause, too. An enemy gunner never uses up his last belt (`keepLastMagazine`), so only the
pauses matter with him. In network games a stationary gun gets a spare belt
every 30 s (`fixed_refill` in `vehicles.toml`), now with 250 rounds.

### One rule for belts and strips

The game places the rounds from the number that is left, and no longer from an animation:

- **Fed** = the rounds of a full belt less those left. It does not jump to the next whole number at a shot but eases there, in about the time between
  two shots, 80 ms at the most.
- **A round** has its place in the belt. It is drawn while it has not been fired.
- **While reloading** there are no rounds, so the belt or strip is gone. The new one is there when the gun is ready.
- **With several barrels** each belt takes its share of the shots.

Nothing is sent over the network or saved, and nothing of it has an effect on play. The dedicated server leaves it out.

### Strips

**Built** (phase 2). No physics. For the Breda M37:

- **The strip's model** has the bare strip, a round and an empty case, one of each. The game makes the 20 places from them.
- **The strip** is moved by one pitch (15 mm) a shot, from the left to the right. A place shows its round until that is fired, and then the case.
- Full, it stands out on the left. After the last shot all of it is on the right.

The Type 92 is the same with 30 places (12.7 mm), but its places are empty after the shot: its cases fly out.

**To measure first:** a strip that slides 30 cm needs free room on both sides, at every aim, and beside the gunner's hands and eye.

### Belts

A belt has three parts:

1. **In the gun:** along a path that the model gives, out of the feedway and over its edge.
2. **Hanging:** a chain of points, one for each round, a pitch apart. Gravity pulls it down in the world, whatever the gun's aim.
3. **The lower end:** in the box. What is in there is not drawn.

**How it runs out.** While more rounds are left than hang between box and gun, the lower end is held at the box's opening and the belt moves up
through it. After that the end comes free, swings, and the last rounds go up into the gun.

**The chain** (built):

- Verlet integration with fixed steps (240 a second), so that it looks the same at every frame rate (see `frame_steps.h` for why that matters here).
- Each pair of points is kept one pitch apart, in a few passes a step.
- **It bends one way only.** Cartridges lie side by side, so a belt rolls up but hardly bends to the side. A limit for each: how far two rounds may
  turn against each other about their own axis, and a far smaller one across it. Between gun and box the rounds turn gradually from the gun's
  direction to the box's.
- **What it cannot pass through:** the ground, whose height beside the gun the model gives (`floor`; the plan was a ray down, but the box has to stand
  there anyway), and a few capsules for the tripod's legs, the box's edge and walls and the gun's side. Nothing else: no soldiers, no trench walls, no other
  objects. At the limits of aim the belt of a gun in a narrow trench can go through its boards.
- **The length is solved exactly** every other pass, for the whole chain at once. In passes alone a belt of 100 rounds stretched by a quarter.
- **It is a little stiff against being wound,** so that a long belt does not hang twisted.
- **On a vehicle** the chain goes along with it, and only what changes the speed pushes the belt.
- **A taut belt draws more out of the box,** up to 40 % of the straight way, and this sinks back when it is no longer needed. Without that the belt was
  stretched by a quarter when the gun turned and tilted to its limits.
- **It does not stay caught.** Torn through the limits of aim, a belt can turn once about itself or get to the wrong side of a leg, and held at both ends it
  never gets out of that: in the test it happened in 43 of 48 such sweeps. So when it is turned or drawn out for a second (a quarter of one when it has turned
  right over), a new belt is worked out for the same aim, in 12 frames. If that hangs better, the old one goes over to it in half a second (`C_GunBelt`).
- **It rests.** When nothing moves any more it is no longer computed. Beyond 20 m, where the rounds are not drawn today either, it is not computed at
  all.

**How much is drawn.** At the crouching gunner's M1919A4 about 0.4 m hangs free, and 30 rounds are drawn, up to 45 at the limits of aim. Each has 346 vertices
up to 3 m, 190 up to 8 m and 81 up to 20 m: about 10,000 near by. An MG 42 on the high tripod or in a trench has about 1.4 m and 100 rounds, with 71
vertices each.

**What it costs:** 0.06 ms a frame by itself while it moves. In the game it was 0.1 to 0.5 ms for the long ones, and around 1 ms at most while a caught one is replaced. It is
nothing worth naming while the belt rests, and about 5 ms once for a new belt at the start and after a reload.

**The empty cloth** of the M1919A4 (`pas_prazdny`) on the other side stays as it is at first. It can become a second chain that grows with each shot.

### The box

| Gun | Belt | Box |
|---|---|---|
| M1919A4, the gunner crouching or lying | 250 × 15.5 mm = 3.9 m | The Jeep's box without its tray, on the ground to the left |
| M1919A4, the gunner standing | as above | The Jeep's box with its tray, on the gun |
| M1919A4 on the SAS Jeep | as above | Its own, on the gun's tray |
| MG 34 and MG 42: Lafette, bipod in a trench, anti-aircraft tripod | 250 × 14.5 mm = 3.6 m | New (`w_mgkasten`, without its lid), on the ground to the left |
| MG 34 and MG 42, the gunner lying | as above | The same one, close to the gun. It turns with it, as the barrel sweeps over the place |
| M2HB, also on the Jeeps | 100 × 24.5 mm = 2.5 m | Its own, at the gun |
| Twin .50 | 250 for both guns | Its own two. The belts run over the mount's guides, which turn with the guns but do not tilt |
| TK vz. 37 | 200 × 19 mm = 3.8 m | Its own, on the cradle to the right |

All of these are built. A layer of rounds lies in the box until the belt's end has left it. In the boxes one can look into from above it goes down with the shots.

A box on the ground stands still while the gun turns. That is no trouble for a chain: its two ends are held by different parts of the model.

**The game sets a box on the ground down** (`belt_stand.h`), as the missions put the same model on floors, in trenches and over sandbags. Once, at the start, it looks for
the nearest place that is level to 5 cm, up to 60 cm further out and 24 cm ahead or back, not through a wall. If there is none that is level to 15 cm, the box stays where
the model has it. In Africa 1 that moves one box out from between a parapet and sandbags, and lifts another by 8 cm onto its trench's floor. In Africa 3 one gun
stands in a gap too narrow for a box, and there it is partly in the rock.

### The drums

The Gurttrommel has an opening towards the gun. One looks into it in the first-person reload, and sees from above what lies between the drum and the gun. Until now
it was plainly empty, also when the soldier brought a full one. Nothing hangs free there, so the belt has **a fixed way** and no chain: from the chamber through the
opening, and a little up the inside of the drum's wall. The seven or eight rounds on it move on with the shots, and the last ones leave it empty.

**In the first-person reload** the drum that is taken off shows what was left in it, and the one that comes back is full. The weapon itself has its new rounds from
the start of a reload, so the game goes by the drum's place: it has been more than 10 cm away and comes back. While it is off the gun only the rounds in it are
drawn. The BMW's gunner has no such reload, and the belt is gone until the gun is ready.

**The models that others see in a soldier's hands** (`w_mg34.4ds`, `w_mg42.4ds`) have none of this: their drums are closed, without an opening.

### The model

The gun's model gets a few new dummies, which tell the game where a belt or strip runs. The round, the empty case and the bare strip are in **a model
file of their own:** in the gun's model the original game would draw them, as it draws every mesh. Guns with the same belt share the file.

The original game does not know the new dummies and never opens the new file, and **the fixed belt stays in the gun's model for it.** OpenHD2 hides
that one. So a gun works in both games, and one without the new dummies, or whose belt file is missing, looks in OpenHD2 as it does today.

**The player's switch** (built) is `[Graphics] MovingBelts`, also in the Options menu under Graphics, on by default. Off, all guns show their fixed belts and strips,
and the drums are empty. It counts at once, for this player's picture only. The number of rounds does not depend on it.

All of these are built (`00_00` is seat and barrel, as in `BARREL00_00`; lengths in metres):

| In the gun's model | Kind | Says |
|---|---|---|
| `BELT00_00` | dummy, below what the feed moves with | There is a belt: its chambered round. Its properties: `belt=belt_m1919,pitch=0.0155`, the file without `.4ds`; `floor=0.405`, the ground's height in the model; `roll` and `fan`, how far two rounds turn against each other about their own axis and across it (degrees; 40 and 4.6 if left out) |
| `beltway1`, `beltway2` ... below it | dummies | The path in the gun, from the chamber to where the belt is free |
| `beltway3_00_00` ... anywhere | dummies | The same where it does not tilt with the gun, such as a guide on the mount. The bullets point along their z axes |
| `BELTSTAND00_00` | dummy, below the model itself | For a box that stands on the ground: the middle of its bottom. The box, its rounds, `BELTBOX00_00` and the box's `beltleg`s are below it. `length=0.37,width=0.11`, along x and z, and `away=-0.6`, how far it may be moved along x |
| `BELTBOX00_00` | dummy | Where the belt comes up from the rounds in the box. `slack=1.06`: how much longer than the straight way it is. `sinks=0.126`: how far the rounds in the box go down until the last has left it. Without this dummy the belt hangs free and is as long as its rounds |
| `beltleg` | dummies | A capsule that the belt does not pass through, along the dummy's z axis, its place the middle: `length=0.31,radius=0.02` |
| `BELTDRUM00_00` | dummy, below the drum: `magazine` in a carried gun's first-person model (always `00_00`), anything of a mounted one | There is a belt in a drum: its chambered round, the bullets along the dummy's z axis. Its properties: `belt=belt_gurt34,pitch=0.0145`, and `opening=3`, which of the `beltway`s below it is the first in the drum |
| any visual with `beltstore` in its properties | | The rounds in the box: hidden when the belt's end has left it |
| `of=00_01` beside `beltstore` or `fixedbelt` | | Whose it is, in a model with several belts |
| `STRIP00_00` | dummy, below what the feed moves with | There is a strip: the place of its first round, in the chamber, while it is full. It moves along the dummy's x axis. Its properties: `strip=strip_breda37,pitch=0.015`, the file without `.4ds` and metres |
| any visual with `fixedbelt` in its properties | | Part of the fixed belt: hidden when the game moves a belt or strip itself |

| In the belt's or strip's file | Kind | Says |
|---|---|---|
| `round` | visual | One round, with its link on a belt, about its middle |
| `case` | visual | An empty case at the same place. Without it the place is empty after the shot |
| `strip` | visual | The bare strip, its first place at the origin and the others along -x |

The names must not begin like those that the game looks for with a wildcard: `BARREL`, `SHDUM`, `CARDUM`, `HORT`, `VERT`, `AIM`, `VIEW`, `SEAT`.

### The code

- **`src/game/belt_feed.h`** (built): the counting alone, without the engine, so that `test_belt_feed` can have it: which rounds are fired, how far the
  belt has moved on, and the share of each of several barrels.
- **`src/game/weapon_strip.h` and `.cpp`** (built): the strips. `C_SeatWeapon` has one for each barrel.
- **`src/game/belt_chain.h`** (built): the chain, also without the engine, and `C_GunBelt`, which frees a belt that is caught.
- **`src/game/weapon_belt.h` and `.cpp`** (built): finds the dummies, opens the belt's file, makes the rounds from the one in it and places them. Only the
  client has it (`client_only` in `hd2ds_sabresquadron/CMakeLists.txt`). `belt_parts.h` has what it shares with the strips.
- **`src/game/belt_drum.h`** (built): the way of a drum's belt and which drum the reload shows, also without the engine. **`drum_belt.h` and `.cpp`** (built) place
  the rounds. `C_SeatWeapon` has one for each barrel, `C_FirstPersonView` one for the gun in the hands.
- **`C_ItemDef::GetFpvModel`** (built) copies a `magazine` with all that is below it. Before, and in the original, only the frame itself outlived the model's file.
- **`src/game/belt_stand.h`** (built): where the box is set down, also without the engine.
- **`C_SeatWeapon`** (built) owns one for each barrel, so stationary guns and those on vehicles have it alike. It is updated **after** the model's animation
  (`UpdateBelts`). Both `C_StaticWeapon::Update` and `C_Car::Update` update the weapon first and animate the model after it, so a belt moved with the weapon
  would trail the recoil by a frame.
- **A gun that nobody mans** is not animated, but its belt is still moved, and comes to rest after the gunner has left.
- **On a vehicle** the chain's space goes along with the model (`C_WeaponBelt::Follow`), and changes of its speed push the belt (`C_BeltChain::Push`).
- **The rounds must not count for the gun's box.** `C_StaticWeapon::UpdateVolume` makes the collision box from all visuals, every frame while the gun
  is manned. A belt in it would push soldiers away. All that the game adds gets `VISFLAGS_1000`, which leaves it out.
- **A destroyed gun** (`ShowDestroyed`) has no belt.

## Phases

1. **The tables:** 216 with 250 rounds (done, for OpenHD2: the original game's `items.sav` keeps 75, see [Q4](#open-questions)). 361 to 216, and the lying MG 34 and
   the BMW's gun to 369, with the drum (done).
2. **Strips (built):** the counting, its test, and the Breda M37. Then the Type 92.
3. **The belt, on one gun (built):** the chain, its test, and the crouching gunner's M1919A4 with a box.
4. **The other belts (built):** the rest of the M1919A4s, the MG 34s and MG 42s with their box, the M2HB, the twin .50, the TK vz. 37.
5. **The drums (built):** the BMW's, the carried MG 34 and MG 42.

Phases 2 and 3 do not need phase 1.

## Tests

- **`test_belt_feed`** (built; ctest, no game files): the counting. A full belt, the last round, a reload, two barrels.
- **`test_belt_chain`** (built; ctest, no game files): the chain keeps its length, hangs straight down when left alone, looks the same at 30 to 1000 frames
  a second, comes to rest, but not while the gun moves with the last rounds in it, does not explode after a second's pause, hangs as before after 48 sweeps through the limits of aim beside a tripod's leg, and swings
  when a vehicle jerks but not while it drives on.
- **`test_belt_stand`** (built; ctest, no game files): where the box is set down, on level ground, a slope, beside sandbags and a wall.
- **`test_belt_drum`** (built; ctest, no game files): the rounds on the way through the opening, how they run out, and which drum a reload shows.
- **For the drums,** by scripts: the last rounds, a reload with an empty drum and one with 20 rounds left, another weapon and back, a restart. Saved games are still to be done.
- **In a mission, for each gun:** fire the whole belt and reload. Aim to all limits while firing. Leave the gun and come back. Save and load with half
  a belt. Done by scripts: every gun's limits of aim and its last 40 rounds; the reload, a wreck, a restart and a saved game with one M1919A4, MG 42 or MG 34.
- **On a vehicle:** the SAS Jeep was driven off and braked on the range. Rough ground and hard turns are still to be done.
- **In a network game:** another player's gun, and one who joins later. Still to be done.
- **The same models in the original game:** they look as before, but the M1919A4s, MG 34s and MG 42s have the box beside them. Still to be done.
- **Cost:** the frame time with several manned guns near by, against today's.

## Open questions

- **Q1. Do 250 rounds need a counterweight?** The MG 42 then fires for 25 s without a pause, also at the player. Possible: leave it so (the M1919A4
  fires 50 s already), a longer `reload_time`, or fewer spare belts. The last would mean changed `items.dat` files after all. Proposed: leave it, and
  play it first.
- **Q2. Where does the box stand when the gun is on a wall?** Built: the game looks for a level place ([The box](#the-box)). Normandy 3 (multiplayer) and most
  missions are still to be looked at.
- **Q3. Does the anti-aircraft MG get a box on the ground?** Built so, with 1.4 m of belt. In Arctic 3's tower it stands on the floor.
- **Q4. The original game with the same tables.** An `items.sav` for it would need the same changes, and every player of a network game the same
  number of rounds. Does this go into the model pack for the original game, or is it for OpenHD2 alone?
- **Q5. Should who joins later see the right belt?** It would mean sending the rounds with the state of a stationary gun, which changes the network
  format. Not in the 1.12-compatible build. Proposed: no, it only shows until somebody mans the gun.

## Still to be checked in the code

- Whether frames that the game adds to a model at run time are drawn right in mirrors and have no effect on the line of fire.

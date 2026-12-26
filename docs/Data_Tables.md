# Data tables

OpenHD2 reads some of the game's data from TOML files of its own. They hold what the original had fixed in its code, and they can change
every value of the original table they belong to.

| Table | File | Original table | What it holds |
|---|---|---|---|
| Items | [`data/tables/items.toml`](../data/tables/items.toml) | `Tables\items.sav` | How weapons are handled, what mines, helmets and radios do, where items are worn. It can give any value of `items.sav` too |
| Holsters | [`data/tables/holsters.toml`](../data/tables/holsters.toml) | none | The pouches and holsters on every soldier's model |
| Materials | [`data/tables/materials.toml`](../data/tables/materials.toml) | `Tables\hdmaterials.def` | What surfaces do: water, minefields, deadly ground, borders, footprints, dust, the sound of rooms. It can give any value of `hdmaterials.def` too |

The files in this repository have only what the original tables have not. They never have the game's own data: see
[Converting an original table](#converting-an-original-table).

## Where the values come from

The game reads up to three sources. A later one goes before an earlier one, value by value:

1. The original table, such as `Tables\items.sav`, or a mod's in its place.
2. The file built into the program, which is the one in `data/tables`.
3. `Tables\OpenHD2\<table>.toml` in the game's folder or in an archive. The packages have a copy of the built-in file there.

- **A file needs only what it changes.** Everything else keeps the value from before. A missing file changes nothing.
- **A loose file hides an archive's.** As with every file of the game, `Tables\OpenHD2\items.toml` in the game's folder is read instead of
  one in an archive. A mod that has such a file in its archive works only without the loose one.
- **Mods do not have layers of their own yet.** Of several mods with an `items.toml`, one is read.
- **The 1.12-compatible build** reads only the first two. It plays with original clients and servers, which have nothing else.

### Mistakes in a file

A value that is wrong is left out, and the rest of the file counts. A file that is not TOML is left out whole. What was left out, with its
file and line, is in `log.txt` and in `Tables\OpenHD2\errors.log`:

```
Tables\OpenHD2\items.toml, line 12: items.61.holster_slot has to be a whole number from -1 to 13
```

## items.toml

```toml
[behaviours.rifle]              # every item of the behaviour
recoil = 0.5

[components.mine]               # every item with the component
trigger_radius = 0.2

[items.61]                      # one item, by its number
holster_slot = 7
weight = 0.5                    # a value of items.sav

[items.70.mine]                 # one item's component
triggered_by = "humans"
explosion_radius = 6.0          # a value of items.sav
```

An item's own value goes before its component's and its behaviour's.

### OpenHD2's values

Under `[behaviours.<name>]` or `[items.<number>]`:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `holster_slot` | -1 to 13 | see below | Where a soldier wears it: a slot of `holsters.toml`, -1 nowhere |
| `recoil` | 0 to 100 | 1.0 | How far a shot moves the aim |
| `recoil_through_reticle` | 0 to 100 | as `recoil` | The same with a scope that has a reticle |
| `automatic` | true, false | true | The weapon goes on firing while the key is held |
| `stance` | `any`, `still`, `prone` | `any` | How it is fired: `still` not moving and not lying, `prone` lying and not moving |
| `reach` | 0 to 100 | 1.2 | How far a blow reaches, in metres |
| `backstab_reach` | 0 to 100 | 0.5 | The same for the stab in the back, with `KnifeTakedown=0` |
| `takedown` | true, false | true | An item of the behaviour `melee`: the takedown from behind (`KnifeTakedown`) is done with it. The empty hands have false |

Without a `holster_slot`, ammunition is worn by its `pouch` (0 in slot 2, 1 in slot 3), other items up to number 238 in slot 5, and the items
after that nowhere. That is the original's rule.

Under `[items.<number>]` alone:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `compass` | true, false | false | It is a compass |
| `camera` | true, false | false | It is a photo camera |
| `equip_in_hands` | true, false | true | The equipment screen puts it into the soldier's hands |
| `fallback_model` | a model file's name | none | The model where the file of `model` is missing |

A model is the mesh with the name of its file. Headgear whose file has none of that name gets the file's first mesh.

Under `[components.<component>]` or `[items.<number>.<component>]`:

| Component | Key | Value | Without it | What it does |
|---|---|---|---|---|
| `mine` | `triggered_by` | `any`, `humans`, `vehicles` | `any` | What sets it off |
| `mine` | `trigger_radius` | 0.01 to 50 | 0.15 | How near a wheel has to come, in metres |
| `mine` | `step_radius` | 0.01 to 50 | 0.5 | How near a soldier has to step, in metres |
| `mine` | `sink_depth` | -1 to 1 | 0 | How deep it is laid, in metres |
| `firearm` | `flare` | true, false | false | It fires signal flares |
| `scope` | `reticle` | a frame's name | by `aim_mode` | The reticle on the screen, a frame of the HUD's scene |
| `scope` | `front_sight` | 0 to 10 | 0 | Iron sights: how far the tip of the front one is from the eye, aimed, in metres. See below |
| `scope` | `sight_tilt` | 0 to 9 | 3 | How far the weapon tilts about that tip, in degrees |
| `uniform` | `bare_headed` | true, false | false | No headgear is chosen for it |
| `backpack` | `support` | `none`, `air_attack`, `artillery` | `none` | What a radio calls |
| `headgear` | `helmet_pass_chance` | 0 to 1 | 0.3 | A helmet: the chance that a bullet goes through |
| `headgear` | `helmet_pass_damage` | 0 to 100 | 5.0 | The bullet's damage then, times this |
| `headgear` | `helmet_stop_damage` | 0 to 100 | 0.2 | The damage of one that does not, times this |

**The aimed weapon's tilt** (`SightsTilt`) needs a weapon's `front_sight`: without one it does not tilt. To find it for a mod's weapon, turn
the option on, aim, and look at the tip of the front sight while the weapon tilts. It has to keep still. If it rises, the value is too small,
and if it drops, too large. The original's weapons have 0.49 to 0.97. Where a mod has another weapon at one of their numbers, that weapon needs a
value of its own, or 0.

### The values of items.sav

An item has `record`, its kind of entry, `components`, at most two, and these values. A number with a name can be given as either.

| Where | Keys |
|---|---|
| Every item | `name` (a note, the game does not read it), `text` (its name's number in the text files), `model`, `fpv_model`, `image`, `weight`, `size`, `team`, `category`, `shell_sound`, `armed_sound`, `pouch` |
| `record = "ammo"` | `rounds` |
| `record = "animated"` | `carry_mode`, `behaviour`, `attachment`, `ammo_item` |
| `record = "static"` | `carry_mode`, `behaviour`, `headgear_item`, `unknown_5c`, `unknown_64` |
| `melee`, `mine`, `projectile`, `firearm` | `damage`, `shot_sound`, `attack_delay`, `effect`, `can_reload`, `unknown_0c` |
| `melee` | `ideal_range` |
| `mine` | `explosion_radius`, `unknown_24` |
| `projectile` | `short_name`, `projectile_type`, `reload_sound`, `reload_time`, `muzzle_velocity`, `ideal_range`, `damage_falloff`, `aimed_dispersion`, `fuse_time`, `explosion_effect`, `explosion_sound`, `explosion_damage`, `explosion_radius`, `unknown_48`, `unknown_50` |
| `firearm` | `short_name`, `projectile_type`, `reload_sound`, `reload_time`, `muzzle_velocity`, `ideal_range`, `damage_falloff`, `aimed_dispersion`, `last_shot_sound`, `bolt_sound`, `unknown_24`, `unknown_44`, `unknown_58` |
| `scope` | `aim_mode`, `fov_factor` |
| `uniform` | `disguise_side` |
| `medkit` | `healing_capacity` |
| `backpack` | `kind`, `max_weight`, `capacity`, `max_item_size`, `unknown_1c` |
| `headgear` | `kind`, `protection` |
| `special` | none |

| Names of | Names |
|---|---|
| `team` | `allied`, `axis`, `all`, `none` |
| `carry_mode` | `fixed`, `smg`, `sidearm`, `rifle`, `lmg`, `launcher`, `equipment` |
| `behaviour` | `melee`, `sidearm`, `smg`, `rifle`, `lmg`, `launcher`, `fixed`, `thrown`, `mine`, `sticky_charge`, `assault`, `medkit`, `binoculars`, `uniform`, `headgear`, `backpack`, `compass_camera`, `wire_cutter`, `respawning`, `mission_explosive`, `key` |
| `attachment` | `none`, `scope`, `silencer` |
| `aim_mode` | `arisaka`, `k98`, `springfield`, `lee_enfield`, `binoculars`, `iron_sights`, `none` |
| `disguise_side` | `allied`, `axis`, `neutral` |
| a backpack's `kind` | `backpack`, `radio`, `aqualung` |
| a headgear's `kind` | `helmet`, `field_cap`, `cap` |

The `unknown_` keys are values whose meaning is not known, by their offset in the original's class. The list the program and the converter
are made from, with every value's place in `items.sav`, is [`src/game/item_fields.inc`](../src/game/item_fields.inc).

**A new item** needs a free number, from 0 to 32767, and its `record`. `items.sav` has only the numbers up to 499: the items after them are in
`items.toml` alone. A page of the equipment menus has room for 255 items; `errors.log` says when there are more. Values that are
not given start at 0 or at the default in `item_fields.inc`:

```toml
[items.1000]
record = "animated"
components = ["firearm", "scope"]
behaviour = "rifle"
model = "w_myrifle"

[items.1000.firearm]
damage = 90.0
```

**An item that is to be gone** has `present = false`.

## holsters.toml

- `[frames]`: the frames of the holster sets. Each has the `slot` whose items it shows and the `joint` of the soldier it hangs on. A slot
  has at most four, shown in the order of their names.
- `[nations.<name>]`: `joints`, other joints for some frames, for all models of the nation.
- `[models]`: the soldiers' models, by file name without `.4ds`. Each has its `nation`, its holster `set` (the model with the frames; none:
  nothing is worn visibly) and its own `joints`.

A new uniform needs one line:

```toml
[models]
EN30 = { nation = "british", set = "en_vyb01" }
```

## materials.toml

```toml
[materials.33]                  # one material, by its number in hdmaterials.def
footprint = "snow"
car_friction = 0.95             # a value of hdmaterials.def
```

A surface has the number of its material in the level's collision data, a frame of a model in its property `matid`. The built-in file has the
materials in their order, each with an English description. The numbers go up to 255.

### OpenHD2's values

| Key | Value | Without it | What it does |
|---|---|---|---|
| `water` | true, false | false | Cars and loose objects sink into it |
| `minefield` | true, false | false | It blows up under soldiers, and in single player under cars |
| `ground_damage` | -1 to 1000 | 0 | What it takes from the health of a soldier on it, for each millisecond. -1 kills |
| `dog_ground_damage` | -1 to 1000 | 0 | The same from a dog |
| `ground_damage_kind` | `environment`, `cold_water`, `swamp` | `environment` | How it hurts. Only `cold_water` also hurts who swims in it |
| `border` | `none`, `stops_shots`, `passes_shots` | `none` | An invisible wall of the level: what it does to shots |
| `fragile` | true, false | false | A grenade's touch destroys what is made of it |
| `always_solid` | true, false | false | A loose object always meets it, also when it is part of somebody or something |
| `body_bounce` | 0 to 1 | 1.0 | How much of its speed a falling body keeps when it meets it |
| `strafe_shots` | true, false | false | Shots of attacking planes land in it |
| `strafe_dust` | true, false | false | Attacking planes raise dust over it |
| `step_dust` | true, false | false | Steps raise dust |
| `footprint` | `none`, `snow`, `sand`, `dirt` | `none` | The footprints on it |
| `pass_effect` | true, false | false | A projectile that passes through it makes its hit sound and effect |
| `tyre_squeal` | true, false | false | Tyres squeal on it |
| `skid_marks` | true, false | false | Tyres leave marks on it |
| `sound_absorption` | three numbers from 0 to 1 | `[0.08, 0.1, 0.12]` | How much of low, middle and high sounds a wall of it swallows, for the reverb of rooms |

These count for every number, also for one that the game's table does not have.

### The values of hdmaterials.def

| Keys | What they are |
|---|---|
| `name` | A note, the game does not read it |
| `absorption` | The power a bullet loses on it. A soldier who is hit takes the power above it |
| `penetration_cost` | The power that passing through takes, or `"impenetrable"` |
| `footstep_sound`, `dog_footstep_sound`, `hit_sound`, `alternate_hit_sound` | Sounds, -1 for none |
| `hit_effect`, `explosion_effect` | Particle effects |
| `decal`, `explosion_decal` | The bullet hole (0 to 8, -1 none) and the scorch mark |
| `car_friction`, `car_bounce`, `car_dust_effect`, `car_skid_effect`, `car_contact_effect` | For vehicles |
| `unknown_38`, `unknown_40`, `unknown_44`, `unknown_48`, `unknown_58`, `unknown_5c`, `car_unknown_e0` to `car_unknown_f0` | Not known, by their offset in the record. The vehicles read the `car_` ones, nothing reads the others |

Every value's place is in [`src/game/material_fields.inc`](../src/game/material_fields.inc).

**A new material** needs a number past the table's end, which is 100 in the game's own, and a `name`. Values that are not given start at the
default in `material_fields.inc`, and so do materials between the table's end and the new one. A material cannot be taken away.

```toml
[materials.110]
name = "Linoleum"
footstep_sound = 10
absorption = 0
penetration_cost = 90
body_bounce = 0.25
```

## Converting an original table

Each table has a script in [`tools/tables`](../tools/tables) (Python 3.11) that translates the unpacked original:

```bash
python tools/tables/convert_items.py items.sav items.toml                    # every value of every item
python tools/tables/convert_items.py items.sav items.toml --base stock.sav   # only what differs from another table
python tools/tables/convert_materials.py hdmaterials.def materials.toml      # every value of every material; --base too
```

- Without `--base` the file has the whole table. With it, it has what a mod changes, compared with the table it was made from.
- The script reads its own result back and compares it with the table before it writes the file.
- The names are read as Windows-1250. `--encoding` sets another code page.
- **What it makes of the game's or a mod's table is their data.** It does not belong into this repository.

## Network games

Every machine computes shots, blows and driving for itself, so the players of a game need the same tables. A client sends a checksum of
each of these when it joins, and the server refuses a player with others and says which:

| Name | Tables | What counts |
|---|---|---|
| items | `Tables\items.sav` and `items.toml` | What changes the play, not names, texts, models, pictures, sounds, effects and holster slots |
| materials | `Tables\hdmaterials.def` and `materials.toml` | What changes the play, not names, sounds, effects, marks, dust and footprints |
| tyres | `Tables\tyres.bin` | The whole file |

- It is the host's to decide: `[Game] CheckTables=0`, **MATCHING MODS ONLY** on the Create Server screen, or the server command `checktables 0`
  lets everybody in. It is on by default.
- The server's console names the players it refused, and the tables.
- It helps players who forgot a mod. It is no protection against cheating: a changed game can send any checksum.
- The 1.12-compatible build neither sends nor checks them, because original clients could not join.

## For programmers

- `src/common/toml_file.h` reads a file into a tree of values, and lays one file over another. Nothing else includes toml++.
- `src/game/data_tables.h` finds and joins a table's layers. A new table is a file in `data/tables`, which the build puts into both programs,
  and a function that checks a layer.
- `src/game/item_table.h` applies the items' files to `items.sav`'s entries, before the item definitions are made of them. The code asks an
  item for `GetDef()->GetRules()`.
- `src/game/material_table.h` does the same with `materials.toml` and `hdmaterials.def`'s records, at the start of each mission. The code asks
  `GetMaterialRules(number)` (`src/game/materials.h`).
- `src/game/table_check.h` has what the checks of the layers have in common.
- `src/game/table_checksums.h` has the checksums. A table that changes what machines compute belongs there.
- `test_item_table` and `test_material_table` (ctest) check all of it without game files. With files, they compare a table with a converted
  one:

```bash
test_item_table items.sav items.toml [stock.sav]
test_material_table hdmaterials.def materials.toml [stock.def]
```

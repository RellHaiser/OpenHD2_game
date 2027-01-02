# Data tables

OpenHD2 reads some of the game's data from TOML files of its own. They hold what the original had fixed in its code, and they can change
every value of the original table they belong to.

| Table | File | Original table | What it holds |
|---|---|---|---|
| Items | [`data/tables/items.toml`](../data/tables/items.toml) | `Tables\items.sav` | How weapons are handled, what mines, helmets and radios do, where items are worn. It can give any value of `items.sav` too |
| Holsters | [`data/tables/holsters.toml`](../data/tables/holsters.toml) | none | The pouches and holsters on every soldier's model |
| Materials | [`data/tables/materials.toml`](../data/tables/materials.toml) | `Tables\hdmaterials.def` | What surfaces do: water, minefields, deadly ground, borders, footprints, dust, the sound of rooms. It can give any value of `hdmaterials.def` too |
| Difficulty | [`data/tables/difficulty.toml`](../data/tables/difficulty.toml) | none | What the four difficulty levels change |
| Missions | [`data/tables/missions.toml`](../data/tables/missions.toml) | none | Cold, face paint, light, dust and how long it goes on at its end, by the mission's folder |
| Campaigns | [`data/tables/campaigns.toml`](../data/tables/campaigns.toml) | `GameData\Gamedata00.gdt`, `Gamedata01.gdt` and `miss_itm.def` | What is special about the missions and operations of the game's campaigns: medals, end screens, missions for one soldier. It can change their folders, texts, films, objectives and equipment too |
| Fire support | [`data/tables/fire_support.toml`](../data/tables/fire_support.toml) | `Tables\airsupport.tbl`, which the game reads but does not have | The air attacks and the artillery that a radio calls |
| Effects | [`data/tables/effects.toml`](../data/tables/effects.toml) | none | Which effects of `Tables\effects.def` the game itself starts, and which are smoke that soldiers cannot see through |
| Particle effects | [`data/tables/particles.toml`](../data/tables/particles.toml) | `Tables\effects.def` | Nothing of its own: it can add effects and change every one |
| Vehicle effects | [`data/tables/car_effects.toml`](../data/tables/car_effects.toml) | `Tables\effects_car.def` | Nothing of its own: the same for the dust, exhaust, smoke and fire of vehicles |
| Cameras | [`data/tables/cameras.toml`](../data/tables/cameras.toml) | `Tables\gamecam.set` | How the camera turns and shakes. It can give any value of `gamecam.set` too |
| Vehicles | [`data/tables/vehicles.toml`](../data/tables/vehicles.toml) | none | What vehicles do to people: run over and crashes. When they and their guns' ammunition come back, the sound of a wheel without its tyre |
| Types of vehicles | [`data/tables/vehicle_types.toml`](../data/tables/vehicle_types.toml) | each mission's `actors.bin` | How each vehicle drives, takes damage and sounds: all values that the game's missions give their vehicles. How its headlights look |
| Tyres | [`data/tables/tyres.toml`](../data/tables/tyres.toml) | `Tables\tyres.bin` | Nothing of its own: it can add types of tyres and change how they hold on each ground |
| Shots | [`data/tables/shots.toml`](../data/tables/shots.toml) | none | How bullets and projectiles fly and ricochet, minefields, how grenades are thrown |
| Attacking planes | [`data/tables/planes.toml`](../data/tables/planes.toml) | none | How the planes of some missions fly and fire at the player's soldiers |
| Soldiers | [`data/tables/soldiers.toml`](../data/tables/soldiers.toml) | none | What hits and falls do, stamina, speeds, how long actions take, the disguise; experience, skills, ranks and medals |
| Soldiers to choose | [`data/tables/roster.toml`](../data/tables/roster.toml) | `Tables\HumanStore.def` | Nothing of its own: it can add soldiers and change their names, faces and skills |
| Kits | [`data/tables/loadouts.toml`](../data/tables/loadouts.toml) | `GameData\presets.def` | Nothing of its own: it can add and change the soldiers' kits |
| Voices | [`data/tables/speech.toml`](../data/tables/speech.toml) | `Tables\speech.set` | Nothing of its own: it can add voices and change what they say |
| Faces | [`data/tables/morphs.toml`](../data/tables/morphs.toml) | `Tables\morph.sav` | Nothing of its own: it can change the faces and hands of the soldiers' models |
| AI | [`data/tables/ai.toml`](../data/tables/ai.toml) | none | How the computer's soldiers see, hear, search, aim and fight, and when they give up; how the dogs do |
| Supply boxes | [`data/tables/supplies.toml`](../data/tables/supplies.toml) | none | The boxes that a plane drops: what they hold, how they fall, their models, animations and sounds |
| Animations | [`data/tables/animations.toml`](../data/tables/animations.toml) | `Tables\anim.sav` and `Tables\dog_anim.sav` | How soldiers and dogs die, how soldiers take hits and reload, what they do while they wait, the soldier in the menus. It can change every slot of the two tables too |
| First-person animations | [`data/tables/fpv_animations.toml`](../data/tables/fpv_animations.toml) | `Tables\FpvAnims.sav` | Nothing of its own: it can give each item its animations in the player's hands |
| Sounds | [`data/tables/sounds.toml`](../data/tables/sounds.toml) | `Tables\IngameSounds.def` | Nothing of its own: it can add sounds and change every one, and has the lengths of the spoken lines |
| Squad | [`data/tables/squad.toml`](../data/tables/squad.toml) | none | How the player's squad sees, chooses weapons, heals, follows, speaks and carries out orders in single player |
| Formations | [`data/tables/formations.toml`](../data/tables/formations.toml) | none | The places of soldiers who walk together, and how far apart the squad's are |
| Multiplayer | [`data/tables/multiplayer.toml`](../data/tables/multiplayer.toml) | none | The rules a network game starts with, and how far its host can change them; rounds, points and ranks; the master server |
| Maps | [`data/tables/maps.toml`](../data/tables/maps.toml) | `mpmaplist.txt` | Nothing of its own: it can add maps for network games, and change what each map allows |
| Music | [`data/tables/music.toml`](../data/tables/music.toml) | none | The tracks of the menus, the debriefing and the credits, how loud music is, and how fast it changes |
| Films | [`data/tables/films.toml`](../data/tables/films.toml) | none | The films before the menu and among the extras, subtitles, the rolling credits |
| Keys | [`data/tables/keys.toml`](../data/tables/keys.toml) | none | The two sets of keys that the options offer |
| Options | [`data/tables/options.toml`](../data/tables/options.toml) | none | The options of a new player |
| Text styles | [`data/tables/text_styles.toml`](../data/tables/text_styles.toml) | none | Font, colour, size and place of the texts in the menus, on the display and in the credits |
| Texts | none: [texts](#texts) | `Text\<language>\*.txt` | A file for each language, `texts\<language>.toml`: it can add texts and change every one |

The files in this repository have only what the original tables have not. They do not have the game's own data: see
[Converting an original table](#converting-an-original-table). The one exception is `vehicle_types.toml`, whose values the original has scattered over its missions.

## Where the values come from

The game reads these sources. A later one goes before an earlier one, value by value:

1. The original table, such as `Tables\items.sav`, or a mod's in its place.
2. The file built into the program, which is the one in `data/tables`.
3. `Tables\OpenHD2\<table>.toml` of each mod in the `Mods` folder, from the lowest to the highest in their order ([Mods](Mods.md)).
4. `Tables\OpenHD2\<table>.toml` in the game's folder. The packages have a copy of the built-in file there.

- **A file needs only what it changes.** Everything else keeps the value from before. A missing file changes nothing.
- **What is the same as in the built-in file is no change.** So the copy in the game's folder does not undo what a mod changes, and a copy with one
  line changed changes that one value. A value is set back by [restoring it](#restoring-a-value).
- **A new item, material, sound, effect, tyre, kit, voice or soldier of two mods with the same number**, or a new map with the same name, is the higher mod's alone; values of both would
  make neither. With [names](#names-for-new-entries) in the place of the numbers this does not happen.
- **Archives that go before the loose files** (`+` or `prefer_archives` in `Mods\load_order.txt`) do so here too.
- **The 1.12-compatible build** reads only the first two. It plays with original clients and servers, which have nothing else.

### Restoring a value

Writing the built-in value into a file does nothing (it is no change), and the values of the original's tables are in no file of ours. To take back what a
lower mod changes, mark it in `restore`, which is laid out like the file itself:

```toml
# Tables\OpenHD2\items.toml
restore.items.20.firearm.attack_delay = true    # one value
restore.items.27 = true                         # all of an entry
restore.items."nwm:sten".weight = true          # another mod's

[items.27]
weight = 4.5                                    # and only this is changed
```

- **It is then as if no lower mod had changed it:** the built-in value counts, or the one of the original table, or that of a mod's whole table in its place. Of a mod's
  new entry nothing is left: `restore.items."nwm:sten" = true` takes the item out.
- **What the file itself sets comes after that**, wherever it stands in the file, and so does what higher mods set. A lower mod's `restore` does nothing to
  a higher mod's values.
- **Lines beginning with `restore.` go to the top of the file**, before the first `[section]`: TOML would count them to that section. Or make it a section, which
  can be anywhere:

  ```toml
  [restore.items.20.firearm]
  attack_delay = true
  ```
- **Whole sections** can be restored too (`restore.items = true`), and a whole file (`restore = true`): of all lower mods nothing is left in this table.
- **In the texts** it is the same: `restore.texts.7001 = true`.
- **The file in the game's folder** can restore what any mod changes.
- **If no lower mod changes it, nothing happens**, as when that mod is not there. The game does not say so, but `hd2mod check` does, to find a mistyped name.

### Names for new entries

What a mod adds needs no number of its own choice. A name does, made of the mod's id and one of your own, with a `:` between:

```toml
# Tables\OpenHD2\items.toml
[items."nwm:sten"]                      # the quotes are needed because of the ":"
record = "animated"
components = ["firearm"]
ammo_item = "nwm:sten_magazine"

[items."nwm:sten".firearm]
shot_sound = "nwm:sten_shot"

# Tables\OpenHD2\sounds.toml
[weapon_shooting."nwm:sten_shot"]
name = "Sten"
files = ["sten_a.wav"]

# Tables\OpenHD2\maps.toml
[every_map.items]
"nwm:sten" = [1, 160]
```

| Of | Defined in | By having | Its number is |
|---|---|---|---|
| Items | `items.toml` | `record` | 4096 to 32767 |
| Sounds: a name can be used in several chapters | `sounds.toml` | `name` | 1024 to 32767 |
| Particle effects | `particles.toml` | `name` | 1000 to 9999 |
| Vehicle effects | `car_effects.toml` | `name` | 1000 to 9999 |
| Materials | `materials.toml` | `name` | 128 to 255 |

- **A name can be wherever a table has the number of one of these**, also in the files of other mods, in the lists of `loadouts.toml` and `campaigns.toml`,
  and in the `campaign.xml` of a [custom campaign](Custom_Campaigns.md) for items. Numbers work as before, and a file can have both.
- **Its form:** small letters, digits, `_`, `-` and `.`, with one `:`. The first part is the `id` in your [`mod.toml`](Mods.md#modtoml), so that no other mod
  has the same name. To change another mod's sten, write `[items."nwm:sten"]` too. If that mod is not there, the change does nothing.
- **Do not change a name later.** The game itself goes by numbers, and so do saved games, missions, models and other players' games. A name's number is
  computed from the name, so it is the same on every machine and stays the same whatever other mods there are.
- **Where a number is needed**, for a mission, a script or the `matid` or `itemid` of a model, `Tables\OpenHD2\names.log` has those of all names. The game writes it when it
  starts with such mods.
- **A name can be given to a number** with `number`. So a mod that had numbers before gets names and its saved games go on, and one of the original's items
  gets a name that is easier to read. In `materials.toml` it is worth having for each new material that a model or a level uses:

  ```toml
  [items."nwm:welrod"]
  number = 612                          # saved games of older versions have this one
  record = "animated"
  ```

- **Two names can come to the same number**, seldom for items and more often for materials, which have only 128. Then the later one by the alphabet has the next free number, and
  it goes back when the other one's mod is gone. `errors.log` says so for items and materials: give one of them another name, or a `number`.
- The types of `vehicle_types.toml` have only names, which can be any. For new ones this form is best, so that no other mod has the same.
- Tyres, kits, voices, soldiers and texts have no names of this kind, only numbers. For an item's own text [none is needed](#an-items-name).

### Mistakes in a file

A value that is wrong is left out, and the rest of the file counts. A file that is not TOML is left out whole. What was left out, with its
file and line, is in `Tables\OpenHD2\errors.log`:

```
Tables\OpenHD2\items.toml, line 12: items.61.holster_slot has to be a whole number from -1 to 13
Tables\OpenHD2\items.toml in MyMod.dta, line 3: items.62.recoil has to be a number from 0 to 100
```

The same log has what is wrong between mods: [What the game says](Mods.md#what-the-game-says).

### Trying out values

In single player the tables can be read again while a mission runs:

1. Change and save the file, in the game's folder or in a [mod that is a folder](Mods.md#a-mod-as-a-folder).
2. Press the key left of the 1, which opens the messages' history with its line for commands (the game stands still meanwhile).
3. Type `reloadtables` and press Enter. The game says that it read the tables, and shows the first mistakes. All are in `errors.log`, which is written anew.

| When it counts | What |
|---|---|
| At once | Nearly everything: the values of items, also of those the soldiers have, how soldiers and the AI behave, damage, difficulty, materials, texts, supplies ... |
| For what begins after it | Sounds, effects, faces, animations in the first person: what plays or can be seen stays as it is. So does what something got when it was made, such as the health of a soldier, or a fire of the mission |
| From the next mission on | The voices of the soldiers that are there, what `missions.toml` says of the light, cold and dust, and `text_styles.toml` |
| When the mission starts again | `vehicle_types.toml`: the vehicles that are there keep what they have, but for their headlights, which change at once. [`spawnvehicle`](#spawning-a-vehicle) makes one with the new values at once |
| When it is shown anew | Names and other texts that are on the display already: take another weapon into the hands and the first one again, for example |
| When the game starts again | `roster.toml`, `maps.toml`, and the slots of the soldiers' and the dogs' animations in `animations.toml` (its other values count at once). Whole new mods and archives |

- **Of an item** a few things need a new start: when it becomes another kind (`record`, `components`), when it is taken away, and another model or picture when the
  old one is loaded. The game then names the item, and takes its other values all the same if its kind stays. New items are there at once.
- **Tyres** stay as they are while the mission runs if their types become others. The game says so.
- **Not in network games**, whose machines need the same tables, nor in the 1.12-compatible build.
- A new file in a mod's folder is found, a file taken away is gone.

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

[carry_modes.smg.squad]         # every item that is carried so: here, how the player's squad fires it
burst = [380, 95]
```

An item's own value goes before its component's, that before its carry mode's, and that before its behaviour's.

### OpenHD2's values

Under `[behaviours.<name>]`, `[carry_modes.<name>]` or `[items.<number>]`:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `holster_slot` | -1 to 13 | see below | Where a soldier wears it: a slot of `holsters.toml`, -1 nowhere |
| `recoil` | 0 to 100 | 1.0 | How far a shot moves the aim |
| `recoil_through_reticle` | 0 to 100 | as `recoil` | The same with a scope that has a reticle |
| `automatic` | true, false | true | The weapon goes on firing while the key is held |
| `fire_modes` | a list of `automatic`, `slow`, `single` | none | What the player's [fire mode key](Features.md#game) goes through; the weapon starts in the first. See below |
| `slow_delay` | 0 to 60000 | 0 | In the mode `slow`: ms between two shots |
| `single_delay` | 0 to 60000 | 0 | In the mode `single`: ms between two shots, however fast the key is pressed |
| `stance` | `any`, `still`, `prone` | `any` | How it is fired: `still` not moving and not lying, `prone` lying and not moving |
| `reach` | 0 to 100 | 1.2 | How far a blow reaches, in metres |
| `backstab_reach` | 0 to 100 | 0.5 | The same for the stab in the back, with `KnifeTakedown=0` |
| `takedown` | true, false | true | An item of the behaviour `melee`: the takedown from behind (`KnifeTakedown`) is done with it. The empty hands have false |

A fire mode only holds a weapon back. A delay shorter than the weapon's `attack_delay` changes nothing, and a weapon with `automatic = false` fires
once for each press in every mode. The computer's soldiers and mounted guns do not use the modes, and the machines of a network game do not compare
these three keys. An example: `fire_modes = ["automatic", "single"]` and `single_delay = 200`.

A `case_model` file has two meshes, `shellFPV` for first person and `shell3rd` for third person, in their real size; one of them is enough. Where the
file is missing, the weapon throws the game's one case as before. A gun that fires projectiles (the 2 cm flak guns) throws a case only when it has
such a file. The names for the original's ammunition are built in, and the models come with a mod: [Cartridge_Case_Models.md](Cartridge_Case_Models.md).

Without a `holster_slot`, ammunition is worn by its `pouch` (0 in slot 2, 1 in slot 3), other items up to number 238 in slot 5, and the items
after that nowhere. That is the original's rule.

Under `[items.<number>]` alone:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `compass` | true, false | false | It is a compass |
| `camera` | true, false | false | It is a photo camera |
| `equip_in_hands` | true, false | true | The equipment screen puts it into the soldier's hands |
| `fallback_model` | a model file's name | none; ammunition: `w_ammo` | The model where the file of `model` is missing |
| `case_model` | a model file's name | its ammunition's; without one the game's own case | The empty case that a weapon throws out. Given at the ammunition, or at a weapon that has another one |
| `reload_animation` | `reload_1`, `reload_2`, `reload_3` | by its magazine | How the arms reload it: `[reloads]` in [animations.toml](#animationstoml) says which by the magazine |

A model is the mesh with the name of its file. Headgear and ammunition whose file has none of that name get the file's first mesh.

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

**How the computer's soldiers fight** with a weapon in their hands is under `[behaviours.<name>.enemy]` for the enemies and
`[behaviours.<name>.squad]` for the player's squad. `[carry_modes.<name>.enemy]` or `.squad` and `[items.<number>.enemy]` or `.squad` can
have the same. Distances are in metres, from 0 to 10000, times in milliseconds:

| Whose | Key | Value | Without it | What it does |
|---|---|---|---|---|
| `enemy` | `fight_range` | two distances | `[0, 2]` | Nearer than the first he falls back, farther than the second he comes closer |
| `enemy` | `fire_range` | two distances | `[0, 0]` | He fires only at targets between the two |
| `enemy` | `fires_walking` | true, false | false | Also while he walks |
| `enemy` | `lies_down` | true, false | true | He may lie down to fire |
| `squad` | `attack_range` | a distance | 25 | How near the order to attack takes him |
| `squad` | `stop_time`, `walk_time` | two times | `[1500, 2500]` | On the way he halts to fire and walks on, each for a time between the two |
| `squad` | `crouches` | true, false | true | He may crouch to fire |
| `squad` | `lies_down` | true, false | true | He lies down to fire a weapon with the `stance` `prone` |
| both | `burst`, `pause` | two times | as his orders say | How long he fires, and how long he pauses then: near and far |
| both | `burst_range`, `pause_range` | two distances | `[5, 50]` | What near and far are for `burst` and `pause`. In between the time changes evenly with the square of the distance |

**The aimed weapon's tilt** (`SightsTilt`) needs a weapon's `front_sight`: without one it does not tilt. To find it for a mod's weapon, turn
the option on, aim, and look at the tip of the front sight while the weapon tilts. It has to keep still. If it rises, the value is too small,
and if it drops, too large. The original's weapons have 0.49 to 0.97. Where a mod has another weapon at one of their numbers, that weapon needs a
value of its own, or 0.

### The values of items.sav

An item has `record`, its kind of entry, `components`, at most two, and these values. A number with a name can be given as either.

| Where | Keys |
|---|---|
| Every item | `name` (a note, the game does not read it), `text` (its [name](#an-items-name)), `model`, `fpv_model`, `image`, `weight`, `size`, `team`, `category`, `shell_sound`, `armed_sound`, `pouch` |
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
| `behaviour` | `melee`, `unknown_1`, `sidearm`, `smg`, `rifle`, `lmg`, `launcher`, `unknown_7`, `fixed`, `thrown`, `mine`, `sticky_charge`, `assault`, `medkit`, `binoculars`, `uniform`, `headgear`, `backpack`, `compass_camera`, `wire_cutter`, `respawning`, `mission_explosive`, `key` |
| `attachment` | `none`, `scope`, `silencer` |
| `aim_mode` | `arisaka`, `k98`, `springfield`, `lee_enfield`, `binoculars`, `iron_sights`, `none` |
| `disguise_side` | `allied`, `axis`, `neutral` |
| a backpack's `kind` | `backpack`, `radio`, `aqualung` |
| a headgear's `kind` | `helmet`, `field_cap`, `cap` |

`attack_delay` is the time between two shots, in ms. The game's own weapons all have multiples of 100, and those are fired on the game's
100 ms ticks, as in the original. **A firearm or launcher with any other value fires between the ticks**, as often as its delay says: 75 is
800 rounds a minute, 50 is 1200, 133 is 450. In the original these fire at the next whole 100 ms (75 as 100, 133 as 200), and in a network game its
server refuses most of their shots while the trigger is held ([more](HD2_1.12_Improved_Fixes.md#rates-of-fire-between-the-ticks)). Three things to know
when you set a high rate:

- At most four shots of a weapon leave in one frame. Only a delay below 25 ms, or a very low frame rate, gets there.
- A weapon plays two shot sounds at a time at the most, and a new shot cuts off the older one: use a short sound.
- Damage and recoil are per shot. Both go up with the rate, for the computer's soldiers too, whose bursts have a length in time.

The `unknown_` keys are values whose meaning is not known, by their offset in the original's class. The list the program and the converter
are made from, with every value's place in `items.sav`, is [`src/game/item_fields.inc`](../src/game/item_fields.inc).

#### An item's name

`text` is the number of the name in the text files, as in `items.sav`, or the name itself:

```toml
[items.1000]
text = "Welrod"

[items.1001]
text = { english = "Walther P38 with silencer", german = "Walther P38 mit Schalldämpfer" }
```

- **A name needs no number**, so it cannot clash with another mod's texts.
- With names by language, a language that is not there shows the English name. The languages are called as the folders in `Text`, in small letters.
- Two mods can each give the same item names in other languages: the game has both. A number and a name go before each other as other values do.
- The dedicated server and the players do not need the same names: they do not count in [network games](#network-games).

**A new item** needs a [name](#names-for-new-entries) such as `"my_mod:rifle"` or a free number, from 0 to 32767, and its `record`. `items.sav` has only the numbers up to 499: the items after them are in
`items.toml` alone. A page of the equipment menus has room for 255 items; `errors.log` says when there are more. Values that are
not given start at 0 or at the default in `item_fields.inc`:

```toml
[items."my_mod:rifle"]
record = "animated"
components = ["firearm", "scope"]
behaviour = "rifle"
model = "w_myrifle"
text = "My rifle"

[items."my_mod:rifle".firearm]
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

**A new material** needs a number past the table's end, which is 100 in the game's own, or a [name](#names-for-new-entries) with one, and a `name`. Values that are not given start at the
default in `material_fields.inc`, and so do materials between the table's end and the new one. A material cannot be taken away.

```toml
[materials.110]
name = "Linoleum"
footstep_sound = 10
absorption = 0
penetration_cost = 90
body_bounce = 0.25
```

## difficulty.toml

`[levels.1]` is the easiest level, `[levels.4]` the hardest. Cooperative games have the server's level, other network games the third.

| Key | Value | Without it | What it does |
|---|---|---|---|
| `enemy_health` | 0.01 to 100 | 1.0 | An enemy's health, times this |
| `enemy_morale` | 0 to 100 | 1.0 | His morale, times this |
| `enemy_skills` | 0 to 100 | 1.0 | His shooting, stealth and other skills, times this |
| `enemy_experts` | true, false | false | All of his skills are 100 |
| `enemy_spread` | 0 to 100 | 1.0 | How far his shots scatter, times this |
| `damage_taken` | 0 to 100 | 1.0 | A bullet's damage to the player and the squad, times this |
| `damage_dealt` | 0 to 100 | 1.0 | A bullet's damage from the player to others, times this |
| `helmet_headshots` | true, false | true | A bullet that goes through a player's helmet does the damage of one into the head |
| `radar` | true, false | true | The compass shows the soldiers near |

These count in single player alone:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `recoil` | 0 to 100 | 1.0 | The recoil of the player's weapon, times this |
| `vehicle_damage` | 0 to 100 | 1.0 | The damage of the player's rocket or grenade that hits a vehicle, times this |
| `steady_view` | true, false | false | A hit moves the player's view little |
| `saves` | -1 to 1000 | -1 | How often a mission can be saved: 0 never, -1 always |
| `healing` | true, false | true | The squad is healed where a mission's script does it |
| `cheats` | true, false | true | The console's cheats work |

## missions.toml

```toml
[missions."Arcti*"]             # every folder of Missions whose name begins with Arcti
cold = true

[missions.Africa4]              # this one alone
wheel_effects = false
```

Capital and small letters are the same. Of several names that a folder fits, the longer one counts, and its whole name before all others, value
by value. A custom campaign's file can say `cold` and `camouflage` of its missions, which goes before this one.

| Key | Value | Without it | What it does |
|---|---|---|---|
| `cold` | true, false | false | The soldiers' breath is seen |
| `camouflage` | 0 to 2 | 0 | The paint on the faces of the player's soldiers: 0 none, or one of two kinds |
| `soldier_light` | 0 to 1 | 0 | How far soldiers in the dark are lit up, for levels with snow |
| `footprint_light` | 0 to 1 | 1.0 | The brightest a footprint gets |
| `wheel_effects` | true, false | true | Wheels raise dust. In network games they always do |
| `end_wait` | 0 to 600000 | 4000 | Single player: how long the mission goes on after it is won or lost, in ms |

## campaigns.toml

`[campaigns.0]` is the campaign of `GameData\Gamedata00.gdt`, `[campaigns.1]` that of `Gamedata01.gdt`, Sabre Squadron's. Missions and
operations go by their place in it, the first is 0. The campaigns after these two, also those in a folder of `Campaigns`, are not in this file:
[Custom_Campaigns.md](Custom_Campaigns.md) says what theirs can have.

Under `[campaigns.<number>.missions.<number>]`:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `solo` | true, false | false | One soldier goes |
| `saves` | true, false | true | It can be saved |
| `medals` | true, false | true | It brings medals |
| `single_mission` | true, false | true | It is in the list of the missions to play on their own |
| `equipment_screen` | true, false | true | The soldiers are equipped when it is played on its own |

Under `[campaigns.<number>.operations.<number>]`:

| Key | Value | Without it | What it does |
|---|---|---|---|
| `selection_screen` | true, false | false | The squad is chosen on the selection screen |
| `medal_soldiers` | places in `Tables\HumanStore.def`, from 0 | none | These soldiers have the Defence Medal when it begins |
| `medals` | medals | none | Who survives a mission of it gets the first of these that he does not have yet |
| `without_medals` | medals | none | Nobody gets these in it, whatever he has done |
| `end_screen` | a model's name | none | The screen after its last mission |
| `end_text` | a number in the text files | none | The text on it |

An operation after the eighth without an `end_screen` has the tutorial's, as in the original.

**It can also change what `Gamedata00.gdt`, `Gamedata01.gdt` and `GameData\miss_itm.def` say** of their missions. The built-in file changes nothing there:

```toml
[campaigns.0.missions.2]
folder = "Arctic2_new"

[campaigns.0.missions.2.items]
600 = [2, 40]                   # two, and 40 rounds for them
28 = false                      # none any more
```

Under `[campaigns.<number>.missions.<number>]`:

| Key | Value | What it does |
|---|---|---|
| `folder` | a name | The mission's folder in `Missions` |
| `image` | a file's name | Its picture in the menus |
| `briefing`, `movie` | a file's name, `""` for none | The film before the equipment screen, and the one right before the mission |
| `name_text`, `title_text`, `loading_text` | texts' numbers | Its name, and the two texts while it loads |
| `objectives` | a list of texts' numbers | In the order in which the mission's scripts count them |
| `bonus_objectives` | a list | Which of them are extra ones, by their places in that list; the first is 0 |
| `tutorial` | `true` or `false` | |
| `items` | by the items' numbers | The equipment screen's store: how many there are, as `5`, or that and how much ammunition, as `[5, 25]`; `false` is none. In a mission that goes on from the one before, the campaign's store has what the squad brought back, and these count only when it is played on its own |
| `required` | by the items' numbers | What the squad has to take along, as `229 = 1`; `false` is nothing |
| `kits` | a list of up to 10 `[kit, head gear, uniform]` | The automatic equipping, for one soldier each: a number of [loadouts.toml](#loadoutstoml) and two items, `-1` for none |

Under `[campaigns.<number>.operations.<number>]` there are `name_text` and `intro`, the film before it; under `[campaigns.<number>]` there is `outro`, the
film after all. **More missions, or other screens between them,** are for a campaign of its own: [Custom_Campaigns.md](Custom_Campaigns.md).

The medals, and what brings them where an operation does not. The points are the experience of one mission:

| Number | Medal | For |
|---|---|---|
| 0 | Distinguished Service Order | 10000 points |
| 1 | Distinguished Conduct Medal | 9000 points |
| 2 | Military Medal | 11000 points |
| 3 | General Service Medal, Africa | An operation alone, and with it a rank: the fewer missions, the higher |
| 4 | General Service Medal | Missions and rank |
| 5 | War Medal | Missions and rank |
| 6 | Defence Medal | `medal_soldiers` alone |
| 7 | Military Cross | 12000 points |
| 8 | Victoria Cross | 15000 points, one living and one dead soldier at a time |
| 9 | France and Germany Star | An operation alone |
| 10 | Africa Star | An operation alone |
| 11 | Burma Star | An operation alone |

## fire_support.toml

`[air_attack]` and `[artillery]` have the two kinds of support, `[planes.default]` the planes and `[planes.0]` to `[planes.15]` what is different
about one of the 16 kinds. The level says which kind a team has; in single player 0 are the Axis' and 1 the Allies'. A mod's
`Tables\airsupport.tbl` goes before `[planes.default]`, and `[planes.<number>]` before that.

| Where | Key | Value | What it is |
|---|---|---|---|
| `air_attack` | `height` | 1 to 400 | How far above the target the planes fly, in metres |
| `air_attack` | `arrival` | 1000 to 19000 | How long until they are over the target, in milliseconds |
| `air_attack` | `aftermath` | 0 to 60000 | How long from then until the team can call the next attack |
| `planes` | `model` | a model's name | Their model |
| `planes` | `speed` | 1 to 1000 | In metres a second |
| `planes` | `sound` | 0 to 10000 | Their engine: its group in the sound table's chapter of vehicles |
| `planes` | `bombs` | 0 to 100 | How many blasts are seen for each plane |
| `planes` | `damage` | 0 to 1000000 | Of the one explosion that counts |
| `planes` | `range` | 0 to 1000 | Its range in metres. The blasts are seen within it |
| `artillery` | `height` | 1 to 500 | The height in the level that the shells fall from |
| `artillery` | `arrival` | 0 to 19000 | How long until the first one hits, in milliseconds |
| `artillery` | `aftermath` | 0 to 60000 | How long from then until the team can call the next strike |
| `artillery` | `shells` | 1 to 200 | How many |
| `artillery` | `gap` | 1 to 10000 | A shell follows the one before it after less than this, in milliseconds |
| `artillery` | `spread` | 0 to 1000 | How far to each side of the target all but the first one hit, in metres |
| `artillery` | `damage` | 0 to 1000000 | Of each explosion |
| `artillery` | `first_range`, `range` | 0 to 1000 | The range of the first one's explosion and of the others', in metres |

The last shell has to hit within 20 seconds after the call. With an `arrival` and a `gap` that are too long for all `shells`, fewer fall, and
`errors.log` says how many.

## effects.toml

`[effects]` has the effects that the game starts by itself, by their place in `Tables\effects.def`, the first is 0, and -1 for none. The built-in
file says what each is. `explosions` are three of which one is taken by chance, `while_paused` any number that go on while the game is
paused. The effects of weapons are in `items.toml`, those of surfaces in `materials.toml`.

### Smoke that cannot be seen through

The computer's soldiers and dogs see through every effect, as in the original. An effect with a table `[smoke.<number>]`, from 0 to 9999, blocks
their sight, and shots still pass. The built-in file has none, so nothing changes without a mod.

| Key | Value | Without it | What it is |
|---|---|---|---|
| `radius` | 0.1 to 200 | 5 | For the soldiers the smoke is a ball of this radius, in metres |
| `height` | -200 to 200 | 0 | How far the ball's centre is above the place of the effect, in metres |
| `grow` | 0 to 3600000 | 3000 | How long it takes to grow to that radius, in milliseconds |
| `hold` | -1 to 3600000 | 20000 | How long it stays so, in milliseconds. -1: until the script that started it ends it |
| `fade` | 0 to 3600000 | 5000 | How long it then takes to fade, in milliseconds |
| `see_through` | 0.1 to 200 | 2 | How far one sees in it before it fades, in metres. Several balls in the way add up |

A smoke grenade, with an effect that a mod added to `effects.def`, takes two files:

```toml
# Tables\OpenHD2\effects.toml
[smoke.110]
radius = 6.0
height = 1.5
hold = 30000

# Tables\OpenHD2\items.toml: item 600, a grenade of the mod, has the effect and hurts nobody
[items.600.projectile]
explosion_effect = 110
explosion_damage = 0.0
```

- **What starts it:** a grenade or another projectile whose `explosion_effect` it is, and the script commands `FRM_CreateParticle` and
  `FRM_CreateIndexedParticle`. `FRM_FinishIndexedParticle` lets the smoke fade, `FRM_DestroyIndexedParticle` takes it away at once. Mines, explosive
  charges, surfaces, vehicles and what the game starts by itself have no smoke, whatever their effect.
- **What the players see is the effect alone.** Choose the values so that the ball is where the effect looks thick.
- **Who is behind it** is lost from sight whole, within about a second of the smoke being between the two. It works both ways: the player's squad does
  not see through it either, nor does the compass show whom only somebody behind it could see. Everybody hears as before.
- **In network games** the server's file counts for the soldiers, on a dedicated server too. A player's own file is only for his compass. The players
  see only effects that they are told of: those of grenades and of `FRM_CreateParticle`. An effect of `FRM_CreateIndexedParticle` is not sent to them, so it
  blocks sight without being seen there.
- **Saved games** keep the smoke. Older versions of the game read them without it.
- The 1.12-compatible build reads only the built-in file, so it has no such smoke.

## particles.toml

The original's table is `Tables\effects.def`, the particle effects: explosions, smoke, fire, splashes, blood. The built-in file changes nothing in it.
`explosion_effect` in `items.toml`, [effects.toml](#effectstoml), the materials and the missions call an effect by its number. An effect has kinds of
particles, and each kind has phases, which its particles go through one after the other:

```toml
[effects.400]
name = "My smoke"               # a new one has to have it
like = 12
texture = "mysmoke.tga"

[effects.400.kinds.0]
rate = 40

[effects.400.kinds.0.phases.0]
duration = 2000
end_size = 3.0

[effects.400.kinds.1]
present = false                 # without this kind
```

**New ones** have a number that the original's table does not use, or a [name](#names-for-new-entries) in its place, and a `name`; with `like = 12` they have from number 12 what they do not say.
Numbers between that nobody uses are empty. A `name` other than the one of that number has puts a new one in its place, and nothing of the old one stays.

Of an effect:

| Key | Value | What it does |
|---|---|---|
| `texture` | a file's name | |
| `blend` | `"opaque"`, `"normal"`, `"add"`, `"custom"` | How it is laid over what is behind it. `"add"` is for fire and light; `"custom"` takes `source_blend` and `target_blend`, Direct3D 8's numbers of the factors |
| `lit` | `true` or `false` | The mission's light falls on it |

Of a kind, under `kinds.<number>`. What has a `..._spread` is that, and by chance up to so much more or less:

| Key | Value | What it does |
|---|---|---|
| `burst`, `burst_more` | numbers | So many particles at once when it starts, and by chance up to so many more |
| `rate` | a number | Then so many a second |
| `fade_start`, `fade_rate` | ms, a number | From then on the rate falls by so many each second |
| `repeat`, `delay` | a number, ms | How often it begins again, -1 for ever, and how long it waits before |
| `position`, `position_spread` | `[x, y, z]`, m | Where they start |
| `size`, `size_spread` | m | How large they start |
| `speed`, `speed_spread` | m/s | |
| `opacity`, `opacity_spread` | 0 to 1 | |
| `angle`, `angle_spread` | degrees | How far a particle is turned |
| `world_space` | `true` or `false` | They stay behind when what they come from moves on |
| `frames` | a list of `[left, top, right, bottom]` | The pictures in the texture, each 0 to 1. A new kind has the whole texture |
| `frame_time`, `loop_frame` | ms, a number | How long each picture is seen, and the one that follows the last |

Of a phase, under `kinds.<number>.phases.<number>`:

| Key | Value | What it does |
|---|---|---|
| `duration`, `duration_spread` | ms | |
| `direction`, `direction_spread` | `[x, y, z]` | Where they fly |
| `acceleration`, `acceleration_spread` | m/s each second | |
| `gravity` | a number | How fast they turn downwards |
| `end_size`, `end_size_spread` | m | How large they are at its end |
| `color`, `color_spread` | `[red, green, blue]`, 0 to 1 | |
| `end_opacity`, `end_opacity_spread` | 0 to 1 | |
| `spin`, `spin_spread` | degrees a second | |

`range`, `unknown_1c`, `unknown_30`, `unknown_70` and `unknown_74` are in the original's table too; the game does not use them.

## car_effects.toml

The original's table is `Tables\effects_car.def`, the dust, exhaust, smoke and fire of vehicles. The built-in file changes nothing in it. The vehicles and
`car_effect` in [materials.toml](#materialstoml) call an effect by its number.

```toml
[effects.26]
name = "My exhaust"             # a new one has to have it. The table itself has no names
like = 3
interval = 80
```

| Key | Value | What it does |
|---|---|---|
| `texture`, `alpha_texture` | files' names of up to 31 characters | The second one is for how far one can see through it, `""` for none |
| `blend` | `"opaque"`, `"normal"`, `"add"` | How it is laid over what is behind it |
| `sorted` | `true` or `false` | Far particles are drawn before near ones |
| `start_color`, `end_color` | `[red, green, blue]`, 0 to 1 | A wheel's dust takes them from the ground |
| `picture` | `[left, top, right, bottom]`, 0 to 1 | The part of the texture |
| `interval`, `interval_more` | ms | The time between two particles, and by chance up to so much more |
| `life`, `life_more` | ms | How long one is there |
| `start_size`, `growth_least`, `growth_most` | m, m/s | How large one begins and how fast it grows |
| `opacity`, `fade_in`, `fade_out` | 0 to 1 | At the most; the part of its life in which it comes, and from which on it goes |
| `start_velocity`, `end_velocity` | `[x, y, z]`, m/s | |
| `position_spread`, `direction_spread` | numbers | How far they are scattered |
| `turn_interval`, `turn_interval_more`, `turn_spread` | ms, ms, a number | How often and how far they change their way |
| `spin_least`, `spin_most` | degrees a second | |

`unknown_9c`, `unknown_d0` and `unknown_d8` are in the original's table too; the game does not use them.

## cameras.toml

`[camera]` has how the camera turns and shakes; the built-in file says what each value is. `[views.0]` to `[views.10]` change the views of
`gamecam.set`:

| Key | Value | What it is |
|---|---|---|
| `distance` | -1000 to 1000 | How far the camera is behind its target, in metres |
| `radius` | 0 to 1000 | How far it stays off walls and water |
| `flags` | a sum | 1 it keeps its direction (with 8), 2 the mouse pitches it with a soldier of the squad selected too, 8 its direction is its own, 128 it stays off walls |
| `max_pitch`, `min_pitch` | -4 to 4 | The highest and the lowest view, in radians |
| `speed` | 0 to 1000 | How fast the distance changes, in metres a second |
| `unknown_04`, `unknown_08` | -1000 to 1000 | Not known, by their offset in the record |

## vehicles.toml

What all vehicles have in common; the built-in file says what each value is. How each vehicle drives is in
[`vehicle_types.toml`](#vehicle_typestoml). One that is destroyed kills those in it and hurts nobody near it: that is so in the original too.

| Table | What it holds |
|---|---|
| `[run_over]` | From what speed a vehicle kills whom it hits, and the damage where another player drives |
| `[crash]` | What a crash does to those in it, on its wheels and on its roof |
| `[hits]` | What a hit does to doors, lamps and windows, and where a tyre is hit |
| `[charge]` | How long an explosive charge on one takes until it goes off |
| `[parts]` | What the parts weigh that fall off |
| `[rules]` | When a destroyed one is back in network games, the fuel, what a person weighs, how upright it has to be |
| `[guns]` | Network games: when the guns on vehicles, and those on their own, get ammunition again |
| `[rim_sound]` | The sound of a wheel whose tyre is gone |

## vehicle_types.toml

How each vehicle drives, what damage does to it, and how it sounds. The original has these values in its missions: every vehicle in a mission has a
set of its own, and one model has other values in one mission than in another. The built-in file has all of them, 54 types with names such as
`tiger` and `opel_blitz_3`, says above each which models and missions have it, and in `[defaults]` what every value is.

The game knows a mission's vehicle by its values: they are exactly those of one of the types. It then takes that type from the table. So the game's own
missions are as before, and a changed type changes every vehicle that has it.

```toml
[types.tiger]                           # one value of a type, for all vehicles that have it
engine.power = 700

[types."my_mod:fast_tiger"]             # a type of its own
like = "tiger"                          # it has all else from this one
sounds = "my_mod:loud"
steering = { angle = 80, rate = [60, 90] }
axles.spring = [900, 800]               # the first axle, and all others

[sounds."my_mod:loud"]
like = "tiger"
range = [10, 200]
```

There are three ways to change what vehicles have:

| For | Write |
|---|---|
| All vehicles of a type | the values, in `[types.<type>]` |
| All vehicles of a model, in every mission | `type = "<type>"` and `everywhere = true`, in `[models.<model>]`, the model's file without `.4ds` |
| One vehicle of one mission | `type = "<type>"`, in `[missions.<folder>.<name>]`, its name in the mission. It goes before the two others |

- **`[types]`, `[damage]` and `[sounds]`** are three lists. A type names its `damage` and its `sounds`, and several types share one. Each entry can be `like`
  another one of its list. What neither says is in `[defaults.types]`, `[defaults.damage]` or `[defaults.sounds]`. So a change of `tiger` counts for the types that are
  like it too, but where they have values of their own.
- **`type` of a model without `everywhere`** is for vehicles that no mission has placed: those of [`spawnvehicle`](#spawning-a-vehicle).
- **A mission that somebody made** can have a vehicle with other values than all types. It keeps them, if neither its model nor the vehicle itself gets a type here. The
  same goes for the six vehicles of Ardennes 1 in Objectives, whose values are of an older kind that the game cannot read.
- **Lists by axle or gear** can be one number for all. A shorter list goes on with its last number. `gears.forward` has as many numbers as the vehicle has gears.
- **Values that do not go together**, such as an idling speed above the highest one, are put right and said in `errors.log`.
- **What is not there:** some values in the missions do nothing in the game, such as a second set of sounds. They stay as the mission has them.

### Headlights

A fourth list, `[headlights]`, has the colour, power and size of what the [headlights](Features.md) are made of. The original has one look for all vehicles in
its code, which is `standard` here:

```toml
[headlights."my_mod:yellow"]
beam = { color = [1, 0.8, 0.3], power = 0.8, reach = 60, width = 30 }   # the pattern on the ground and on walls
light = { color = [1, 0.8, 0.3], power = 1 }                            # what falls on soldiers, vehicles and objects
glow.color = [1, 0.8, 0.3]                                              # the lamp itself

[types.jeep]
headlights = "my_mod:yellow"            # for this type

[headlights.standard]
beam.power = 0.7                        # for all that have no others
```

- **A colour** is red, green and blue, from 0 to 1. The beam is a picture that the vehicle's model names, shown in the colour. If the picture has a colour itself,
  the two are multiplied.
- **The beam's `power`** goes up to 1, twice that of `standard`. It fades up to its `reach`. `width` and `height` are those at its end.
- **The light's `power`** can be more, but then what is near looks brighter than by day. With the colour of `standard` that begins at 1.3, with white at 1. One lamp of
  two gives half of it.
- **Tried out quickly:** `reloadtables` changes the headlights of all vehicles at once, those that are on too.
- **In network games** each player sees what his own files say, and nobody is refused for it. A new type is another matter, since it is part of the rules: give the
  headlights to the type that the vehicle has.
- The computer's soldiers do not see them, whatever they are like.

### Spawning a vehicle

In single player the console puts a vehicle into the mission, to try out a type, a model or a mission. Press the key left of the 1, and type:

```
spawnvehicle                            the models that the table knows
spawnvehicle tiger                      La_Tiger.4ds, with the type that [models.la_tiger] has
spawnvehicle jeepsas my_mod:fast_jeep   with another type
```

- **It stands in front of the soldier you play**, or beside or behind where there is no room, and looks the same way. Where there is none within some 10 metres,
  the game says so.
- **Any vehicle's model** will do, a mod's too: its file in `Models` without `.4ds`, and `La_` can be left out. Give one that the table does not know a type, in
  the line or in `[models.<model>]`. Else it has the engine's own values, those of no real vehicle.
- **From then on it is like the mission's own:** you and your squad can get in, and it can be damaged and destroyed. The mission's scripts know nothing of it.
- **Saved games** have the vehicles you spawned. If the model of one is missing when you load, because a mod is gone, the game says so and the mission starts again.
  Older versions of OpenHD2 cannot load such a game properly. All others are as before.
- **When you restart the mission they are gone.** With changed values it takes a new vehicle to see them: `reloadtables`, then `spawnvehicle` again.
- It is a cheat like `giveitem`, so not where the difficulty has them off (`cheats` in [difficulty.toml](#difficultytoml)). There can be 32 at once.
- **Not in network games**, nor in the 1.12-compatible build.

## tyres.toml

The original's table is `Tables\tyres.bin`: how the wheels hold on each ground. The built-in file changes nothing in it. A type of tyre has a number of its
own there (the file's types have 42, 18468 and others, not 0, 1, 2), by which the vehicles' axles call it.

```toml
[types.100]
name = "My tyre"                # a new one has to have it
like = 42

[types.100.every_surface]       # on all grounds that the type has
grip_along = 1.4

[types.100.surfaces.21]         # on the material 21 alone, which goes before that
grip_along = 0.7
```

| Key | Value | What it does |
|---|---|---|
| `grip_along`, `grip_across` | numbers | How much it holds for each unit of its load, driving and braking, and in a bend |
| `most_grip` | kN | It holds no more than that, whatever its load |
| `peak_slip`, `full_slip` | degrees | It holds best at the first, and slides from the second on, which has to be larger |
| `slide_grip` | 0 to 1 | What is left of it when it slides |
| `tilt_grip` | 0 to 1 | What is left of it when the wheel lies flat |
| `rolling` | a number | What it takes to roll it |
| `rim_most_grip`, `rim_grip_along`, `rim_grip_across`, `rim_rolling` | the same | Of the wheel that has lost its tyre |

A material that a type has not is new there, and like the type's first one where the file does not say otherwise.

## shots.toml

What all shots have in common; the built-in file says what each value is.

| Table | What it holds |
|---|---|
| `[flight]` | How fast bullets and projectiles fall, how far they go, and from how near one is heard to pass |
| `[ricochet]` | When a bullet flies off again, where to, and what is left of it |
| `[explosions]` | How much of its damage a projectile's explosion has, by what it hits |
| `[minefields]`, `[mines]` | What a minefield does, and how long a mine takes until it can go off |
| `[throwing]` | How long a throw is charged, how far it goes by stance, when the hands are free again |
| `[recoil]` | The recoil through the sights |

- A weapon's own values are in `items.toml`: its damage, speed, recoil and spread. What bullets go through, and what they lose in it, is in
  `materials.toml`.
- `flight.gravity` is not that of thrown grenades: they fall as every other thing does.
- `explosions` are of the damage at the explosion's middle. The computer's soldiers do not know a changed gravity or range: they aim as before.

## planes.toml

The planes that attack in some missions; the built-in file says what each value is. Those that a radio calls are in `fire_support.toml`.

| Table | What it holds |
|---|---|
| `[plane]` | Its health and the damage of its shots, unless the mission says otherwise, and from how far the squad fires at it |
| `[flight]` | How fast and how high it flies, how it turns, and how far it goes before it comes back |
| `[guns]` | How often, from how far and how well it fires |
| `[look]` | What is seen and heard of it |

In network games a plane flies at most 110 metres a second, and is not seen beyond 1000 metres outside the level: what machines send each
other has no room for more.

## supplies.toml

The supply boxes of the original's missions, single player's and network games'. `[box]` has what a box holds and takes, for one about which the
mission says nothing, `[drop]` and `[plane]` how it comes, `[look]` its models and animations, `[sounds]` the groups of its sounds in the
first chapter of the sound table.

## soldiers.toml

What every soldier can do. The built-in file says what each value is; times are in milliseconds, distances in metres.

| Table | What it holds |
|---|---|
| `[hits]` | The damage by where a hit lands, the hits in the legs that make one limp, how often a hit knocks a gun away |
| `[falls]`, `[breath]` | How far one falls unhurt, on land and into water, and how long one can dive |
| `[stamina]` | What each pace costs or gives back |
| `[actions]` | How long it takes to pick a lock, lay a mine, heal, tie somebody up ... |
| `[disguise]` | What an enemy's uniform is worth after a shot or another deed, and how it recovers |
| `[speeds.<way>]` | How fast a soldier moves: `forward`, `back`, `left`, `right`, `forward_left`, `forward_right`, `back_left`, `back_right`, `jump`, `jump_up`, `jump_crouched`, `swim`, `dive` |
| `[landings]`, `[climbs]` | After how deep a fall which landing is seen, and how high obstacles each way of climbing is for |
| `[experience]` | Single player: the points for what a soldier does |
| `[training]` | Single player: what the skills gain, and the most in one mission |
| `[ranks]`, `[medals]` | Single player's campaigns: the experience for each rank, and what brings a medal |

```toml
[hits]
head = 4                        # instead of 5 times the damage

[speeds.forward]                # slow, walk, run, limping, as a guard, sprint
standing = [0.63, 1.3, 3, 0.781, 0.457, 4.5]
```

- A way has six speeds for each of `standing`, `crouching` and `lying`. The game plays the animations 1.4 times as fast as they were made,
  and the soldiers move that much faster than these numbers say.
- What a hit on a helmet does is in `items.toml`, what the difficulty changes in `difficulty.toml`, and the medals of the operations in
  `campaigns.toml`. A soldier's own health and skills are in the mission or in `Tables\HumanStore.def`.

## roster.toml

The original's table is `Tables\HumanStore.def`: the soldiers to choose from in the campaigns. The built-in file changes nothing in it.

```toml
[soldiers.2]                    # by their place in the table, the first is 0
first_name = "John"
shooting = 90
```

| Key | Value | What it is |
|---|---|---|
| `first_name`, `last_name`, `nickname` | texts | A new soldier has to have a `last_name` |
| `face` | a picture's name | The face on the model and in the menus |
| `like` | a soldier's number | A new soldier has from him what the file does not say |
| `health`, `strength`, `endurance`, `morale`, `shooting`, `stealth`, `first_aid`, `lockpicking` | numbers | His skills, up to 100. `strength` is up to 1000, `health` up to 100000 |
| `rank` | 0 to 7 | |
| `medals` | a list | By their numbers: [campaigns.toml](#campaignstoml) |
| `experience`, `missions`, `campaign_missions` | numbers | What he has done before |
| `text` | a text's number | What the menus say about him |

- **A saved game has its own soldiers.** What is here is for the campaigns that begin after it.
- **Another `last_name` is another name for the same soldier.** Everything else of him stays, unlike in the other tables.
- The names that a player gives the soldiers in his own file go before these.
- Numbers left out between new soldiers give soldiers without a name, so take the next free ones.

## loadouts.toml

The original's table is `GameData\presets.def`: the kits that the soldiers are equipped with at once. The built-in file changes nothing in it.

```toml
[presets.70]
name = "My rifleman"            # a new one has to have it
uses = ["network", "allied"]
head = 79
hands = 6
belt = [[176, 5], [60, 1]]
```

| Key | Value | What it is |
|---|---|---|
| `name` | up to 63 characters | What the menus show. A kit of the original's table shows `text` as long as it has no `name` here |
| `text` | a text's number | The same in the player's language |
| `uses` | a list | Where it is offered: `"campaign"`, `"network"`, `"deathmatch"`, the sides `"axis"` and `"allied"`, and `"listed"`, among the soldier types |
| `head`, `uniform`, `hands`, `long_gun`, `backpack` | items' numbers | `-1` is none |
| `belt`, `pack` | lists of `[item, how many]` | What is in the pouches and in the backpack. The list is changed as a whole |
| `like` | a kit's number | A new one has from it what the file does not say |

- **`maps.toml` calls the kits by their names** (`presets`): players who do not have a kit of that name are not offered it.
  A mission's automatic equipping calls them by their numbers (`kits` in [campaigns.toml](#campaignstoml)).
- The kits that a player has saved are in his own `user_presets.def`, which this does not change.

## speech.toml

The original's table is `Tables\speech.set`: what the soldiers say. The built-in file changes nothing in it. A set is a voice, and set 0 is that of the
player's soldiers. For each kind of sentence it has samples, one of which is said by chance:

```toml
[sets.16]
name = "My voice"               # a new one has to have it
like = 1

[sets.16.sentences]
0 = [91300031, 91300032]        # the lines Sounds\91300031.wav and 91300032.wav
17 = []                         # nothing is said
```

The kinds of sentences have the numbers 0 to 137, as the original's table. How long a line takes is in `[speech_lengths]` of
[sounds.toml](#soundstoml).

## morphs.toml

The original's table is `Tables\morph.sav`: the faces and hands of the soldiers' models. The built-in file changes nothing in it. A model has shapes for its face,
eyes and hands, and a state says how far each of them is there:

```toml
[groups.1.states.7]
eyes = [0.99, 0.01]             # a weight for each shape; what is left out is 0
face = false                    # this state leaves the face as it is
```

There are the groups 0 to 4, of which the soldiers have 1, and in each the states 0 to 18. Four of those, 15 to 18, are dead faces. The keys are `face`, `eyes`, `grip`,
`grip_2`, `channel_2`, `channel_5`, `channel_6` and `channel_7`, each with up to 8 weights.

## ai.toml

How the computer's soldiers behave, the enemies and their opponents, and the dogs; the built-in file says what each value is.

| Table | What it holds |
|---|---|
| `[sight]`, `[visibility]` | How wide a soldier sees, and from how far one is seen by stance, pace and noise |
| `[hearing]` | How long a sound is remembered, and what a soldier who has just fired misses |
| `[targets]`, `[gun_targets]` | Points: which enemy he fires at, by hand and at a vehicle's or fixed gun |
| `[aim]` | How far his shots scatter, by skill, stance, pace, noise and weapon |
| `[fire_wait]` | How long he waits between two bursts, by the distance, and how much longer a burst gets when he is hit |
| `[grenades]` | When he throws a grenade, and how far |
| `[aggressive]`, `[defensive]`, `[passive]` | The three ways to fight that a mission's script can give him (`HUMAN_SETAIMODE_Aggressive`, `Defensive`, `Zombie`): how far he goes from his post, and what alerts him for how long |
| `[memory]`, `[search]` | How long he keeps in mind what he noticed, and how he searches for it: how long he looks, from where he runs, walks and sneaks, how far he looks around, when he gives up |
| `[fight]`, `[attack]`, `[guard]` | A fight: what holds for all, for an aggressive one and for one who holds his post: how long he stays and fires, and how far he goes for cover |
| `[launcher]`, `[hide]` | Against a vehicle: from where he fires a launcher, and how he hides without one |
| `[gunner]`, `[fixed_gun]` | At a vehicle's or a fixed gun: how long he fires, how well he aims, when he leaves it; and when he goes to one |
| `[sniper]` | How long a sniper fires and waits |
| `[morale]`, `[broken]` | What changes the morale, and what he does when it breaks |
| `[dog]`, `[dog_sight]`, `[dog_hearing]` | The dogs: when they attack, bite and bark, how they see, and how loud things are to them |

- Where the file has two numbers, as in `walk = [0.3, 0.5]`, a random one between them counts each time, unless its comment says otherwise.
- `[sight]`'s values for the player are where the compass shows somebody whom he sees, and what his soldier reports.
- `aim.squad` counts in single player alone.
- The bursts, and how far he fires with a weapon, are in `items.toml`.
- How far a soldier or a dog sees and hears, and how hard a dog bites, are in the mission.
- `dog.memory` counts only with the simulation fixes: the original's dogs do not forget a sound by its time.

## squad.toml

How the player's squad behaves in single player; the built-in file says what each value is. `[sight]` has how it sees, `[alerts]` how long
something keeps it alert, `[healing]` when a soldier heals himself, `[following]` how the squad follows and makes room, `[attention]` how long
he can still turn to what he noticed.

The squad's orders:

| Table | What it holds |
|---|---|
| `[commands]` | How near the soldiers have to be, from how far they throw grenades, how long they fire at a place |
| `[move_to]` | Where each goes when all are sent to a place |
| `[cover]` | Where they look for cover, and what they do without any |
| `[bounds]` | Going on in bounds, one after the other |
| `[doors]`, `[ladders]` | Where they wait at them, and in which order they go |
| `[speech]` | How long until the same sentence is said again |

Which sentence is said, and what each order does step by step, is in the code.

`[weapons]` has lists: a soldier takes the first weapon he has of the list for his target and the distance.

```toml
[weapons]
soldier_far = ["rifle_scoped", "rifle", "lmg", "smg"]     # against soldiers farther than far_range
far_range = 60
```

The names are `sidearm`, `smg`, `rifle` (assault rifles too), `lmg`, `launcher`, `grenade`, `rifle_scoped`, `rifle_silenced`, `smg_silenced`
and `sidearm_silenced`. A weapon whose name a list leaves out is not taken there.

## formations.toml

`[formations.0]` to `[formations.10]` each have `place_1` to `place_6`, the first the leader's: metres to his right and before him, then the
direction to face, to the right and ahead. `[rules]` has how near two may come to each other, `[squad]` how far apart the player can make his
squad. 0, 1 and 3 are the squad's orders, 5 to 10
those of the missions' scripts (`FORMATION_SetTypeLine`, `Column`, `Quad2X3`, `Quad3X2`, `ArrowSharp`, `ArrowInvert`).

## multiplayer.toml

The rules of network games. They have the names and values of the [server's commands](../hd2ds_sabresquadron/docs/management-protocol.md):
`respawntime = 5` in the file is `respawntime 5` in a server's config.

| Table | What it holds |
|---|---|
| `[deathmatch]`, `[occupation]`, `[objectives]`, `[cooperative]` | The rules by the type of the game: what the Create Server screen shows the first time, and what a dedicated server has after its command `style` |
| `[server]` | The rules of a dedicated server without that command. The Create Server screen takes from here what it has no row for: `fallingdmg`, `allowvehicles`, `autorestart` and `spawnonstart` |
| `[network]` | The port |
| `[master_server]` | Where a player's game asks for the list of Internet servers (`list`, `list_port`), and where a server reports (`heartbeats`, `heartbeats_port`): names or addresses |
| `[screen]` | From where to where each number can be set on the Create Server screen |
| `[commands]` | How far a server's commands can go. The game takes the nearest value for one beyond |
| `[rounds]` | How long the ends of a round take, until when one can join it, when zones can be taken |
| `[points]` | What brings and costs points, a player's and a team's; the points for each rank; how many team kills are one too many |

- **Only the host's file counts.** The players get the server's rules when they join, so their files may be others, and nothing of it is
  compared.
- **`[points]` are counted by the server.** A client with others shows its own numbers only until the server's next message with the scores
  (`rounds.send_scores`).
- **`[master_server]` counts on each machine.** A player with another one sees the servers that report there, and a server with another one is
  seen by the players who look there. Joining by address needs none.
- **Rules that a host has set go before these:** the Create Server screen keeps its rules in the player's profile (`MPSetings.sav`), and a
  server's config usually names most of them.
- **The original's sets differ**, and so do ours: the respawn time is 5 seconds in deathmatch, but 10 for a server without `style`; the
  screen takes a warm-up from 0 to 99 seconds, the command one from 1 to 5940.
- More than six players in cooperative games: `maxclients_cooperative`, in `[screen]` for the Create Server screen and in `[commands]` for a
  dedicated server, also one that the screen starts. There are places for 32. The game's missions were made for six.

## animations.toml

What the game's code had of the animations, and changes of the tables that have their files.

| Table | What it holds |
|---|---|
| `[deaths]`, `[dog_deaths]` | The animations of each way to die. Soldiers take the next one of the list each time, dogs one by chance |
| `[fidgets]` | What soldiers do who stand or crouch still, and after how long, in ms: from and to |
| `[hits]` | How a soldier takes a hit, by where it lands and where it comes from. One of the list by chance |
| `[reloads]` | How the arms reload, by the magazine that the weapon's model has: `mag1`, `mag2` or `mag3` |
| `[menu_soldier]` | The files of the soldier in the menus |

A soldier's deaths have to be names that begin with `death_`, his fidgets those with `_fidget_`, and hits those with `hit_`.

### Slots

`Tables\anim.sav` has a slot for each animation and stance, `Tables\dog_anim.sav` one for each animation of the dogs. A file changes a slot by its
name. The built-in file changes none.

```toml
[movement.move_forward.standing.run]      # the body, of both kinds of soldiers; movement_1 or movement_2 for one of them
file = "!myrun"
blend = 300

[carry.rifle.reload_1.crouching]          # the arms with a rifle: also hands, smg, sidearm, lmg and launcher
weight = 0.8

[activities.telegraph.standing]           # what missions let soldiers do, reactions to hits, signs
start = "beginning"

[seat_weapons.0.standing]                 # at a vehicle's weapon or a fixed one, by its projectile_type: 0 to 2
file = "!mygunner"

[dogs.bark]
file = "!mybark"
```

| Key | Value | What it does |
|---|---|---|
| `file` | 5 to 19 characters, or `""` | The animation's file without `.5ds`. `""` empties the slot |
| `blend` | ms | How long the change from the animation before takes |
| `start` | `beginning`, `time_left`, `share` | Where it begins: at its start, with as much time left as the one before, or as far on in its share |
| `weight` | 0 to 1 | `[carry]` alone: how much of it counts |

- **The names** are in [`src/game/human_anim_ids.inc`](../src/game/human_anim_ids.inc), in small letters: `HUMAN_ANIM` for `movement`, `CARRY_ANIM`,
  `ACTIVITY` and `DOG_ANIM`. An animation without a name there is called by its number: `unknown_1d`.
- **The stances** are `standing`, `crouching` and `lying`. The names from `move_forward` on also have a pace: `slow`, `walk`, `run`, `limping`,
  `guard` or `sprint`.
- `[seat_weapons]` have `file` alone, `[dogs]` have `file` and `blend`.
- **A slot that was empty** begins at its start, with 200 ms and the weight 1, where the file does not say otherwise.
- What a name is for is fixed in the code, but for the lists above: a file cannot add an animation, or let soldiers do something else at a
  time. First-person animations have a table of their own:

## fpv_animations.toml

What the player's own hands and weapon do on the screen. The original's table is `Tables\FpvAnims.sav`; the built-in file changes nothing in it.
**A new weapon needs an entry,** or its hands do not move.

```toml
[items.600]                               # its number in items.toml
like = 12                                 # everything that item 12 has
reload = "#FPVMyGunReload.I3D"            # but this
aim_in = ""                               # and no animation here

[items.601]
idle = ["#FPVOtherIdle1.I3D", "#FPVOtherIdle1a.I3D"]                                                # one of them by chance
fire = [{file = "#FPVOtherShot.I3D", up_to = 70}, {file = "#FPVOtherShot2.I3D", up_to = 100}]       # 70 and 30 of 100 times
```

| Key | When it is played |
|---|---|
| `like` | (An item's number: its animations are used where this one has none of its own) |
| `idle`, `idle_empty` | Nothing is done, with a loaded and with an empty weapon |
| `fire`, `fire_last` | A shot, and that with the last round. `fire` is also the throw of a grenade |
| `aim_fire`, `aim_fire_last` | The same through the sights |
| `reload` | |
| `jammed` | The trigger of an empty weapon |
| `draw`, `put_away`, `put_away_empty` | The item is taken into the hands and put away. The game never plays the last |
| `aim_in`, `aim_out` | The sights or the scope are raised and lowered |

- **The files** are in the folder `Models`, with the ending `.5ds`. Their names here end in `.I3D`, as in the original's table. There can be 4 for
  one key.
- **`like` goes by what the other item has in the end.** If another mod gives item 12 a new `reload`, item 600 has it too, unless it has its own.
- **How long an animation takes counts.** The player cannot use the weapon until `reload`, `draw`, `put_away`, `aim_in` and `aim_out` are over.
- A key replaces all files that the item had for it.

## sounds.toml

The original's table is `Tables\IngameSounds.def`; the built-in file changes nothing in it. A sound has a chapter and a number. Everything else calls it
by the number: `shot_sound = 600` in `items.toml` is `[weapon_shooting.600]`.

```toml
[weapon_shooting.600]
name = "My gun"                            # a new sound has to have it
files = ["mygun_a.wav", "mygun_b.wav"]     # one of them by chance
near = 5
far = 100

[weapon_shooting.0]                        # one that is there already: only what is different
volume = [1.0, 0.8]

[speech_lengths]
90100001 = 2350
```

| Key | Value | What it does |
|---|---|---|
| `name` | a text | For people. A new sound has to have it. If the sound of that number has another name, this one takes its place, and nothing of the old one stays |
| `files` | a list | In the folder `Sounds`; `[]` is silence |
| `near`, `far` | m | The sound is as loud as it can be up to `near` and not heard from `far` on. The computer's soldiers hear it as far too |
| `volume` | 1 is as in the file | |
| `always_audible` | `true` or `false` | It is heard everywhere, and from no direction |
| `chance`, `unknown_10`, `unknown_18` | numbers | In the original's table; the game does not use them, and plays each file as often as the others. `chance` grows from file to file up to 100, as `[50, 100]` |

- **A number for each file:** `near`, `far`, `volume` and the last three can be a list. Its last number counts for the files after it.
- **New files in the place of old ones** keep the old ones' numbers. A new sound has `near` 0, `far` 20 and `volume` 1 where the file does not say otherwise.

| Chapter | Its sounds | Called by |
|---|---|---|
| `weapon_shooting` | Shots, throws, blows | `shot_sound` and `last_shot_sound` of items |
| `weapon_manipulation` | Reloading, bolts, drawing a weapon | `reload_sound`, `bolt_sound` and `armed_sound` of items |
| `explosion` | Explosions | `explosion_sound` of items; missions |
| `falling_hit` | Shells and other things that fall | `shell_sound` of items |
| `bullet_hit` | Bullets that hit something | `hit_sound` and `alternate_hit_sound` of materials |
| `puppet_movement` | Steps, falling bodies | `footstep_sound` and `dog_footstep_sound` of materials |
| `music` | The menus' and the debriefing's music | [`music.toml`](#musictoml) |
| `object_manipulation`, `version`, `vehicle_not_car`, `speech`, `interface`, `action` | Doors and switches, objects that break, planes and submarines, signals, the menu, animals and others | The missions, animations and the code |
| `weapon_shooting_dist` | None | |

- **Numbers:** the original has 0 to 54 in `weapon_shooting` and 0 to 84 in `weapon_manipulation`, and most weapon mods go on right after them. So use
  [names](#names-for-new-entries), as `[weapon_shooting."my_mod:rifle_shot"]`, or take numbers from 500 up, away from other mods'. The highest is 32767.
- **`[speech_lengths]`** has how long the spoken lines of the missions take, in ms, by their numbers: the scripts wait for that long. A line that is not in
  it takes 2 seconds.

## maps.toml

The original's table is `mpmaplist.txt` in the game's folder: which maps the Create Server screen and a server have for each type of game, and what one can
carry on them. The built-in file changes nothing in it. With this one a mod has only its own maps:

```toml
[deathmatch."My Map"]                      # the type of game as in multiplayer.toml, and the map's name
directory = "MyMap_mp"                     # a new map has to have it
like = "Africa1"

[deathmatch."My Map".items]
600 = [1, 20]                              # one, with 20 of its ammunition

[occupation.Africa2.items]                 # a map that is there already: only what is different
600 = [1, 20]
61 = false                                 # not allowed any more

[every_map.items]                          # in all maps, those of other mods too
601 = [1, 8]
```

| Key | Value | What it does |
|---|---|---|
| `directory` | a text | The map's folder in `Missions`. A new map has to have it |
| `like` | a map's name | The map has the allowed items and presets, the aircraft and the balance of that one, as they are after all changes. `"occupation.Africa2"` is one of another type |
| `items` | by the items' numbers | How many a player can have, as `1`, or that and how much ammunition, as `[1, 20]`; `false` is not allowed. **Give every weapon its ammunition:** without it, the host has the original's number for none, 10, and the players who join 255 |
| `presets` | a list | The sets of equipment that the map offers, such as `["Allied gunner", "Axis gunner"]` |
| `objectives` | a list of tables | For `objectives`, in the order the mission counts them: `allied_text` and `axis_text` (numbers of texts), `points`, `side` (who has to do it: `"allied"`, `"axis"` or `"none"`), and `vip_uniform`, the VIP's uniform. The list is changed as a whole |
| `aircraft` | `{allied = 0, axis = 1}` | The kind of the planes that attack each side ([fire_support.toml](#fire_supporttoml)) |
| `balance` | `{allied = 60, axis = 40}` | How the players are divided, in percent |
| `frontline` | `true` or `false` | For `occupation`: the zones are taken in their order |
| `description` | a text's number | For `cooperative`: what the mission is about |
| `present` | `false` | Takes the map out of the list |

- **What a map says itself goes before `[every_map]`.** With `600 = false` in it a map stays without the item.
- **New maps come after the others**, new items among the others by their numbers. Of two weapons with the same ammunition, the first one's amount counts.
- **The names** of maps have up to 63 plain characters. Large and small letters are the same.
- **A map can allow 255 items**, which is as many as the players can be told of. The rest is left out, and it is said.
- **Only the host needs the file.** The players are told all this about the map when they join. They need the map's own files, though, and the same
  items.
- **`mpmaplist.txt` is always in the game's folder**, and goes before one in a mod's archive. So with a whole list a mod in `Mods` could not add a map at all.

## music.toml

The numbers of `[tracks]` are the groups of the sound table's chapter `Music`; -1 is no music. The music of the missions is in the missions.
`[fades]` has the times in ms, `[volumes]` how loud the music is under something else, from 0 to 1, and `[sounds]` what changes how loud all
sounds are.

## films.toml

```toml
[films]
start = ["Logo1.bik", "MyIntro.bik"]      # [] for none

[extras]
18 = {title = 24900, file = "MyFilm.bik"} # the next one of the extras' list: the number of its name in the text files
```

- The files are in the folder `GameMovie`. A mod's film can also be in an archive.
- `[extras.1]` to `[extras.60]`: the list ends before the first one without a file. A player sees an extra once the game has played it, or from
  the start when it is in `films.seen`.
- `[kinds]` says what is special about films, by how their names begin.
- `[subtitles]` and `[rolling_text]` have how long the texts stay, where they are and how fast they roll.
- The films of the campaigns are in `Tables\campaigns.def` or a custom campaign's file, those of the scripts in the missions.

## keys.toml

`[arrows.game]` and `[arrows.command_map]` are the set with the arrow keys, `[wasd.game]` and `[wasd.command_map]` the one with W, A, S and D. The
options' keys page has a button for each. A new player gets the first set in the 32-bit Windows version, the second one in the others.

```toml
[wasd.game]
crouch = "c"
quick_save = "f6"             # not in the options' lists: here alone
quick_load = "none"
```

- **Who has played already keeps his keys.** They are saved in his profile; one of the two buttons takes the new ones.
- The built-in file has the names of the actions and of all keys. A key's name is that of its place on an American keyboard, whatever is
  printed on it.
- `"none"` is no key. For an action of the options' lists that is of little use: the keys page is only left once each of them has a key.
- The mouse's motion and its clicks on the maps stay as they are.

## options.toml

What the options are for a new player: `[options]`, and what each level of detail switches on in `[detail.low]` to `[detail.custom]`. Values in
`settings.ini` go before them, and so does what a player has saved. OpenHD2's own options are not here:
[Features.md](Features.md) has them with their defaults.

## text_styles.toml

| Table | What it holds |
|---|---|
| `[menu]` | `0` to `89`: the game's own styles, and `90` for the weapon's fire mode. The menus, the display and the subtitles use them by their numbers, one often in several places |
| `[scores]` | `0` to `72`: the mission's information and the scores |
| `[credits]` | The rolling credits |
| `[server]`, `[session]` | The page about a server, and the lines while a game is joined or started |

```toml
[menu.8]                      # the subtitles
size = 0.04
color = 0xFFFFFF80
```

The built-in file says what each value and each number is for. Where the menus' buttons and lists are is not here: it is in the menus' models,
and which of them a page has is in the code.

## Texts

`Tables\OpenHD2\texts\<language>.toml` changes the game's texts and adds new ones. The language is the name of its folder in `Text`, in small letters:
`czech`, `english`, `englishus`, `french`, `german`, `italian`, `japan`, `spanish`. The file is UTF-8, in every language:

```toml
# Tables\OpenHD2\texts\english.toml
[texts]
30000 = "Blow up the radar station"     # a new one, for a mission
7001 = "Colt M1911"                     # in the place of the game's (the number is an example)
```

- **They go before all text files**, those in the game's folder too. What several mods say comes together [in their order](Mods.md#how-several-mods-come-together).
- **A language that has no text of a new number shows the English one.** So put the texts of a mod into `english.toml` at least. What `english.toml` changes
  of the game's own texts stays in English; only `englishus` takes it too, where it has nothing of its own.
- **The numbers** go from 0 to 268435455. The original has some up to 20521, OpenHD2 24000 to 24999, and older mods some up to 23000: take
  yours from 30000 on, away from other mods'.
- **`%s` and `%d`** stand for what the game puts in: a text in the place of one that has them needs the same, in the same order. One without them is
  left out, and `errors.log` says so.
- A character that the language's Windows code page has not is shown as a question mark (Czech 1250, the others 1252). Japanese has no such limit.
- It has the texts of the menus, the missions and the items, not the subtitles and spoken lines (`subtitles\*.txt`, `Dialogs*.bin`).

`Text\<language>\*.txt` files in a mod's archive work as before: they only add what the game's folder has no number for, and of several with the
same name one is used. A line of such a file, `7001  "Colt M1911"`, becomes `7001 = "Colt M1911"`. Save it as UTF-8, and write `\\` for a
backslash.

## Converting an original table

[`hd2mod`](Mods.md#hd2mod), which is beside the game, translates the original's tables, those of a mod or single ones:

```
hd2mod convert MyMod                                  a mod's folder: all whole tables in it, only what differs from the original's
hd2mod convert items.sav                              one table
hd2mod convert items.sav --base other\items.sav       only what differs from another table (or mod)
hd2mod convert items.sav --all                        every value
hd2mod convert PatchX01.dta --all --table items       from an archive, also one of the game's
```

| Original | Becomes | |
|---|---|---|
| `Tables\items.sav` | `items.toml` | |
| `Tables\hdmaterials.def` | `materials.toml` | |
| `Tables\gamecam.set` | `cameras.toml` | |
| `Tables\airsupport.tbl` | `fire_support.toml` | |
| `Tables\anim.sav`, `dog_anim.sav` | `animations.toml` | Both at once |
| `Tables\FpvAnims.sav` | `fpv_animations.toml` | |
| `Tables\IngameSounds.def` | `sounds.toml` | |
| `mpmaplist.txt` | `maps.toml` | |
| `Tables\effects.def` | `particles.toml` | |
| `Tables\effects_car.def` | `car_effects.toml` | |
| `Tables\tyres.bin` | `tyres.toml` | |
| `Tables\HumanStore.def` | `roster.toml` | |
| `GameData\presets.def` | `loadouts.toml` | |
| `Tables\speech.set` | `speech.toml` | |
| `Tables\morph.sav` | `morphs.toml` | |
| `GameData\*.gdt`, `miss_itm.def` | `campaigns.toml` | All that are there at once |

- With `--all` the file has the whole table. Without, it has what a mod changes, compared with the original's table in the game's archives, or `--base`.
- It knows a table by its file's name. `--table items` says what one of another name is.
- It reads its own result back and compares it with the table before it writes the file.
- A value that cannot be read, such as a file name with other than plain characters, is left out and said. In a comparison it keeps the other table's.
- The names are read as Windows-1250. `--encoding 1252` sets the other code page.
- **Maps:** a new map that allows nearly the same as another one gets `like`, and what changes alike in every map is in `[every_map]`.
  A map that the list has not gets `present = false`: leave those out if the mod does not mean to take maps away.
- **Campaigns:** it says when a mod's campaign has more missions or other screens than the original's, which `campaigns.toml` cannot give it: make
  that mod a [campaign of its own](Custom_Campaigns.md).
- **Two of the original's tables have no TOML form:** `Tables\Vertanim.def`, which has recorded movements of models' corners and nothing to set, and
  `Tables\fnt_matrix.bin`, a font. `Tables\IngameSounds.dat`, `manmorph.def`, `dabing.bin`, `textdb_cz.def` and the `item_*.tbl` files are not read by the game.
- **What it makes of the game's or a mod's table is their data.** It does not belong into this repository.

## Network games

Every machine computes shots, blows and driving for itself, so the players of a game need the same tables. A client sends a checksum of
each of these when it joins, and the server refuses a player with others and says which:

| Name | Tables | What counts |
|---|---|---|
| items | `Tables\items.sav` and `items.toml` | What changes the play, not names, texts, models, pictures, sounds, effects, holster slots and fire modes |
| materials | `Tables\hdmaterials.def` and `materials.toml` | What changes the play, not names, sounds, effects, marks, dust and footprints |
| tyres | `Tables\tyres.bin` and `tyres.toml` | What changes the play, not names |
| rules | `difficulty.toml`, `Tables\airsupport.tbl`, `fire_support.toml`, `soldiers.toml`, `ai.toml`, `formations.toml`, `vehicles.toml`, `vehicle_types.toml`, `shots.toml`, `planes.toml` and `animations.toml` | What counts in network games; of the fire support not the models, sounds and the number of blasts, of vehicles and planes not what is only seen or heard (but how far the enemies hear an engine), of the formations not how far apart the squad is, of the animations only the slots' files |

- `multiplayer.toml` is not among them: the players get the server's rules when they join, and the server counts the points.
- `supplies.toml` is not among them either: the server says what is in a box and where it is. With other times a client only sees it fall otherwise.
- Nor are `fpv_animations.toml` and `sounds.toml`, as the original's tables: what a player sees and hears is his own. The server's `far` says how
  far the computer's soldiers hear.
- Nor are the [texts](#texts).
- Nor is `maps.toml`: the players get the map from the server.
- Nor are `particles.toml`, `car_effects.toml`, `morphs.toml` and `speech.toml`, which are only seen and heard, `loadouts.toml`, with which a player
  only chooses among what the map allows, and `roster.toml` and the missions' values of `campaigns.toml`, which network games do not have.
- Nor is `effects.toml`: only the server asks for its smoke, and a player's compass.
- It is the host's to decide: `[Game] CheckTables=0`, **MATCHING MODS ONLY** on the Create Server screen, or the server command `checktables 0`
  lets everybody in. It is on by default.
- The server's console names the players it refused, and the tables.
- The refused player is shown which of the server's mods they lack, and can download them if the server allows it ([Mods of a server](Mods.md#mods-of-a-server)).
- It helps players who forgot a mod. It is no protection against cheating: a changed game can send any checksum.
- The 1.12-compatible build neither sends nor checks them, because original clients could not join.

## For programmers

- `src/common/toml_file.h` reads a file into a tree of values, and lays one file over another. Nothing else includes toml++.
- `src/game/data_tables.h` finds and joins a table's layers. A new table is a file in `data/tables`, which the build puts into both programs,
  and a function that checks a layer. If it can have new entries by number or name, `S_NewEntries` says which they are.
  `restore` is taken out of a layer before that function sees it.
- `src/game/entry_names.h` puts the numbers in the place of the names, right after a file is parsed. Nothing else knows of the names. A new value
  that has the number of an item, a sound, an effect or a material needs a line in its list `PLACES`. How a name's number is computed may
  never change.
- `ReadFileCopies` (`src/common/archive_files.h`) reads a file of every mod that has it, with rw_data's `dtaOpenCopy`.
- `src/game/text_table.h` puts the mods' texts into `g_texts`, after all text files and OpenHD2's own texts. An item's own name gets the number
  `FIRST_ITEM_TEXT` and its item type there.
- `src/game/mods.h` reads the mods' `mod.toml` and says what is wrong between mods, once, after the archives are mounted.
- `src/game/item_table.h` applies the items' files to `items.sav`'s entries, before the item definitions are made of them. The code asks an
  item for `GetDef()->GetRules()`.
- `src/game/material_table.h` does the same with `materials.toml` and `hdmaterials.def`'s records, at the start of each mission. The code asks
  `GetMaterialRules(number)` (`src/game/materials.h`).
- `src/game/game_tables.h` has the other tables, each as a struct of its values: `game_tables::Difficulty(level)`, `Effects()`, `Smoke(effect)`,
  `MissionLook(folder)`. `game_tables.cpp` lists their keys with the smallest and largest value. A table is read when it is asked for the
  first time.
- `src/game/soldier_tables.h` has those of the soldiers in the same way: `soldier_tables::Soldiers()`, `Ai()`, `Squad()`, `Formations()`.
  `src/game/combat_tables.h` has `combat_tables::Vehicles()`, `Shots()`, `Planes()` and `Supplies()`, `src/game/mp_table.h` the rules of network
  games, `src/game/media_tables.h` `media_tables::Music()` and `Films()`, and `src/game/menu_tables.h` the keys, options and text styles.
- `src/game/vehicle_types.h` has the types of vehicles. `C_Car::ReadProperties` gives it the values that a mission has for a vehicle.
- `src/game/anim_table.h` has the animations, and changes the records of `anim.sav` and `dog_anim.sav` after they are read. The code and the files
  have the animations' numbers and names from one list, `src/game/human_anim_ids.inc`.
- `src/game/fpv_anim_table.h` reads `FpvAnims.sav` and takes `fpv_animations.toml` over, at the start of each mission. `src/game/sound_changes.h` does
  it with `sounds.toml`, after `C_SoundTable` has read its file.
- `src/game/mp_map_list.h` reads `mpmaplist.txt` and takes `maps.toml` over. The server launcher (`tools/server_launcher`) reads the names of the maps in
  both itself.
- `src/game/table_records.h` changes and adds the numbered records of an original table (`name`, `like`, parts with numbers of their own). On it are
  `particle_table.h`, `car_effect_table.h`, `tyre_table.h`, `roster_table.h`, `loadout_table.h` and `speech_table.h`; `morph_table.h` has a table of a
  fixed size. Each reads the original's file, or gets its records, and takes the TOML files over.
- `src/game/campaign_table.h` checks what `campaigns.toml` says of the `.gdt` files, and `C_Campaign::ChangeCampaign` (`src/game/campaign_changes.cpp`)
  applies it after each is read. The dedicated server has no campaigns.
- **No constructor of a global object may ask for a table:** it runs before the game's folder and archives can be read, and a table is read
  once.
- `src/game/table_reload.h` is the exception, the console's `reloadtables`. The tables on `table_fields.h` come back by themselves: the old one stays, for those
  who have a reference to it. A table that is kept in another way, or from which something is made, needs a line there.
- `src/game/table_fields.h` checks and applies such a list. A new value is a member of the struct, a line of the list and one of the file.
  `ReadFile` in it reads a file whose sections are structs; it needs the table's `ForEach`, which names them.
- `src/game/table_schema.h` has what `hd2mod schema` prints of the tables ([schema.md](../tools/hd2mod/schema.md)). A new line in the lists of
  `items`, `materials` or a table with a `ForEach` comes into it by itself; a new table with a `ForEach` needs a line in its file's `Describe`.
- `src/game/table_check.h` has what the checks of the layers have in common.
- `src/game/table_checksums.h` has the checksums. A table that changes what machines compute belongs there.
  What is computed from a file's numbers before they are added has to come out alike in every program: 32-bit Windows builds run at single
  precision in the main loop, so tables are read under `C_DoublePrecision` (`src/common/double_precision.h`).
- `test_item_table`, `test_material_table`, `test_game_tables`, `test_soldier_tables`, `test_combat_tables`, `test_mp_table`, `test_anim_table`,
  `test_fpv_animations`, `test_sounds`, `test_map_list`, `test_media_tables` and `test_menu_tables` (ctest) check all of it without game files, also that the built-in values are the original's.
  So do `test_record_tables` for the tables on `table_records.h` and `test_campaign_changes`.
  `test_table_layers` has several mods' files over each other, their names for new entries, their texts and their descriptions.
  With files, eight compare a table with a converted one:

```bash
test_item_table items.sav items.toml [stock.sav]
test_material_table hdmaterials.def materials.toml [stock.def]
test_anim_table anim.sav animations.toml
test_fpv_animations FpvAnims.sav fpv_animations.toml [stock.sav]
test_sounds IngameSounds.def sounds.toml [stock.def]
test_map_list mpmaplist.txt maps.toml [stock.txt]
test_record_tables particles effects.def particles.toml [stock.def]      # or car_effects, tyres, loadouts, speech, morphs
test_campaign_changes GameData campaigns.toml StockGameData
```

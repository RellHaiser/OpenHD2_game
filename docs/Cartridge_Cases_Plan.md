# Plan: a cartridge case for each calibre

The goal: a weapon throws out the empty case of its own cartridge, in its real size, instead of the one generic case that all weapons share.

**Status (2026-12-31): the code is built,** the 2 cm guns included. The models are still to be made; they are listed in [Cartridge_Case_Models.md](Cartridge_Case_Models.md).

## Before

- **One case for all.** `C_ShotManager::EjectShell` (`src/game/shots.cpp`) takes `shellFPV` in first person and `shell3rd` in third, both from
  `WeaponOdds.4ds`. They are 17 × 30 mm; in first person the case is drawn at 60 % of that.
- **Where from:** the frame `cardum` of the weapon, or `CARDUM` of a mounted gun's barrel. A weapon without one throws nothing.
- **For whom:** only the player's own soldier.
- **Bolt-action rifles** have no `cardum` in first person. The case there is a part of the rifle's model, so this plan changes them in third person only.
- **Cases are used again.** A `C_Shell` goes back into the pool with its model, and keeps it for the next shot, whatever that needs. Already now a case
  can have the wrong one of the two models after a change between first and third person, or the first person's 60 %.

## Design

### The data

One new value of an item, `case_model`, the name of a model file without `.4ds`:

```toml
[items.187]                 # the MP 40's magazine
case_model = "case_9x19"
```

- **It belongs to the ammunition.** 9×19 mm is then said once for all Stens. When a weapon can take several kinds of ammunition
  ([Ammo_Types_Plan.md](Ammo_Types_Plan.md)), the case follows what is loaded.
- **A weapon can have its own,** which counts before its ammunition's. This is for mods whose weapons share a magazine item but not the calibre.
- **Built in** (`data/tables/items.toml`): the original's ammunition. OpenHD2_mod's `items.toml` has it for the mod's own.
- **It only shows,** so it is not in the checksum of the tables (`USE_LOOK`), and nothing of it goes over the network.

### The model

A file has two meshes, `shellFPV` and `shell3rd`, named as in `WeaponOdds.4ds`. They have the real size and are drawn at that, without the 60 %.

What is missing is replaced: without `shellFPV` it is `shell3rd`, and without the file, or without a `case_model`, the game's own case exactly as today.
**So the code can come before the models,** and each model that is finished counts at once.

### The code

- `S_ItemRules::caseModel`, and its row in `RULES` (`src/game/item_table.cpp`), like `fallback_model`.
- `C_ShotManager::FindCaseModel` takes the weapon's own name, else that of its ammunition's item.
- `C_ShotManager` keeps the case models that it has opened, by name, until the mission ends. All that the item table names are opened when the
  mission starts and not at the first shot, which could stutter.
- `FireBulletFrom` has the weapon already and passes it on to `EjectShell`, so carried and mounted guns need the same change once.
- **A used case gets the model that it needs now,** and its size with it. This also mends the mix-up described above.
- **The 2 cm guns** (Flak 38, Flakvierling 38, Sd.Kfz. 222) fire projectiles, and the game throws no cases from such guns. `C_SeatWeapon::Shoot` now does
  (`EjectProjectileCase`), but only with a case model of their own: some of the original's guns have the frame `CARDUM`, and would otherwise throw the small
  generic case.
- The dedicated server throws no cases: the client's test is constant false there.

`docs/Data_Tables.md` and `docs/Features.md` get the new value.

### An option?

**None.** Without the model files nothing changes, so the files are the switch, as with the ammunition kinds.

## Tests

- `test_item_table`: the value is read, the weapon's own counts before its ammunition's, and it does not change the checksum.
- In a mission, before any model is there: cases look as today.
- With two trial models of very different size: a pistol, then a rifle, then first and third person in turn. Each shot has the right case and size.
- A mounted gun, a missing file, and a file without `shellFPV`.

## Not part of it

- Cases of other soldiers' weapons.
- The moment at which a bolt-action rifle throws its case in third person: at the shot, as today.

## Open question

- **The sound.** Every weapon has a `shell_sound`, but all have the same. Another sound for .50 cases, for example, needs no code, only recordings.

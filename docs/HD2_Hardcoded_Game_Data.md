# Hardcoded game data in HD2DS_SabreSquadron.exe

This is a catalogue of the game data that *Hidden & Dangerous 2: Sabre Squadron* keeps in its executable instead of
in its data files. Each entry is something future modernization could move into a data or configuration file,
so that mods and new content would not need code changes.

All references are to the port in this repository (`src/`, at commit `f3900498`). Paths are relative to the
repository root. Item names are the display names in Sabre Squadron's `Tables\items.sav` (`items.ver` in an
unpacked copy).

**How it was gathered.** The port was searched area by area (items and weapons; humans, AI and squads;
vehicles, physics and world actors; UI, campaign, multiplayer, sound and scripts). A sample of the findings was
checked again against the source. The silenced-weapon result was also checked against `items.ver`.

**What it leaves out.** File-format and chunk layouts, struct offsets, network protocol framing, the GameSpy
cipher, archive keys and pure engine plumbing. Those are not game data.

**What has moved since.** The rows marked **Done** are in OpenHD2's own [data tables](Data_Tables.md), the files of
`data/tables`, with the original's values. The places in the code that these rows name are those of the commit above.
What OpenHD2's own features have added since is in [section 26](#26-what-openhd2-added).

---

## Contents

1. [Summary: where to start](#1-summary-where-to-start)
2. [What is already data-driven](#2-what-is-already-data-driven)
3. [Item type IDs tested in code](#3-item-type-ids-tested-in-code)
4. [Holsters and equipment visuals](#4-holsters-and-equipment-visuals)
5. [Weapon handling by behaviour](#5-weapon-handling-by-behaviour)
6. [Inventory rules](#6-inventory-rules)
7. [Damage, health, difficulty and progression](#7-damage-health-difficulty-and-progression)
8. [AI: perception, combat, morale](#8-ai-perception-combat-morale)
9. [Squad behaviour](#9-squad-behaviour)
10. [Missions special-cased by name or number](#10-missions-special-cased-by-name-or-number)
11. [Animation, skeleton and frame names](#11-animation-skeleton-and-frame-names)
12. [Materials and surfaces](#12-materials-and-surfaces)
13. [Vehicles](#13-vehicles)
14. [Aircraft, fire support and other actors](#14-aircraft-fire-support-and-other-actors)
15. [Particle effect IDs](#15-particle-effect-ids)
16. [Campaign, roster, ranks and medals](#16-campaign-roster-ranks-and-medals)
17. [Menus, HUD and text](#17-menus-hud-and-text)
18. [Multiplayer and network](#18-multiplayer-and-network)
19. [Sound, music and movies](#19-sound-music-and-movies)
20. [Controls, options and paths](#20-controls-options-and-paths)
21. [Scripting tables (keep in code)](#21-scripting-tables-keep-in-code)
22. [Duplicates to merge first](#22-duplicates-to-merge-first)
23. [Inconsistencies found along the way](#23-inconsistencies-found-along-the-way)
24. [Suggested approach](#24-suggested-approach)
25. [What the existing data can already compute](#25-what-the-existing-data-can-already-compute)
26. [What OpenHD2 added](#26-what-openhd2-added)

---

## 1. Summary: where to start

These are the most useful items, ordered by value for effort.

| # | What | Why it matters | Where it could go |
|---|------|----------------|-------------------|
| 1 | **`IsSilencedType`**: item IDs 7, 0x16, 0x104 (`src/game/items.h:44-52`) and its 7 open-coded copies | A new silenced weapon needs code changes in 8 places | **Done.** It was in the data already: `C_AnimatedItemDef::m_attachment` is 2 (silencer) for exactly items 7, 22 and 260 in `items.ver` |
| 2 | **Holster sets**: uniform model names, nation and set index (`src/game/equipment_frames.cpp:27-110`), plus the per-model joint exceptions (`:154-177`) | A new uniform model gets no holsters unless it is in the list | **Done:** `holsters.toml`, keyed by model name |
| 3 | **`GetHolsterSlot`**: item IDs mapped to holster slots (`src/game/human_equipment.cpp:952-993`) | Adding a grenade, mine or medkit type means editing this switch | **Done:** `holster_slot` in `items.toml` |
| 4 | **Single-use item IDs** (Panzerfaust 0x26, aqualung 0xE7, camera 0xE5, radios 0xF3/0xF4, compass 9, signal pistol 0x105) | The same ID is defined in 3 to 5 files each | **Done** (§3) |
| 5 | **Mission-name prefix matching** (`src/game/human_movement.cpp:205-228`) for cold weather, camouflage set and climate | New missions can't opt in | **Done:** `missions.toml`, by the folder's name |
| 6 | **Difficulty rules** scattered over about 12 files | No single place to tune or add a level | **Done:** `difficulty.toml` |
| 7 | **AI weapon tables** (ranges, burst lengths, preference orders) keyed by weapon behaviour | All rifles behave alike whatever their item data | **Done:** `enemy` and `squad` of a behaviour, a carry mode or an item in `items.toml`, the preference orders in `squad.toml` |
| 8 | **Three different sets of multiplayer defaults** | They disagree today | **Done:** `multiplayer.toml` |

---

## 2. What is already data-driven

Knowing what is already loaded shows where new fields fit most naturally.

| File | Loaded in | Holds |
|------|-----------|-------|
| `Tables\items.sav` | `src/game/items_module.cpp`, `src/game/item_defs.cpp` | Item definitions: 500 slots (the item types after them, up to 32767, are only in `items.toml`), components for weapon, scope, uniform, medkit, backpack and headgear. Also behaviour, carry mode, attachment, team. |
| `Tables\anim.sav` | `src/game/human_anim_tables.cpp:255` | Animation slots (name, flags, time). **The meaning of each slot ID is still in code** (§11). |
| `Tables\FpvAnims.sav` | `src/game/fpv_anim_table.cpp` | First-person animations (`fpv_animations.toml` changes them) |
| `Tables\morph.sav`, `Vertanim.def` | `src/game/morph_table.cpp`, … | Facial (`morphs.toml` changes it) and vertex animation |
| `Tables\dog_anim.sav` | `src/game/melee_tracker.cpp:1038` | Dog animations (the dog's tuning is not in it) |
| `Tables\speech.set`, `dabing\*.dat` | `src/game/speech_table.cpp`, `src/game/speech_slots.cpp:130-142` | Speech sets: sentence to samples (`speech.toml` changes them) |
| `Tables\IngameSounds.def` | `src/game/sound_table.cpp` | Sound groups by chapter, and the lengths of the spoken lines (`sounds.toml` changes them) |
| `Tables\hdmaterials.def` | `src/game/material_table.cpp` | Materials, including car-surface fields |
| `Tables\effects.def`, `effects_car.def` | `src/game/particle_table.cpp`, `src/game/car_effect_table.cpp` | Particle effects (referenced from code by index, §15; `particles.toml` and `car_effects.toml` change them) |
| `Tables\tyres.bin` | `src/game/tyre_table.cpp` | Tyres (`tyres.toml` changes them) |
| `Tables\gamecam.set` | `src/game/camera_module.cpp:40` | Camera settings (a subset, §13) |
| `tables\airsupport.tbl` | `src/game/heavy_fire_support.cpp:451` | Air-support kinds. Not in the unpacked `Tables` folder; the built-in defaults run if it is missing. |
| `tables\HumanStore.def` | `src/game/profile_roster.cpp:52` (the path is written out in 6 files) | Soldier roster (`roster.toml` changes it) |
| `GameData\Gamedata%02d.gdt` | `src/game/campaign.cpp:78` | Campaigns and missions (`campaigns.toml` changes the missions) |
| `GameData\presets.def`, `miss_itm.def`, `user_presets.def` | `src/game/loadout_presets.cpp:14-16` | Loadout presets (`loadouts.toml` and `campaigns.toml` change the first two) |
| `mpmaplist.txt`, `mpdesc.txt` | `src/game/mp_map_list.cpp`, `src/game/mp_settings.cpp:261` | MP map list (`maps.toml` changes it), rule descriptions |
| Mission `actors.bin`, `scene2.bin`, … | `src/game/mission_loader.cpp` | Per-actor properties: human stats, sight and hearing range, speech set, car parameter block, barrel, aircraft and Ju88 health |
| Text `text\<lang>\*.txt`, `FontConfig.hxml` | `src/game/game_texts.cpp`, `src/game/font.cpp:403-445` | Strings (referenced by raw hex IDs, §17), fonts |

**Item def fields that exist but the code ignores.** These are the easiest wins:

- `C_AnimatedItemDef::m_attachment` (0 none, 1 scope, 2 silencer). **Done** (§3).
- `C_BackpackComp::m_subtype` (0 backpack, 1 radio, 2 aqualung). **Done** (§3).
- `C_HeadgearComp::m_protection` (350 steel helmet, 10 cap). The damage code uses its own fixed helmet rule (§7).
- `C_MeleeComp::m_idealRange`. Melee uses a fixed 1.2 m reach (`src/game/shots.cpp:2391-2464`); the knives store 2 and empty hands 0.7, so reading it would change melee.
- `C_UniformComp::m_disguiseSide` and `C_ItemDef::m_team` already carry faction data the disguise rules could use more of.

---

## 3. Item type IDs tested in code

Item IDs are indices into `items.sav`. Every row below breaks if the item moves, and a new item of the same
kind needs code changes.

| ID (dec) | Item | Tested in | Data-driven replacement |
|----------|------|-----------|-------------------------|
| 7, 0x16 (22), 0x104 (260) | De Lisle C.C., Sten + silencer, silenced Parabellum | `src/game/items.h:44-52` `IsSilencedType`. Open-coded copies: `src/game/item_instances.cpp:713` (shot heard at 0.3 range), `src/game/squad_actions.cpp:1433-1437`, `src/game/squad_commander.cpp:94-98`, `src/game/interface_members.cpp:85-88`, `src/game/interface_rollmenu.cpp:668` (capture order), `src/game/equipment_screen.cpp:87` and `src/game/game_menu.cpp:86` (`PAIRED_ITEMS`, substitute scoring) | **Done:** `C_ItemDef::IsSilenced`, `GetAttachment() == 2`. The 0.3 hearing scale is still in the code |
| 0x26 (38) | Panzerfaust 60 (single-use launcher) | `src/game/enemy_controller.cpp:46`, `src/game/sniper_controller.cpp:37`, `src/game/human_items.cpp:36` (empty one not kept), `src/game/first_person_view.cpp:59` (warhead frame), `src/game/game_menu.cpp:110` (no ammo stocked) | **Done:** `C_ItemDef::IsSingleUseLauncher`, a launcher with no ammo item (-1) |
| 0x3D (61), 0x3F (63) | Stielhandgranate 39, Type 97 grenade | `src/game/human_equipment.cpp:952-993` `GetHolsterSlot` | **Done:** `holster_slot` |
| 0x42 (66), 0x43 (67), 0xFB (251) | Clam bomb, explosives bag, magnetic mine | `GetHolsterSlot`. Also `src/game/car_save.cpp:30` (0x42 as the charge on a car) | **Done:** `holster_slot`. The charge on a car still needs a flag |
| 0x35 (53), 0x36 (54) | Medikit big, medikit | `GetHolsterSlot` | **Done:** `holster_slot` |
| 0x46 (70), 0x47 (71) | Anti-personnel mine, anti-tank mine | `src/game/mine.cpp:19-26`: trigger (humans or cars), sink 0.07/0.08 m, trigger radius 0.15/0.4 m (of a wheel; a soldier's is 0.5 m for both, in `human.cpp`), sphere height 0.2, arm delay 2000 ms | **Done:** `triggered_by`, `trigger_radius`, `step_radius`, `sink_depth`. The delay is the same for all mines: `mines.arming` in `shots.toml`. So is the height, which is still in the code |
| 0x3B (59) | Wire cutter | `src/game/squad_commander.cpp:53`. Elsewhere the code finds it by behaviour 19 (`src/game/human_items.cpp:354`), so it is inconsistent. | **Done:** behaviour 19 everywhere |
| 0xE5 (229) | Camera | `src/game/human_controller.cpp:67`, `src/game/interface_rollmenu.cpp:58`, `src/game/interface_signals.cpp:87`, `src/game/human_equipment.cpp:139` | **Done:** `camera` |
| 0xE7 (231) | Aqualung | `src/game/item_defs.cpp:37` (+ part names `mask`, `finL`, `finR`, `tank`), `src/game/human_items.cpp:37`, `src/game/equipment_screen.cpp:67`, `src/game/human_movement_base.cpp:71` | **Done:** `C_ItemDef::IsAqualung`, `C_BackpackComp::m_subtype == 2`. The part names are still in the code |
| 0xF3 (243), 0xF4 (244) | Radio (air attack), radio (artillery) | `src/game/player_controller.cpp:91-93` (range 500, height 60), `src/game/interface_signals.cpp:88-89` | **Done:** `support`, and the height in `fire_support.toml`. The range is still in the code |
| 9 | Compass | `src/game/interface.cpp:85` (HUD compass), `src/game/equipment_screen.cpp:99` (auto-equip) | **Done:** `compass` |
| 0x105 (261) | Signal pistol | `src/game/shots.cpp:45` (flare shots: model `m_w_flare`, scale 0.5, half speed, effect 23), `src/game/equipment_panel.cpp:43` | **Done:** `flare`, `equip_in_hands`, and the effect in `effects.toml`. The model, its scale and speed are still in the code |
| 0x79 (121) | Uniform EN06 ("bare-head uniform") | `src/game/equipment_screen.cpp:99` | **Done:** `bare_headed` |
| `< 0xEF`, 0xFB, 0xFD | ID ranges | `GetHolsterSlot` treats every ID below 0xEF as holster slot 5 | **Done:** `holster_slot`. The rule is still that of items without one |
| 54 names | `GIVEN_ITEMS` console table | `src/net/net_console_vars.cpp:76-86` (`giveitem` cheat) | A script/console name per item def |

**Behaviour numbers as bare literals.** Several call sites pass behaviour numbers directly:
`FindBeltItem(9)` (`src/game/human_anim_player.cpp:1396`, `src/game/interface_rollmenu.cpp:669`),
`FindBeltItem(0x0E)` (`src/game/human_anim_player.cpp:1801`), and `FindBeltItem(14)` / `FindBeltItem(19)`
(`src/game/human_equipment.cpp:2036, 2060`). These are not data, but named constants would make them easy to find.

---

## 4. Holsters and equipment visuals

- **Holster sets** (`src/game/equipment_frames.cpp`):
  - `g_holsterSets[10]` (`:27-30`): set model names `def_holster_set`, `en_vyb01..03`, `ge_vyb01`, `it_vyb01`, `ja_vyb`, `ru_vyb`, `us_vyb`, `us_vyb2`.
  - `g_holsterModels[]` (`:32-110`): 80 uniform model names (`CI01`…`US04`, `NPC_*`), each with a holster-set index (-1 = none) and a nation.
  - `g_holsterDummies[]` (`:112-117`): 24 dummy names (`"1"`, `"41"`, `"ee2"`, …) mapped to holster slots.
  - `HolsterJoint` (`:154-177`): special cases by model and dummy name. `EN06` hangs dummy `1` on joint `o` and dummies `83`/`51` on `d`. `US03` hangs `81`/`82`/`83` on `d`. British models hang `42` on `d`.
  - Model offsets for the long gun, head and backpack (`:12-14`).
  - → **Done:** `holsters.toml` has all of these but the three model offsets.
- **Long-gun hang pose**: `src/game/human_equipment.cpp:579-607` (offsets, tilt, rotation by magazine and behaviour). This is **duplicated with slightly different numbers** in `src/game/menu_soldier.cpp:520-543`. The put-away rule `b<3 || (b>7 && b!=12)` appears at `src/game/human_equipment.cpp:748` and `:1189`. → Offsets per carry mode or per item.
- **Model name suffixes** (`src/game/human_equipment.cpp:1554-1642`): the behaviour picks `sm`/`me`/`lo`/`panzer`; backpacks over 30 kg are `bigbag`, others `smlbag`; the headgear type picks `helm`/`brig`/`lod`. → A field on the item def.
- **Aqualung parts** attach to joints `f`, `u`, `q` (`src/game/human_equipment.cpp:526-551`, duplicated in `src/game/menu_soldier.cpp:463-482`).
- **Other names**: holster pose animation `tecko` (`src/game/human_equipment.cpp:59`); `HW2`, `fire`, `lensf`, `light_smoke` (`:34-37`); flashlight colour, power and range (`:1671-1677`); headgear heavier than 0.1 kg shows stains (`:513`).
- **Menu soldier** (`src/game/menu_soldier.cpp:24-35`): 9 animation names (**done:** `animations.toml`), naked model `mp_Na01`, prefix `mp_`, camera FOV and range (`:93-136`).
- **First-person view** (`src/game/first_person_view.cpp:61-62, 94-98, 394`): default hands `FPV_hands`, sleeve texture match `ARM`/`ARS`, `w_default`.

---

## 5. Weapon handling by behaviour

None of these read the weapon's own item data. Every item of a behaviour (sidearm, SMG, rifle, LMG, …) acts the
same.

- **AI engagement ranges** (`src/game/enemy_combat.cpp:422-475`):
  - `GetWeaponRange`: near/far in metres per behaviour, e.g. sidearm 5/20, rifle 10/60, LMG 15/70.
  - `GetMinDistance` and `GetMaxDistance`, e.g. maximum for rifle 250, LMG 300.
  - A partly overlapping squad copy: `src/game/squad_combat.cpp:1047-1056` (squared ranges).
  - `C_FirearmComp` already has `m_idealRange` and `m_damageFalloff`.
  - → **Done:** `fight_range`, `fire_range`, `attack_range` and the rest of `enemy` and `squad` in `items.toml`.
- **Burst and pause lengths**:
  - Enemy: `src/game/enemy_controller.cpp:49-56`, 4 rows by behaviour.
  - Squad: `src/game/squad_combat.cpp:39-48` `BURST_TABLES[4]`, by carry mode, **with different numbers**.
  - Squad defaults: `src/game/squad_combat.cpp:790-822` `GetBurstDefaults`.
  - Default AI burst 100..400 ms: `src/game/ai_combat.cpp:351-356`.
  - → **Done** but for the last: `burst`, `pause`, `stop_time`, `walk_time`.
- **Squad weapon preference order** (`src/game/squad_combat.cpp:1158-1215` `BuildWeaponPrefs`): 7 hand-written lists of 10 `PREF_*` classes for indoors, no target, and near/middle/far against humans or vehicles. Distance bands are in `IsWeaponSuitable` (`:1322-1361`) and check intervals at `:1150-1156`, `:1317`. → A preferences file keyed by situation.
- **Covering fire**: behaviours that cannot give covering fire (`src/game/squad_combat.cpp:839-848, 872-880`).
- **Recoil** (`src/game/player_weapons.cpp:478-528` `ApplyRecoil`): sidearm 0.8, SMG 0.3, rifle 0.4 (none through a reticle scope), LMG 0.4, assault 0.5. Aimed ×0.5, difficulty scaling. → **Done:** `recoil`, `recoil_through_reticle`, the aimed factor in `shots.toml`, and the difficulty's in `difficulty.toml`.
- **Fire rules** (`src/game/player_weapons.cpp`):
  - No automatic fire for sidearm, rifle or launcher (`:252-253`).
  - LMG only when lying still (`:63, 258, 576, 621-649`, and again at `src/game/squad_combat.cpp:630`).
  - Launcher only when standing still (`:65, 247, 635, 646`).
  - Throw tuning (`:28-51`).
  - → **Done:** `automatic`, `stance`, and the throws in `shots.toml`.
- **Scopes**:
  - Reticle frames by aim mode 0-3 are `arisaka`, `k98`, `springfield`, `lee_enfield` (`src/game/interface_status.cpp:147-150`). Mask `sniper`, binocular frame `scope` (`:143-144`). → **Done** for a scope's own: `reticle`.
  - The "aim mode < 4 is a reticle" test is defined 7 times: `src/game/controls.cpp:3404`, `src/game/game_menu.cpp:95`, `src/game/player_weapons.cpp:56`, `src/game/equipment_screen.cpp:88`, `src/game/interface.cpp:89`, `src/game/interface_inventory.cpp:1270`, `src/game/squad_combat.cpp:1230`.
  - The weapon-stats display (zoom from tan 40°, the stat set) is **triplicated**: `src/game/controls.cpp:3697-3731`, `src/game/game_menu.cpp:1568-1595`, `src/game/interface_inventory.cpp:1249-1276`.
  - The weapon model's own FOV: 65° normal, 40° through the sights, 10° binoculars (`src/game/first_person_view.cpp:37-56`). The camera's aimed zoom is already per item: `C_ScopeComp::m_aimedFovFactor` (`src/game/player_controller.cpp:236`, `src/game/player_net.cpp:280`).
- **Ballistics** (`src/game/shots.cpp`):
  - Ricochet rules (`:633-639`); gravity 9.8 (`:653, 994, 1598`); maximum range 600 m (`:656, 997`). **Done:** `shots.toml`, but for the gravity of the blood drops (the last one).
  - Damage scale by what was hit: thin 0.5, human 1.0, car 0.1 (`:902, 940, 966`). **Done:** `explosions` in `shots.toml`.
  - Melee reach 1.2 and backstab reach 0.5 (`:2391-2464`). **Done:** `reach`, `backstab_reach`.
  - Explosion message 5 m / 1000 damage (`:2466-2474`), a minefield's. **Done:** `minefields` in `shots.toml`.
  - Names: flyby `e_incm%d.wav` (`:777`), `trace`/`shell3rd`/`shellFPV` (`:1765-1768`), decals `x_decal`/`x_expl`/`x_blood%02d` (`:1872-1882`).
- **Shot noise and frames** (`src/game/item_instances.cpp`): noise interval 1000 ms (`:60`), frame names `flash`, `shdum`, `blsdum`, `cardum`, `projectile`, `mag1-3` (`:335-600`).
- **Mounted weapons** (`src/game/seat_weapon.cpp:102-111`): recoil, disguise cost, turn rate, `GunShells`/`SHELL`.

---

## 6. Inventory rules

- **Container capacities**, defined in several places:
  - Head 4, hands 8, uniform 8, backpack 32 (`src/game/human_items.cpp:22-26`).
  - Belt 12, long gun 8 (`src/game/items.h:39-40`); `BELT_VOLUME 12` again at `src/game/profile_squad.cpp:34`.
  - Store slots 14/32 (`src/game/item_containers.cpp:147`, `src/game/loadout_presets.h:26-27`).
  - Preset sizes 13/31 (`src/game/equipment_screen.cpp:89`, `src/game/game_menu.cpp:114`).
- **The space formula** (size 0 → 1, else 2×size) appears 3 times: `src/game/items_module.cpp:89-93`, `src/game/equipment_panel.cpp:53-57`, `src/game/item_instances.cpp:124`.
- **Allowed containers** come from behaviour and size: `src/game/item_defs.cpp:592-653` (`GetAllowedContainers`, `GetInventoryGroup`). The "size 2/3 is a long gun" rule is repeated at `src/game/items_module.cpp:514, 858, 943, 1120, 1182`. → An allowed-containers bitmask and a group field per item.
- **Store pages** (`src/game/store_list.cpp:57-63`): group frames `GR_SmallWeapons`…`GR_Other` and their tab texts.
- **Campaign stock and replenishing**:
  - `src/game/game_menu.cpp:990-1026`: group 5 ×10, weapons +10 ammo.
  - `src/game/equipment_screen.cpp:1441-1502`: ammo and grenade formulas per round; an axis uniform limits auto-equip to axis items.
- **Substitute scoring** (when a preset item is missing): `src/game/equipment_screen.cpp:1128-1199` and `src/game/game_menu.cpp:1265-1331`, **with different weights**.
- **Supply box** (`src/game/supply_box.cpp:30-72, 183-202`): capacity, health, drop tuning, model and animation names. → **Done:** `supplies.toml`.
- **Activity props** `m_karty`, `m_bottle`, `m_cigarette` (`src/game/items_module.cpp:61`).

---

## 7. Damage, health, difficulty and progression

- **Hit zones** (`src/game/human_combat.cpp:312-363`): head ×5, arms ×0.2, legs ×0.33. A helmet has a 30% chance to let a hit through at ×5, otherwise ×0.2; it ignores `C_HeadgearComp::m_protection`. Three leg hits cripple a non-player (`:388-392`). → **Done:** `[hits]` in `soldiers.toml`, a helmet's rules in `items.toml`.
- **Difficulty**, in many places:
  - Enemy stat scaling in `src/game/human.cpp:779-801` `ApplyDifficulty`.
  - Damage to the player's side ×0.2/×0.4/×1.2 (`src/game/human_combat.cpp:295-307`).
  - Helmet exception on difficulty 1 (`src/game/human_combat.cpp:341-357`).
  - AI aim spread (`src/game/ai_combat.cpp:144-155`).
  - Recoil (`src/game/player_weapons.cpp:58-60`).
  - Direct hits ×4 on difficulty 1 (`src/game/shots.cpp:947-949`).
  - Saves limited at 3, none at 4 (`src/game/game_internal.h:49-52`, `src/game/game.cpp:416`, `src/game/game_save.cpp:77, 257`, `src/game/game_menu.cpp:48`).
  - No radar at 4 (`src/game/interface_compass.cpp:36`), no healing at 4 (`src/game/team.cpp:723`), no cheats at 4 (`src/net/net_console_vars.cpp:34`).
  - Defaults in `src/game/player_profile.cpp:54-57` and `src/game/profile.cpp:43`.
  - → **Done** but for the defaults: `difficulty.toml`, a table for each level.
- **Falls, breathing, bleeding**:
  - Falls: safe height 3 m, 240 hp/m, water 6 m (`src/game/human_locomotion.cpp:1361-1407`). → **Done:** `soldiers.toml`.
  - Breathing: gasp after 7.5 s, drowning after 30 s at 0.08 hp/ms (`src/game/human_movement_base.cpp:1329-1363`). → **Done:** `soldiers.toml`.
  - Bleeding (`src/game/human_combat.cpp:653-683`).
- **Stamina** (`src/game/human_controller.cpp:1379-1416`), dive cost 10 (`:73`). → **Done:** `soldiers.toml`.
- **Medkits**: heals first-aid % of health. The drain formula `((100-firstAid)*0.01+1)*health` is written 3 times (`src/game/human_controller.cpp:1443, 1476`, `src/game/player_controller.cpp:1193`). AI self-heal rules are in `src/game/squad_controller.cpp:537-565`. → The formula is in one place now (`soldier_tables::MedkitUse`), the self-heal rules are in `squad.toml`.
- **Interaction durations** (`src/game/human_controller.cpp:976-1209`), in ms: photo 2000, defuse 4000, plant 3000, pick up body 1500, lockpick `500 + 5000×(1−skill)`, heal 3000, cut wire 3900, lay mine 2000, tie up 5000, self-heal 3000, backstab 1000, disarm 4000. → **Done** for the times: `[actions]` in `soldiers.toml`. Animations and texts are still in the code.
- **Disguise**:
  - Loss: shot −30 and action −10 (`src/game/controller_internal.h:32-33`). Own copies at `src/game/seat_weapon.cpp:106` and `src/game/squad_combat.cpp:1425`; −30 when run over (`src/game/human_combat.cpp:642`).
  - Regain +0.5 per tick (`src/game/human.cpp:1093`); −1 while watched (`src/game/human_senses.cpp:168`).
  - Any allied-team item breaks the disguise (`src/game/human_combat.cpp:838-861`).
  - → **Done** for the numbers: `[disguise]` in `soldiers.toml`.
- **Experience and skill gains**:
  - `src/game/human_combat.cpp:565-591, 621`; marching and sneaking gains with their caps at `src/game/human.cpp:1122-1210`.
  - Lockpick +0.5 (`src/game/human_controller.cpp:794`), first aid +0.1 (`:1479`).
  - Vehicle kill +600 (`src/game/car_hits.cpp:367`), objective 1000/1500 (`src/game/game_rounds.cpp:516`).
  - → **Done:** `[experience]` and `[training]` in `soldiers.toml`.

---

## 8. AI: perception, combat, morale

- **Senses**:
  - Event lifetime, hit memory, dog sight 100 m / ±60°, human half-FOV 50°, squad 60° with ×1.3 range (`src/game/ai_senses.cpp:22-32`).
  - → **Done** in `ai.toml` and `squad.toml` for the fields of view, the ranges, the sound memory and the hearing rules.
  - Facing cones 0.7/0.94 (`src/game/ai_parts.h:79-80`).
  - Sound memory and hearing rules (`src/game/human_senses.cpp:21-261`); sound chapter → AI event mapping (`src/game/ai_senses.cpp:526-600`).
- **Target selection weights** (`src/game/ai_senses.cpp:137-150, 268-415`): watched 50, in arc +20, visible body 30/legs 10/head 10/arms 5, noisy +20, −20 per friend already firing. → **Done:** `[targets]` and `[gun_targets]` in `ai.toml`.
- **Visibility and stealth** (`src/game/human_combat.cpp:949-1007` `GetVisibility`): stance 100/70/50, pace multipliers and floors, alert boosts. → **Done:** `[visibility]` in `ai.toml`.
- **Aim and accuracy** (`src/game/ai_combat.cpp:95-176`): spread from skill, stance, speed, noise and carry mode. → **Done:** `[aim]` in `ai.toml`. Hit chance and its 0.05..0.95 clamp in `GetHitChance` (`src/game/ai_combat.cpp:730-764`), which nothing calls.
- **Grenade AI** (`src/game/enemy_controller.cpp:1020-1082`, `:100`): at least 10 s between throws, 40 s ÷ enemies in view, 10..50 m, cluster radius 10 m. → **Done:** `[grenades]` in `ai.toml`.
- **Enemy modes** (`src/game/enemy_controller.cpp:144-179, 393-396, 473-488`): aggressive, defensive and zombie post radii, alert ranges and times. → **Done:** `[aggressive]`, `[defensive]` and `[passive]` in `ai.toml`.
- **Morale**:
  - Thresholds 90/75/40/20 and per-event changes (`src/game/enemy_controller.cpp:137-140, 426-463, 564, 594`).
  - `GetMoraleGain` always returns 2 (`src/game/human.h:210`).
  - The sniper repeats the thresholds with `>` instead of `>=` (`src/game/sniper_controller.cpp:97-100, 228-230`).
  - → **Done:** `[morale]` in `ai.toml`, for both; the comparisons are as they were.
- **Surrender and fleeing** (`src/game/enemy_tasks.cpp:1003-1102`, `:27-31`). → **Done** for a soldier whose morale is broken: `[broken]` in `ai.toml`.
- **Inline thresholds**: about 50 distance and time literals across `src/game/enemy_tasks.cpp`, `src/game/enemy_combat.cpp` and `src/game/enemy_gunner.cpp`. Each has an explanatory comment. → **Done** in `ai.toml`: `[memory]`, `[search]`, `[fight]`, `[attack]`, `[guard]`, `[launcher]`, `[hide]`, `[gunner]`, `[fixed_gun]`, and `[sniper]` for `src/game/sniper_controller.cpp`. Still in the code: angles, how the places are compared, how often a soldier on his way checks (once a second), and 20..60 m for one without a weapon.
- **Fire timing**: `src/game/enemy_controller.cpp:919-935`, `src/game/enemy_gunner.cpp:372-379`, `src/game/scripted_controller.cpp:91, 859`. → **Done:** `[fire_wait]` in `ai.toml`, but for the scripted soldiers' 0.5 s.
- **Hit reactions**: a head hit (zone 11) knocks off headgear; a zone-3 hit has a 1 in 20 chance to drop an SMG, rifle or LMG. This is written twice: `src/game/ai_senses.cpp:624-649` and `src/game/player_controller.cpp:982-995`. → **Done** for the chance: `weapon_drop` in `soldiers.toml`.
- **Dog AI** (`src/game/melee_tracker_ai.cpp:450, 955, 977-985`, `src/game/melee_tracker.cpp:417-508`): bark timer, bite ranges. → **Done:** `[dog]`, `[dog_sight]` and `[dog_hearing]` in `ai.toml`. Still in the code: how much a hit on each part of a dog's body does (`HitDamage`, `src/game/melee_tracker.cpp`), how fast it turns, how it keeps at its master's side, and its short random wait after a noise.

---

## 9. Squad behaviour

- **Formations**: `src/game/formation_tables.inc:2-91` `FORMATION_TABLE[11][6][6]`, 11 types × 6 slots of offsets and directions. `SLOT_APART` 1.2 (`src/game/formation.cpp:23`). → **Done:** `formations.toml`.
- **Speech sentence IDs**:
  - Squad events in `src/game/squad_internal.h:19-29`, duplicated in `src/game/player_controller.cpp:132-135`.
  - Enemy 0x76/0x79/0x7A inline (`src/game/enemy_controller.cpp:437-454`).
  - Pain and death 0x73-0x75 (`src/game/human_combat.cpp:54-56`).
  - `speech.set` holds only the samples, not which event plays which sentence. → A speech-events file (event, sentence ID, cooldown). **Done** for the squad's times: `[speech]` in `squad.toml`. The numbers of the sentences are in the code.
- **Alerts, following, avoidance**:
  - Alert times and stimulus lifetimes (`src/game/squad_combat.cpp:245-300`).
  - Following (`src/game/squad_actions.cpp:936-953`).
  - Spacing and grenade dodge (`src/game/squad_movement.cpp:102-240`).
  - Release distance (`src/game/team.cpp:42`).
  - → **Done:** `[alerts]`, `[following]` and `[attention]` in `squad.toml`.
- **Squad commander**: cover search and door breach (`src/game/squad_commander.cpp:232-794, 1361-1376`). → **Done:** `[commands]`, `[move_to]`, `[cover]`, `[bounds]`, `[doors]` and `[ladders]` in `squad.toml`, the spacing in `formations.toml`.

---

## 10. Missions special-cased by name or number

These are the clearest cases of data living in code. Each one stops a new or renamed mission from getting the
behaviour.

| Where | Rule |
|-------|------|
| `src/game/human_movement.cpp:205-228` | Mission name prefixes. **Cold** (breath vapour): `Arcti`, `Norwa`, `Prole`, `Arden`, `Co_Ar`. **Variant 1**: `Bre`, `Co_Bre`, `Norway`, `Sicily1`, `Co_Sicily1`. **Variant 2**: `Prole`, `Bur`, `Co_Bu`, `Cze`, `Sicily2`, `Co_Sicily2`. **Climate / footprint brightness**: `Arctic1` 0.32/0.45, `Arctic3` 0.26/0.45, `Africa4` 1.0/0.45. Used by breath (`src/game/human_idle.cpp:225`), footprints (`src/game/human_movement_base.cpp:1137`) and face camouflage (`src/game/human_stains.cpp:579-586`). |
| `src/game/vehicle_effects.cpp:169` | No wheel dust or skid particles in campaign mission 8 (`Africa4`) |
| `src/game/campaign.cpp` (`C_Campaign::IsSoloMission`) | Campaign 0 missions 2 and 15 are one-soldier missions |
| `src/game/squad_menu.cpp:340, 775` | Campaign 0's first operation shows the selection screen |
| `src/game/squad_menu.cpp:19-28` | `g_operationMedalSoldiers[8][10]`: roster entries given the Defence Medal per operation |
| `src/game/campaign.cpp:76, 1323-1339` | Single mission 10 skips the equipment screen; the single-mission screen order is fixed |
| `src/game/campaign.cpp:74` | MP mission ID 2002 |
| `src/game/game_app.cpp:45-46, 762-766` | Last mission of each campaign (HD2 22, SS 7) |
| `src/game/main_menu.cpp:960-961, 1205-1206` | The tutorial is left out of the single-mission list |
| `src/game/game.cpp:418-421`, `src/game/game_save.cpp:79-81` | No quick save in campaign 0 mission 0 |
| `src/game/operation_end.cpp:26-41` | `g_operationEnds[20]`: background frame and history text per campaign × operation |
| `src/game/debriefing.cpp:202-289` | Medal rules apply to campaign 0 only, some by operation number |

→ **Done** for all of these but the multiplayer mission's ID and the order of the single mission's screens: what goes by the folder's name is in
`missions.toml`, what goes by a number in `campaigns.toml`. The last mission of each campaign is counted from the campaign's file.

**Two campaigns are assumed in places.** Any number of them loads, from `.gdt` files and from folders
(`Campaigns\<folder>\campaign.xml`: [Custom_Campaigns.md](Custom_Campaigns.md), `src/game/campaign_pack.cpp`), and the menu's mission lists count through all of them
(`C_Campaign::GetFirstMissionIndex`, `FindMissionIndex`). Those after the second have two buttons and screens of their own
(`DescribeCustomScreen` in `src/game/main_menu.cpp`). What `campaigns.toml` says, the cold and the camouflage
of the table above, and the recommended and required equipment (`miss_itm.def`: 30 missions for each of four campaigns) are the
game's own two campaigns' only; a folder's campaign has them in its file (`S_PackMission`, `S_PackOperation`).
Still not in it: the medals of an operation and of certain soldiers. The light on soldiers and footprints and a mission without the wheels'
effects are in `missions.toml` for a custom campaign too, by the mission's folder.

**Saved games of a custom campaign** (the third file on) go by its key, not its place: `gamedata02` for `Gamedata02.gdt`,
the `id` for a folder's.

| What | The game's own two campaigns | A custom one |
|---|---|---|
| After a mission | `CAM_<campaign><mission>.sav` (`LOW_`, `CAR_`) | `CAM_<key>_<mission>.sav` |
| Quick save | `CAM_quick.sav`, shared by the two | `CAM_<key>_quick.sav` |
| In the file | the campaign's index, the progress of both | chunk 0x4B0 with the key, first in chunk 1000; the index -1; its own progress |
| Mission number (chunk 2999) | through both campaigns | in the campaign |
| Progress, last quick saves | `profile.sav` | `campaigns.sav` in the profile's folder, by key, also of campaigns not installed |

`profile.sav` and the two campaigns' saved games are as the original writes them. A saved game whose campaign is not
installed is refused. Missions added at a campaign's end keep its saved games valid; put in between, they do not.

---

## 11. Animation, skeleton and frame names

- **Animation slot meanings** (**Done:** the names and numbers are once in `src/game/human_anim_ids.inc`; `animations.toml` changes the slots by these names, and has the lists of deaths, fidgets and reactions to hits, and the reloads. The heights and depths of climbing and landing are in `soldiers.toml`. Which animation belongs to which action, and what follows it, stays in the code: that is what the actions do):
  - `anim.sav` gives the names; the code gives the IDs their meaning.
  - `ANIM_STAND` 0x2D, `CARRY_ANIM_NONE` 0x5B and `ACTIVITY_NONE` 0x4B are each redefined in 7 files (`src/game/human_anim_mixer.cpp`, `human_anim_player.cpp`, `human_idle.cpp`, `human_locomotion.cpp`, `human_movement_base.cpp`, `human_visual.cpp`, `human_work.cpp`).
  - Named lists: `src/game/human_locomotion.cpp:83-115`, `src/game/human_idle.cpp:43-58`, `src/game/human_special_moves.cpp:39-43`, `src/game/human_movement.cpp:53-57, 98-144`.
  - Reload animation by projectile kind: `src/game/human_work.cpp:356-357`.
  - → Start with one shared header; later, a symbolic name per slot in `anim.sav` or a companion manifest.
- **Movement speeds**: `src/game/human_locomotion.cpp:258-272` `g_moveSpeeds[13][18]` (234 floats). Turn rates are at `:71-79`, and `TURN_SPEED_OTHERS` is duplicated at `src/game/human_movement.cpp:46`. Crowd `WALK_SPEED_SCALE` 1.4 (`src/game/human_crowd.cpp:32`). → **Done** for the speeds: `[speeds.<way>]` in `soldiers.toml`. The turn rates are still in the code.
- **Movement sounds**: `src/game/human_movement.cpp:955-988` `MOVEMENT_SOUND_FILES[20][6]`, about 40 `.wav` names with ranges.
- **Skeleton**:
  - `STANCE_DUMMY_NAMES[9]`, `HUMAN_JOINT_NAMES[25]` (`src/game/human_movement_base.cpp:37-46`).
  - A second joint list in a different order: `g_poseBoneNames[23]` (`src/game/human_weapon_pose.cpp:30-31`).
  - Rig parents, limits and stiffness (`src/game/human_weapon_pose.cpp:365-449`).
  - Grip dummies: `LWC`/`RWC` duplicated (`src/game/human_pose_seats.cpp`, `src/game/human_weapon_pose.cpp`), `LWS`/`RWS` in `src/game/seat_grips.h`.
  - `RANDOM_BONES[17]` and aim-point bones (`src/game/human_combat.cpp:122, 1031-1076`).
  - Explosion line-of-sight joints (`src/game/explosion_wave.cpp:24-26`).
  - Dog bones (`src/game/melee_tracker.cpp:829`).
  - → A skeleton/rig definition file.
- **Stains and camouflage**: texture names in `src/game/human_stains.cpp:359-374`. The splat and overlay images are compiled into the exe (`src/game/stain_images.inc`, `STAIN_SPLATS[11][256]`, `STAIN_OVERLAYS[9][4096]`) and could be texture files.
- **Facial morph timing**: `src/game/human_morph.cpp:56-64`, eye frames `Leye`/`Reye` (`:296-297`).

---

## 12. Materials and surfaces

Material IDs are indices into `hdmaterials.def`. The code gave some of them fixed meanings. **Done** for all of these but the fallback
materials and the helmet's material (12): they are values in `materials.toml`, by the names in the last column.

| Where | Material IDs | Meaning | In `materials.toml` |
|-------|--------------|---------|---------------------|
| `src/game/car_tables.cpp:174-188` | 0x30, 0x33-0x37, 0x40, 0x41, 0x5F | Tyre squeal and skid marks | `tyre_squeal`, `skid_marks` |
| `src/game/car_callbacks.cpp:76-80`, `src/game/rigid_body_step.cpp:222-224` | 0x1F, 0x20, 0x46 | Water | `water` |
| `src/game/car_callbacks.cpp:471-476` | 0x44, 0x45, 0x62 | Minefield (blows up under a wheel: radius 3, damage 5000) | `minefield` |
| `src/game/rigid_body_step.cpp:17-18` | 0x43, 0x55 | Tent canvas and paper always collide | `always_solid` |
| `src/game/air_attack.cpp:46` | 42, and 0x44 for the dust | Only deep sand shows strafing shots and dust | `strafe_shots`, `strafe_dust` |
| `src/game/surface_marks.cpp:39-53` | 13 entries | Footprint texture prefix (`s_` snow, `a_` sand, `d_` dirt, `b_` blood, `w_` wet) | `footprint` |
| `src/game/human_movement_base.cpp:1447-1477`, `src/game/human_movement.cpp:801` | 0x46 cold water, 0x47 fire, 0x5A barbed wire, 0x48 and 0x5D (swamp) deadly | Ground that hurts soldiers | `ground_damage`, `ground_damage_kind` |
| `src/game/melee_tracker_movement.cpp:1096-1104` | The same | Ground that hurts dogs, at other rates | `dog_ground_damage` |
| `src/game/human_movement_base.cpp:1141` | 0x29, 0x2A | Steps on sand raise dust | `step_dust` |
| `src/game/shots.cpp:572`, `:943`, `:1205`, `src/game/air_attack.cpp:216`, `src/game/game.cpp:721`, `src/game/room_acoustics.cpp:95` | 76, 77 | Borders of the level: 76 stops shots, 77 lets them pass | `border` |
| `src/game/shots.cpp:1232` | 62 | Glass: a grenade's touch destroys it | `fragile` |
| `src/game/shots.cpp:119` | 31-34, 41, 43, 62, 70 | A projectile that passes through makes the hit sound and effect | `pass_effect` |
| `src/game/human_pose_physics.cpp:77` | 0x0B-0x5F | How far bodies bounce: 0.5, 0.25, 0.75, else 1 | `body_bounce` |
| `src/game/room_acoustics.cpp:40` | 11-100 | OpenHD2's reverb: how much sound a wall swallows | `sound_absorption` |
| `src/game/human_locomotion.cpp:1128` | 0x27, 0x28 | Stone stairs count as level ground, in a flag that nothing reads | Not moved |
| `src/game/car_parts.cpp:43`, `src/game/car_hits.cpp:584`, `src/game/ladder.cpp:18`, `src/game/radio.cpp:120` | 0x42, 11, 25, 11 | Fallback materials | Named defaults |

Footprint limits (30 per human, 30 s life, fade, range) are at `src/game/surface_marks.cpp:60-73`. The car-surface
clamps and the no-materials defaults are at `src/game/car_tables.cpp:138-172`.

---

## 13. Vehicles

Per-car tuning already comes from the mission's parameter block (`C_Car::ReadProperties`, `ReadVehicleParams`).
**Done:** `vehicle_types.toml` has all sets of the original's missions. What remains in code:

- **Default parameter block** (`src/game/vehicle_setup.cpp:895-1020`): a complete 1.4 t car, used when no block is read. → Ship it as a default params file.
- **Model naming conventions** (`src/game/vehicle_setup.cpp:442-864`):
  - Dummies `AXIS*`, `BODY`, `EXHAUST*`, `SPECCOLL*`, `HEAD`, `BODYCOL*`, `DOOR<n>`, `WINDOW*`, `BALLAST*`, `SEAT*`, `WH<L|R><n>`, `CENTRE`, `SWHEEL`, `SMOKE_MOTOR`, `STRIP*`.
  - Hidden rules: at least 4 wheels and an even count; rim radius 0.8 × radius; door and window speeds.
- **Part types** by string match (`src/game/vehicle_parts.cpp:200-237, 408-474`): `[DEFORM BODY|BUMPER|LIGHT|SPZ|MIRROR|WING|DOOR|ROOF|STEPNEY|GLASS]`, lamp prefixes. Debris weights per part type are in `src/game/car_callbacks.cpp:325-345` (**Done:** `parts` in `vehicles.toml`). → A part-type registry.
- **Companion models**:
  - `DM<model>` damage model and `C<model>` wreck (`src/game/car_parts.cpp:62-108`, `src/game/car_mission.cpp:186`).
  - Camera dummies `camera3RD*`/`cameraFPV*` repeated in 5 files (`src/game/car_seats.cpp:23-24`, `src/game/submarine.cpp:48-49`, `src/game/car_mission.cpp:172`, `src/game/junkers88.cpp:751`, `src/game/camera_module.cpp:1854-1880`).
- **Sounds** (`src/game/vehicle_sounds.cpp:169-690`, `src/game/vehicle.cpp:534-545`): the rim sound `PNEU_PUNC.WAV` and its curves (**Done:** `vehicles.toml`), and several fixed ranges and timings that are not in the parameter block.
- **Damage and collision** (`src/game/car_callbacks.cpp:158-313`, `src/game/car_hits.cpp:249-454`, `src/game/car_net.cpp:621-658`): occupant damage factors, run-over threshold, wreck blast 5 m / 1000, charge fuse 15 s, debris. → **Done:** `vehicles.toml`. Still in the code: the push that a hit or a blast gives a vehicle, and the wreck's blast, which does nothing. It is for the actors in `g_blastActors`, and nothing in the original puts any there.
- **Rules** (**Done:** `vehicles.toml`):
  - Respawn 38 s and fuel 1000 (`src/game/car_mission.cpp:96, 116`).
  - 80 kg per occupant (`src/game/car_seats.cpp:88`).
  - Seat-weapon refill 30 s, drivable/bail-out uprightness (`src/game/car_update.cpp:145, 354, 381`).
- **Level of detail**: simulation distances (`src/game/car_update.cpp:248-266`) and the emitter pool of 30 (`src/game/car_effects.cpp:89`).
- **Lamps**: projector and spot parameters written twice (`src/game/vehicle_parts.cpp:117-141` and `:351-380`), then overridden in `src/game/car_mission.cpp:140`.
- **Physics constants**:
  - Fall cut-off −85 m/s in both `src/game/vehicle_update.cpp:43` and `src/game/rigid_body.cpp:27`.
  - Gravity 9.81 in `src/game/physics.cpp:141, 441`, `src/game/physics_box.cpp:13` and `src/game/junkers88.cpp:1254`, but 10 in the car default block.
  - Rigid-body presets (`src/game/rigid_body.cpp:22-312`, `src/game/rigid_body_step.cpp:21-38`); debris life (`src/game/debris.cpp:9-11`).
- **Camera** (`src/game/camera_module.cpp`):
  - Turn speeds, FOVs, distances and free-look limits per actor type (`:171-1640`).
  - Only part of this is in `gamecam.set`. → **Done** for the turn speeds, the free look in vehicles, the weapon's field of view and the shaking: `cameras.toml`, which can change the views of `gamecam.set` too. What differs by the type of the vehicle is still in the code.
- **Whole hardcoded vehicle types**:
  - Submarine (`src/game/submarine.cpp:35-60, 191-253`).
  - Bike (`src/game/bike.cpp:31-49, 231-293`).
  - Train frames and sounds (`src/game/train.cpp:39-48, 333-360, 493-527`).

---

## 14. Aircraft, fire support and other actors

- **Junkers 88** (`src/game/junkers88.cpp`):
  - Part-name tables (`:69-89`), fighter model `la_Bf109Canyon` and cutscene 31 (`:63-64`).
  - Animation and frame names (`:292-1970`), damage stages, sounds (`:473-478`).
  - Radio chatter: 6 groups of about 46 dubbing sample IDs (`:368-386`).
- **Air attack** (`src/game/air_attack.cpp:46-70, 353-408`): 25 tuning constants (**Done:** `planes.toml`, but for how it rolls, banks and levels out), frame names, `motor%d.wav`/`kul_d%d.wav`. These sound patterns are duplicated in `src/game/junkers88.cpp:1806-1813`.
- **Heavy fire support**:
  - Air kind defaults duplicated: `src/game/heavy_fire_support.cpp:151-155` and `src/game/heavy_fire_support.h:43-47`.
  - Artillery fully hardcoded: 7000 ms, 20 shells, 20 m (10 m after the first), 1000 damage (`C_ArtilleryStrike` in `src/game/heavy_fire_support.h`, `SHELL_RANGE` in `src/game/heavy_fire_support.cpp`).
  - Speech files `90005600`… (`src/game/heavy_fire_support.cpp:38-44`).
  - → **Done** but for the speech: `fire_support.toml`, also for `airsupport.tbl`'s kinds.
- **Doors, physics objects, barrels, ladders**:
  - Door auto-close and handle frames (`src/game/door.cpp:53-66, 627-628`).
  - Frame property keywords `phobj`, `sightstop`, `tree`, `break<model>` with default `plotdira` (`src/game/physics.cpp:849-879`).
  - Physics door (`src/game/physics_door.cpp:18-22, 284-395`), barrel (`src/game/barrel.cpp:55-64, 432`), ladder (`src/game/ladder.cpp:20-23, 258-279`).
- **Fauna**:
  - Birds are found by the name substring `ptacekletacek` (`src/game/birds.cpp:64-176`).
  - Fish model `ryba` and 18 constants (`src/game/fish.cpp:33-52`).
  - Fowl generator (`src/game/fowl_generator.cpp:46-52, 207`).
- **World and scene conventions** (`src/game/geffects.cpp`):
  - Sun `mirasun`, ambient sound frames, `MP_Lightning`, `lensflare`, shadow model `s<model>`/`shdpuppet`.
  - Rain timing (`:31-1343`).
  - Default human model `NA01`, duplicated at `src/game/spawn_point.cpp:45` and `src/game/geffects.cpp:1395`.
- **Multiplayer zone** (`src/game/mp_zone.cpp:38-47, 152`): flag `vlajka`, capture 5 / neutralize 2 points, team points per ms. Item respawn 15 s (`src/game/actors_module.cpp:96`).
- **Other**: clock hands `hour`/`min`/`sec` (`src/game/clock.cpp:13-60`); destructibles' sound chapter and hit points (`src/game/versions.cpp:33-86`); scorch texture `x_expl00.tga` (`src/game/ts_explosion.cpp:71`); clouds `clouder.tga`/`clouder2.tga` (`src/game/volumetrics.cpp:652-653`).
- **Actor display-name text IDs**: car 0x1BF0, ladder 0x1BF2, switch 0x1BF3, submarine 0x1BF4, radio 0x1BF8.

---

## 15. Particle effect IDs

Code refers to `effects.def` and `effects_car.def` entries by index.

- **Explosion triple `{0x2B, 0x30, 0x31}`**: `src/game/car_callbacks.cpp:474`, `src/game/heavy_fire_support.cpp:47-49`, and as `g_messageExplosionEffects` in `src/game/shots.cpp:49`.
- **Rain**: drop 0x2C and ring 0x2D (`src/game/geffects.cpp:43-44`). The same IDs are the only effects that keep running while paused (`src/game/particles.cpp:65-66, 1194`). Splash 0x2D again in `src/game/rigid_body_step.cpp:30`. → A "runs while paused" flag in `effects.def`.
- **Other fixed IDs**:
  - Wreck fire 0x60 and smoke 0x5F (`src/game/car_parts.cpp:39-40`).
  - Plane smoke 0x10, twice (`src/game/junkers88.cpp:58`, `src/game/air_attack.cpp:47`).
  - Ju88 crash 0x67/0x68.
  - Air-attack bullet 4 and dust 0x3B.
  - Flare sparks 23 (`src/game/shots.cpp:47`).
- **Limits**: 500 quads and 500 particles (`src/game/particles.cpp:57-58`).

→ **Done** for the effects: `effects.toml` has a name for each, and the list of those that run while paused. The limits are still in the code.

---

## 16. Campaign, roster, ranks and medals

- **Ranks**: `g_rankExperience[7] = {10000, 25000, 50000, 80000, 115000, 160000, 210000}` (`src/game/debriefing.cpp:13`). → **Done:** `[ranks]` in `soldiers.toml`.
- **Rank and medal texts and frames**:
  - Rank texts: `src/game/profile_roster.cpp:14-25`, `src/game/game_menu.cpp:174-176`, `src/game/interface_info.cpp:54-55`, `src/game/game_app.cpp:39`.
  - Debriefing frames: medals `DSO`…`BURMA_STAR`, ranks `rank_private`…`rank_major` (`src/game/debriefing_screens.cpp:200-208`).
  - Medal frames also at `src/game/squad_menu.cpp:507-520`.
- **Medal award rules** (`src/game/debriefing.cpp:186-289`): by operation number, XP thresholds (>14999, >11999, >10999, >9999, >8999) and two unidentified profile counters. Campaign 0 only. → **Done** for the operations: `medals`, `without_medals` and `medal_soldiers` in `campaigns.toml`; the thresholds are `[medals]` in `soldiers.toml`.
- **Roster progress** (`src/game/debriefing.cpp:313-400`): stat cap 100, random share 60-140% for the first 30 soldiers (**done:** `[ranks]` in `soldiers.toml`). `ROSTER_LIMIT` 30 is defined separately in `src/game/debriefing.cpp:36` and `src/game/squad_menu.cpp:43`.
- **Stats and skills**:
  - Default soldier stats `{800,80,80,80,80,80,50,30,20,50,0,80}`, duplicated: `src/game/profile_squad.cpp:37`, `src/game/game_menu.cpp:106`. Spawn point has its own copy (`src/game/spawn_point.cpp:56-58`).
  - Hero stats screen: English `SKILL_NAMES[18]` and `SKILL_BASES[18]` (`src/game/hero_stats_menu.cpp:43-56`).
  - MP rank stat scale 0.03 and stat maximum 100 (`src/game/profile_roster.cpp:53-54`).
- **Faces**: default names and texture rule `x_f_` → `e_f` (`src/game/profile_roster.cpp:118-187`).

---

## 17. Menus, HUD and text

- **Every menu is built in code**: `S_MenuDesc::AddScreen`, `AddControl(frameName)`, `AddDescMessage(…, style, textId)`. See `src/game/main_menu.cpp:255-354`, `src/game/game_menu.cpp:481-484`, `src/game/debriefing.cpp:157-159`, `src/game/squad_menu.cpp:338-341`, `src/game/options_handler.cpp:115-117` and others. This is the largest single block of layout data. → A menu description file per screen. Where a control is, is data already: the frame of its name in the menu's model. What is in the code is which controls a page has and what each does, and the code finds them by their place in that list. So such a file is only useful once a mod can add what a new control does.
- **Text styles**: `DEFAULT_STYLES[90]` (`src/game/text_style.cpp:9-100`), used everywhere by bare index. → **Done:** `text_styles.toml`, by the numbers, with the styles of the scores, the credits and the server's page.
- **Text IDs**: written as raw hex in nearly every UI file. The strings themselves are loaded from text files. → A generated header of named text keys.
- **English strings that are never localized**:
  - `SKILL_NAMES` (`src/game/hero_stats_menu.cpp:46-49`).
  - `"Reading Data from server ..."` (`src/game/main_menu.cpp:1679`).
  - `"Exit Game"` (`src/game/session_menu.cpp:136`).
  - `"-unnamed-"` (`src/game/loader_screen.cpp:280`).
  - Default preset names (`src/game/loadout_presets.cpp:34-47`, including the original typo "Deadmatch").
- **HUD tables**:
  - Signals menu pages, 11×10 for single player and multiplayer (`src/game/interface_signals.cpp:106-152`). They stay in the code, which switches entries off by their places.
  - Command-map buttons, hints, keys and colours (`src/game/interface_command.cpp:64-232`).
  - Scoreboard layout `STYLE_TABLE[73]` (`src/game/interface_info.cpp:79-168`). → **Done:** `[scores]` in `text_styles.toml`.
  - Compass frames (`src/game/interface_compass.cpp:27-33`).
  - Member-panel thresholds: health 50, medic first aid 40 (`src/game/interface_members.cpp:45-47`).
  - `gameinterface` model and `button.wav` (`src/game/interface.cpp:205, 245`).
- **Options and loader**:
  - Detail frames and key groups (`src/game/options_handler.cpp:75-117`).
  - Loader stage weights and texts (`src/game/loader_screen.cpp:21-90`).
  - Fonts per language (`src/game/font.cpp:213-356`, partly in `FontConfig.hxml`).

---

## 18. Multiplayer and network

- **Three sets of MP defaults that disagree** (**Done:** `multiplayer.toml` has the first two and all limits; the third was never seen, since the rules' own values take its place):
  - `src/game/mp_settings.cpp:130-152` `Reset()`, e.g. point limit 20, round count 3, warmup 30, respawn 10.
  - `src/game/mp_game_setup.cpp:39-44` `DEFAULT_RULES[4]`, one per game type.
  - `src/game/main_menu.cpp:2082-2101`, the server option rows with their own defaults and ranges, e.g. frag limit 500, round count 5, warmup 10, respawn 20.
  - → One MP rules file: default, minimum, maximum per rule and per game type.
- **Port 11001** (**Done:** `multiplayer.toml`), written 3 times: `src/game/mp_settings.cpp:18`, `src/game/mp_game_setup.cpp:46`, `src/game/main_menu.cpp:3347` (as a string).
- **Game-type names in four tables that don't match**:
  - `src/game/mp_settings.cpp:262-267` (`deathmatch`, `occupation`, `objectives`, `cooperative`).
  - `src/game/mp_game_setup.cpp:27-29` (`deathmatch`, `hd2multiplayer`, `teamplay`, `cooperative`).
  - `src/game/main_menu.cpp:1965` (`gr_mp_*` frames).
  - `src/net/net_console_commands.cpp:89-97`.
  - Text IDs in `src/game/mp_text_ids.cpp:8-11`.
  - → One game-types table.
- **Round timing** (`src/game/game_rounds.cpp:30-1296`): score broadcast 5 s, intermission 5 s, round-over 4 s, respawn waves, late-joiner spectating after 30 s, wipe-out bonus 2. → **Done:** `[rounds]` and `[points]` in `multiplayer.toml`, with the points for kills, zones and ranks. In single player: `end_wait` in `missions.toml`.
- **Master server** (**Done:** the names and ports are `[master_server]` in `multiplayer.toml`, for the server list and the heartbeats. The GameSpy name, key and ID stay in the code: they say which game it is):
  - GameSpy name, key and ID (`src/net/gamespy.h:89-91`); ports 27900/28910; host patterns `%s.master.openhd2.org` (heartbeats), `%s.ms%d.openhd2.org` (the server list: `hd2.ms14`); the original's were under `gamespy.com` (`src/net/gamespy_qr2.cpp:22, 178`, `src/net/gamespy_browser.cpp:15-17, 811`).
  - **`g_sbMasterOverride` existed** (`src/net/gamespy_browser.cpp:810-811, 1477`) but was never set, and the heartbeats (`gamespy_qr2.cpp`) did not read it.
- **Dedicated-server restart** (`src/net/net_autorestart.cpp:19-25`): pipe and mutex names, exe name, intervals.
- **Console cheats** (`src/net/net_console_vars.cpp:36-86`): the handlers belong in code; the amounts (`GIVEN_AMMO` 6, `GIVEN_THROWN` 5) and the item name table could be data.

---

## 19. Sound, music and movies

- **Sound chapters and groups**:
  - Chapter names `DEFAULT_CHAPTER_NAMES[14]` (`src/game/sound_table.cpp:33-37`).
  - Code refers to groups by number: engine noise 0x2B (`src/game/car_update.cpp:397`), photo 0x2E (`src/game/interface_overlays.cpp:51`), destructibles chapter 7, submarine groups (`src/game/submarine.h:117-121`).
  - → Named sound groups.
- **Music cues**:
  - Menu 0 (`src/game/menu_state.cpp:446-450`); won 1 / lost 2 (`src/game/debriefing_screens.cpp:269`); soldier died 7 (`src/game/human_internal.h:27`).
  - Credits 37, twice (`src/game/video_state.cpp:26`, `src/game/menu_state.cpp:320`).
  - Fades 2000/4000 (`src/game/game.cpp:638-639`, `src/script/script_vm.cpp:1029`).
  - → **Done:** `music.toml`.
- **Movies**:
  - Intro logos `Logo1..3.bik`, `Intro.bik`, `credits.bik` (`src/game/game_app.cpp:201-545`).
  - Movie list `MOVIES[17]` (`src/game/profile_misc.cpp:30-37`).
  - Credits intros (`src/game/video_state.cpp:40`); behaviour picked by file-name prefix `credits`/`Outro2`/`D_Outro` (`:89-91`).
  - → **Done:** `films.toml`. `CREDITS_INTROS` is never used.
- **Subtitles**: display time `strlen × 200 ms` with minimums, box position, `NOSUB` marker (`src/game/quick_messages.cpp:61-279`). Subtitle style written twice (`src/game/quick_messages.cpp:109`, `src/game/video_state.cpp:32`). → **Done:** `[subtitles]` in `films.toml`, the style 8 in `text_styles.toml`.
- **Mixer**: fade-in, damping and ducking values (`src/game/sound_module.cpp:30-35, 312-1311`). → **Done:** `music.toml`.
- **Train, aircraft, fire-support sound names**: see §13 and §14.

---

## 20. Controls, options and paths

- **Default key bindings**: `DEFAULTS_ARROWS[92]` and `DEFAULTS_WASD[92]` (`src/game/key_bindings.cpp:76-263`), with reserved keys and text tags (`:20-71`). → **Done:** `keys.toml`.
- **Default options**: detail matrix, volumes, mouse, crosshair, subtitles (`src/game/player_profile.cpp:75-81, 277-296`). → **Done:** `options.toml`.
- **Archives and paths**:
  - Archive mount list of 16 `.dta` files and data directories (`src/game/app.cpp:238-279`).
  - Save-file name patterns (`src/game/profile.cpp:278-311`).
  - Registry key and version (`src/game/profile.cpp:40-48`).
  - `HumanStore.def` path in 6 files.
  - `game.cfg` keys (`C_GameConfig`, `src/game/profile_misc.cpp`; the portable builds: `[Game]` of `settings.ini`).
- **Mission camera**: near 0.1, far 500, FOV 80° (`src/game/mission_loader.cpp:206-208`).

---

## 21. Scripting tables (keep in code)

`src/script/script_tables.cpp` holds about 250 command definitions, 33 functions and about 195 keywords,
generated from the exe by `_re/tools/gen_script_tables.py`. The names must match the shipped `.scr` files and the
opcode handlers, so they are bound to the code. Only the help strings and editor colours could be external. No
mission-name special cases were found in `src/script/script_functions.cpp` or `src/script/script_vm.cpp`.

---

## 22. Duplicates to merge first

Collecting each of these into one named constant or table is safe, keeps behaviour the same, and is the
natural first step before any loading from files.

| Value | Copies |
|-------|--------|
| Silenced weapon IDs 7/0x16/0x104 | **Done** (§3). Were in 8 files |
| Panzerfaust 0x26, aqualung 0xE7, camera 0xE5 | **Done** (§3) |
| Reticle aim-mode limit 4 | 7 files (§5) |
| Weapon-stats display (tan 40°) | `src/game/controls.cpp`, `src/game/game_menu.cpp`, `src/game/interface_inventory.cpp` |
| Substitute scoring | `src/game/equipment_screen.cpp`, `src/game/game_menu.cpp` (different weights) |
| Burst tables | **Done:** `items.toml`, still with different values. Were `src/game/enemy_controller.cpp`, `src/game/squad_combat.cpp` |
| Morale thresholds | **Done:** `ai.toml`. `src/game/enemy_controller.cpp` (`>=`) and `src/game/sniper_controller.cpp` (`>`) still compare differently |
| Squad sentence IDs | `src/game/squad_internal.h`, `src/game/player_controller.cpp` |
| Hit drop rules (helmet, gun) | `src/game/ai_senses.cpp:624-649`, `src/game/player_controller.cpp:982-995` |
| Medkit drain formula | **Done:** `soldier_tables::MedkitUse`. Was in `src/game/human_controller.cpp`, `src/game/player_controller.cpp` |
| Disguise costs | **Done:** `soldiers.toml`. Were in `src/game/controller_internal.h`, `src/game/seat_weapon.cpp`, `src/game/squad_combat.cpp`, `src/game/human_combat.cpp` |
| Anim IDs 0x2D/0x5B/0x4B | 7 files (§11) |
| Joint name lists, grip dummies | `src/game/human_movement_base.cpp`, `src/game/human_weapon_pose.cpp`, `src/game/human_pose_seats.cpp` |
| Long-gun hang offsets | `src/game/human_equipment.cpp`, `src/game/menu_soldier.cpp` (slightly different) |
| Aqualung attach joints | `src/game/human_equipment.cpp`, `src/game/menu_soldier.cpp` |
| Container sizes (belt 12 etc.) | `src/game/items.h`, `src/game/profile_squad.cpp`, `src/game/human_items.cpp`, `src/game/item_containers.cpp`, `src/game/loadout_presets.h` |
| Space formula | `src/game/items_module.cpp`, `src/game/equipment_panel.cpp`, `src/game/item_instances.cpp` |
| Default soldier stats | `src/game/profile_squad.cpp:37`, `src/game/game_menu.cpp:106`, `src/game/spawn_point.cpp:56` |
| Default human model `NA01` | `src/game/spawn_point.cpp:45`, `src/game/geffects.cpp:1395` |
| Gravity / fall cut-off | `src/game/physics.cpp`, `src/game/physics_box.cpp`, `src/game/junkers88.cpp`, `src/game/vehicle_update.cpp`, `src/game/rigid_body.cpp` |
| Explosion effect triple | **Done:** `effects.toml`. Was in `src/game/car_callbacks.cpp`, `src/game/heavy_fire_support.cpp`, `src/game/shots.cpp` |
| Camera dummy names | 5 files (§13) |
| Air-support defaults | **Done:** `fire_support.toml`. Were in `src/game/heavy_fire_support.cpp`, `src/game/heavy_fire_support.h` |
| MP defaults, port 11001 | **Done:** `multiplayer.toml` (§18) |
| Game-type names | §18 |
| Music credits cue 37 | `src/game/video_state.cpp`, `src/game/menu_state.cpp` |
| `HumanStore.def` path | 6 files |

---

## 23. Inconsistencies found along the way

These are not data-extraction tasks. They are worth knowing before anything is unified, because merging the
copies means choosing one value. The port reproduces the original here, so these are presumably the original's
own inconsistencies; confirm against the exe before "fixing" any of them.

- **`game.cfg` parental-lock key**: read as `PARENTLOC`, written as `PARENTLOCK` (`C_GameConfig`, `src/game/profile_misc.cpp`).
- **MP defaults**: three sets with different values (§18).
- **Game-type keywords**: four tables that don't match (§18).
- **Burst tables**: enemy and squad tables differ in values and in index (behaviour vs carry mode).
- **Morale comparisons**: the enemy uses `>=`, the sniper `>`.
- **Long-gun hang offsets**: differ slightly between the soldier in the world and the menu soldier.
- **Gravity**: 9.81 for physics objects, 9.8 for shots (`shots.toml`), 10 for the default car.

---

## 24. Suggested approach

1. **Name and gather.** Merge the duplicates in §22 into one header per area (`item_rules.h`, `ai_tuning.h`, …). Behaviour is unchanged, and every value then has one home.
2. **Use the data that already exists** (§25). **Done.** These ID tests are replaced by fields the game already loads,
   with the same result on Sabre Squadron's `items.ver` (each checked):
   - silencer → `m_attachment == 2` (items 7, 22, 260);
   - aqualung → backpack subtype 2 (item 231 only);
   - "is a support radio" → backpack subtype 1 (items 243, 244; which kind of support still needs data);
   - wire cutter → behaviour 19 (item 59 only);
   - Panzerfaust (single-use) → launcher with no ammo item (item 38 is the only behaviour-6 item with ammo item -1).
   Other existing fields would change the game if read. For example, the melee ideal ranges (2, 0.7) are not the
   fixed 1.2 m reach, and headgear protection (350, 100, 10) has no stated mapping to the helmet rule.
3. **Add sidecar files instead of changing the shipped formats.** For example: an `items_ext` file keyed by item ID (holster slot, disposable, recoil, AI ranges); `holsters`; `mission_props`; `difficulty`; `mp_rules`. The original executable and existing tools keep working on the stock tables. The port reads the sidecar if it exists, and **its built-in defaults equal today's hardcoded values**, so a missing file plays exactly as now. That keeps the port's parity with the original testable.
   **Done** for all of §25.4 but its last list:
   [Data_Tables.md](Data_Tables.md) has the format, and how to add a table. §25.4 says what is left.
4. **Key by name, not index.** Where data refers to models, effects, sound groups or animation slots, prefer names (`explosion_large`, `ANIM_STAND`) to indices, so new entries can be inserted without renumbering.
5. **Leave in code:**
   - Script opcode and function tables (§21).
   - Chunk IDs and file layouts.
   - Network protocol and GameSpy cipher.
   - Control-ID bit encodings.
   - The physics solver's internal constants, unless a designer actually needs them.

---

## 25. What the existing data can already compute

Every hardcoded value falls into one of four groups, depending on whether something the game already loads can
replace it. Groups 1 and 2 were checked against Sabre Squadron's `Tables\items.ver` and `Tables\hdmaterials.ver`
(the items with the table editor's `Hd2Tables` library).

"Same result" means the same on the stock tables. A modded table could still behave differently, so even
group 1 changes behaviour in principle and belongs with the other modernization work, not on `main`.

### 25.1 Computable from existing data, same result on the stock tables

**Done** for all below: `item_defs.cpp` has the tests.

| Hardcoded value | Existing field | Stock data |
|-----------------|----------------|------------|
| Silenced weapons 7, 22, 260 (§3) | `C_AnimatedItemDef::m_attachment == 2` | Exactly items 7, 22 and 260 |
| Aqualung 231 | `C_BackpackComp::m_subtype == 2` | Only item 231 |
| "Is a support radio" (243, 244) | `C_BackpackComp::m_subtype == 1` | Only items 243 and 244 (which support each calls still needs data) |
| Wire cutter 0x3B (`src/game/squad_commander.cpp:53`) | Behaviour 19 | Only item 59; the rest of the code already uses the behaviour |
| Single-use launcher 0x26 (5 files) | Behaviour 6 with ammo item -1 | Only item 38; the Bazooka (206) and Panzerschreck (205) have ammo items |

Already computed from data, with only the asset names fixed (no change needed): backpack `bigbag`/`smlbag` from
max weight; headgear `helm`/`brig`/`lod` from headgear type; `sm`/`me`/`lo`/`panzer` and the store groups from
behaviour; which headgear counts as a helmet (headgear type 0).

### 25.2 Existing data could drive it, but the game would change

**Done** for the items: reach, helmets and recoil are values of their own in `items.toml`, at the original's numbers, so nothing
changes. **Done** in the same way for the materials, in `materials.toml`, and
for the AI's ranges and bursts, in `items.toml`.

| Hardcoded value | Existing field | Why it is not the same |
|-----------------|----------------|------------------------|
| Melee reach 1.2 m (`src/game/shots.cpp:2391-2464`) | `C_MeleeComp::m_idealRange` | Knives store 2, empty hands 0.7 |
| Helmet: 30% through at ×5, otherwise ×0.2 (`src/game/human_combat.cpp:341-357`) | `C_HeadgearComp::m_protection` | Values 350 (20 helmets), 100 (1 helmet), 10 (caps); no stated mapping to the rule |
| AI ranges, bursts, recoil by behaviour (§5) | `C_FirearmComp` ideal range and damage falloff | Different numbers; reading them would rebalance combat |
| Water materials 0x1F, 0x20, 0x46 | Footstep sound 6 (water) | Would also catch swamp (93) and material 100 |
| Minefield materials 0x44, 0x45, 0x62 | Material names ("Minové pole", "minove pole") | Matches, but only through Czech display names |

### 25.3 Needs new fields in an existing file

Nothing stored separates these cases. **Done** for all below: `items.sav`'s in `items.toml`, `hdmaterials.def`'s in
`materials.toml`, `effects.def`'s in `effects.toml`, the campaigns' in `campaigns.toml` and `missions.toml`, the others in `cameras.toml`,
`fire_support.toml` and `vehicles.toml`. Still in the code is what the camera does by the type of the vehicle.

- **`items.sav`**:
  - **Holster slot.** The German (61) and Japanese (63) grenades get slots 7 and 8; the British ones (60, 62) get 6. Only an accidental mix of team and fuse time tells them apart. The same goes for the clam bomb and magnetic mine (slot 10) vs the explosives bag (slot 11) vs dynamite and mines (slot 9), and for the two medkits (12, 13).
  - **The "ID below 0xEF gets slot 5" rule.** It leaves out the Sabre Squadron weapons G43 (262), MAS 36 (263) and Panzerschreck (264), so no behaviour test reproduces it.
  - **Mine trigger** (humans or cars). Items 70 and 71 differ only in damage (2500/25000) and radius (5/8).
  - **Camera (229) vs compass (9).** Both are behaviour 18 with no component; only the model differs.
  - Which support a radio calls; signal-pistol flare shots (261).
  - **"No headgear" for uniform 0x79 (EN06).** Twelve other uniforms also have headgear item -1.
  - Recoil, full-auto, prone-only and stationary-only, and the reticle frame name per scope.
- **`hdmaterials.def`**:
  - **Tyre squeal and skid marks.** Roads, rock, concrete and paving share footstep sounds with walls and stairs.
  - Water, minefield, always-solid and strafe-dust flags.
  - **Footprint kind.** Snow material 91 has no snow footstep sound.
  - Side note: 0x62 is past the table's end in the base game's `.def` (98 materials). Sabre Squadron's `.ver` has 101, and 0x62 is "Tráva 3 (minove pole)", a minefield grass.
- **`effects.def`**: a "runs while paused" flag, and names for the effects code uses by index (§15).
- **Campaign `.gdt`**:
  - Per-mission flags: solo, no equipment screen, hidden from single missions, no wheel effects.
  - Per-operation medal soldiers and end screens.
  - The last mission of each campaign. (No field was needed: it is counted.)
- **`gamecam.set`, `airsupport.tbl` and the vehicle parameter block**: per-vehicle camera entries, artillery, the rim sound and its curves.

### 25.4 Needs new files

No table of the original holds anything like these:

- **Holster sets per uniform model. Done:** `holsters.toml`. Nation and set index are not in the uniform defs; their team is only allied, axis or all.
- **Per-mission climate, cold weather and camouflage set. Done:** `missions.toml`. No field is known; whether something like "the scene uses snow materials" could stand in has not been checked.
- **Difficulty rules. Done:** `difficulty.toml`.
- **AI perception, morale and tuning; squad weapon preferences; formations. Done:** `ai.toml`, `squad.toml` and `formations.toml`, with the squad
  commander, but for the numbers of the sentences they say (§9) and what is left of the dogs (§8).
- **Human tuning:** body-zone damage, movement speeds, stamina, interaction times, progression, ranks and medals. **Done:** `soldiers.toml`.
- **Vehicles' damage and rules, bullets and throws, attacking planes** (§5, §13, §14). **Done:** `vehicles.toml`, `shots.toml` and `planes.toml`.
- **Multiplayer rules:** the defaults and the limits, rounds, points and ranks (§18). **Done:** `multiplayer.toml`, with the master server.
- **Animation numbers, reloads and reactions to hits** (§11). **Done:** one list in the code, and `animations.toml`.
- **Supply boxes** (§6). **Done:** `supplies.toml`.
- **Music and films** (§19). **Done:** `music.toml` and `films.toml`.
- **Text styles, default keys and options** (§17, §20). **Done:** `text_styles.toml`, `keys.toml` and `options.toml`.

Still in the code:

- Which controls each page of the menus has, and the HUD's own tables (§17).
- The names of the game types (§18), and sound groups that the code calls by number (§19).
- The skeleton: names of joints and dummies (§11).

---

## 26. What OpenHD2 added

The sections above are the original's data. OpenHD2's own features brought more. This section was made on 26 December 2026 from all changes
to the code since the commit above: the pull requests up to number 90, and the commits made without one. The names are those of the code on
that day.

### 26.1 By item number

**Done:** both are in `items.toml`.

| What | Pull request | Now |
|------|--------------|-----|
| **Front sights** (`FRONT_SIGHTS`, `first_person_view.cpp`): 22 weapons, how far the front sight is from the eye, and how far the weapon tilts (`SightsTilt`) | [4](https://github.com/RellHaiser/OpenHD2_game/pull/4) | `front_sight` and `sight_tilt` of an item's `scope` |
| **Empty hands** (`ITEM_EMPTY_HANDS` 65, `knife_takedown.cpp`): the one item of the knives' behaviour that no takedown is done with | [13](https://github.com/RellHaiser/OpenHD2_game/pull/13) | `takedown` |

### 26.2 Still in the code

Most are the tuning of one feature. They matter when the original's value they follow becomes data: then both have to read the same place.

| What | Pull request | Goes with |
|------|--------------|-----------|
| **Reach of co-op actions**: 3.5 m, 1.8 m up or down, written three times (`LATE_REACH` and `LATE_HEIGHT` in `carry_bodies.h`, `prisoners.h`, `coop_disguise.h`). It is the action menu's 1.8 m (`REACH`, `interface_rollmenu.cpp`) and the delay's share | [14](https://github.com/RellHaiser/OpenHD2_game/pull/14), [17](https://github.com/RellHaiser/OpenHD2_game/pull/17), [18](https://github.com/RellHaiser/OpenHD2_game/pull/18) | Interactions (§7). Merge the three first |
| **Knife takedown**: reach 1.4 m, height 0.6 m, angles (cosine 0.8), and the server's allowance (`knife_takedown.h`) | [13](https://github.com/RellHaiser/OpenHD2_game/pull/13) | Melee rules (§5) |
| **Compass in network games** (`net_compass.cpp`): sight factor 1.4 and cosine 0.5, and when a deafened soldier hears a sound (251 ms, 0.7). **Done:** both read `ai.toml`, as single player does. The radar of a difficulty level is **done**: `radar` in `difficulty.toml` | [30](https://github.com/RellHaiser/OpenHD2_game/pull/30) | Perception (§8) |
| **Limits on what the server sends of others' movement**: planes 110 m/s and 1000 m beyond the level (`air_attack.cpp`), dogs 12 m/s and a walk at most 1.4 times as fast (`melee_tracker.cpp`) | [65](https://github.com/RellHaiser/OpenHD2_game/pull/65) | Aircraft (§14) and dogs (§8). The planes' stay in the code: what is sent has to have the same size on every machine. `planes.toml` cannot make a plane faster in network games |
| **Artillery**: 20 shells, at most 650 ms apart, the later ones within 10 m. **Done:** `fire_support.toml` | [85](https://github.com/RellHaiser/OpenHD2_game/pull/85) | Fire support (§14, §25.3) |
| **Rooms' reverb and sounds behind walls**: air absorption, the bunkers' reverb, longest decay 5 s (`room_acoustics.cpp`); a door 0.5, ways round 1.5 m and 0.8 (`sound_blocking.cpp`); 800 Hz and half the level (`audio_openal.cpp` of the engine). The walls' `sound_absorption` is in `materials.toml` | [7](https://github.com/RellHaiser/OpenHD2_game/pull/7) | Sound (§19) |
| **Custom campaigns**: the presets the soldiers' kits start from (`STORE_KITS`, `equipment_screen.cpp`), the end photo's place (`operation_end.cpp`). The campaigns themselves are data (`campaign.xml`) | [15](https://github.com/RellHaiser/OpenHD2_game/pull/15) | Campaigns (§16) |
| **HUD shape and size**: names and corners of the HUD model's frames (`interface.cpp`) | [40](https://github.com/RellHaiser/OpenHD2_game/pull/40), [44](https://github.com/RellHaiser/OpenHD2_game/pull/44) | Frame names (§11, §17) |
| **Servers' names**: `updates.openhd2.org` (`update_check.cpp`). The master server's are **done**: `multiplayer.toml` | [41](https://github.com/RellHaiser/OpenHD2_game/pull/41), [82](https://github.com/RellHaiser/OpenHD2_game/pull/82) | Network (§18) |
| **Headgear page of the multiplayer store**: its place after the uniforms and its text 2741 (`store_list.cpp`) | none | Menus (§17) |

### 26.3 Already data

- **Moving textures, ripples and swaying plants** ([19](https://github.com/RellHaiser/OpenHD2_game/pull/19), [22](https://github.com/RellHaiser/OpenHD2_game/pull/22), [25](https://github.com/RellHaiser/OpenHD2_game/pull/25)) are read from the models' own properties.
- **Options** such as frame limits, field of view and HUD size are settings of the player or the host.

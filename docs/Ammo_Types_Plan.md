# Plan: several kinds of ammunition for one weapon

The goal: a weapon can take more than one kind of ammunition, the player can switch between them, and what is loaded can change the weapon's
values. Two uses are planned for:

- **Shells of tank guns:** armour-piercing (AP), high-explosive (HE) and others.
- **Magazines of handheld weapons:** with other capacities and other models, such as a drum for a submachine gun.

**Status (2026-12-28): first draft, for discussion.** Nothing of it is built. *Today* describes the code as it is, and *Design* is a
proposal. What is settled is in [Decisions](#decisions), what is not in [Open questions](#open-questions).

## Decisions

| Date | Question | Decision |
|---|---|---|
| 2026-12-28 | Q1: does the key switch at once, or only choose what is loaded next? | **Handheld weapons switch at once. Tank guns only after firing:** the shell in the gun stays there until it is shot |
| 2026-12-28 | Q9: and mounted machine guns? | **At once,** like handheld weapons. Otherwise a whole belt would have to be fired first |
| 2026-12-28 | Q2: do rounds taken out of a handheld weapon or a mounted machine gun come back? | **Yes,** as a partly used magazine or belt |
| 2026-12-28 | Q3: what if the magazine that comes out does not fit on the soldier's belt? | **Into the backpack.** If it does not fit there either, no switch, and a message says why |
| 2026-12-28 | Q7: what about a server with alternatives and `checktables 0`? | **Everybody is let in,** and the server only warns its host. Players whose tables do not match may get a broken game |
| 2026-12-28 | Q4: can ammunition have values for every weapon that takes it? | **Not at first,** only for a pair of weapon and ammunition. It can be added below the pair's values later |
| 2026-12-28 | Q5: how does the HUD show a tank gun's two kinds? | **The loaded one, then "Next:" and the selected one,** both only while they differ. The count is of the selected kind |
| 2026-12-28 | Q6: may ammunition change how a weapon handles? | **Its recoil, its automatic fire and its reload animation:** a drum is not reloaded as a box magazine is, nor a belt as a drum or a pan |
| 2026-12-28 | Q8: where is an alternative chosen before a mission? | **On a new page for ammunition** in the equipment screens |

## Today

- **One kind for each weapon.** An item has one `ammo_item` (`C_ItemDef::GetAmmoItemId`). The weapon's capacity is that item's `rounds`, read once in
  `C_WeaponItem::Init`.
- **All other values are the weapon's.** Damage, muzzle velocity, explosion, reload time and sounds are in its component
  (`C_FirearmComp` or `C_ProjectileWeaponComp`), which all weapons of the type share.
- **Mounted guns are the same class.** `C_SeatWeapon` has a `C_WeaponItem` (`m_item`), of the item that the barrel's `itemid` names in the vehicle's
  model. It loads from the vehicle's container 0. So most of the work serves both uses.
- **A reload pools the rounds.** `C_WeaponItem::Reload` adds the fullest magazine to what is in the weapon. What does not fit goes back into a
  magazine. A weapon with `can_reload = false` only reloads when it is empty.
- **A shot keeps a pointer to the component** (`C_Shot::m_weapon`) and reads the explosion from it on impact.
- **One value is both the hit and the blast.** `explosion_damage` is what a projectile does to the vehicle it hits, and also the explosion's
  damage. A vehicle takes the hit whole and a tenth of the blast (`explosions.vehicle` in `shots.toml`). Armour takes off a fixed amount, the
  `absorption` of the zone's material (`S_CarParts::Hit`).

## Design

### The data

In `items.toml`, for mods and for the game's folder like every other value. The numbers are examples:

```toml
[items.1200]                          # a tank gun
ammo_item = 1210                      # the default, as today: AP
ammo_alternatives = [1211]            # HE

[items.1200.ammo.1211.projectile]     # what is different with HE loaded
explosion_radius = 9.0
explosion_damage = 600.0
direct_damage = 150.0
```

- `ammo_alternatives`: other items with `record = "ammo"`, in the order in which the key goes through them, after `ammo_item`.
- `[items.<weapon>.ammo.<ammo>]`: how the weapon handles while that ammunition is loaded. The keys are the weapon's own: `recoil`,
  `recoil_through_reticle`, `automatic` and `reload_animation`. `stock` and the models are there too, see below.
- `[items.<weapon>.ammo.<ammo>.<component>]`: values of the weapon's component while that ammunition is loaded. All keys of the component can be
  there. What is not given stays the weapon's. The default can have a table too, but does not need one.
- **The values belong to the pair**, not to the ammunition: one magazine can then behave differently in two weapons.
- **The capacity stays the ammunition's `rounds`**, and so do its weight, size, name and picture. A drum needs a table only for its model and its
  reload animation.
- **The component stays of the same kind.** A gun that fires projectiles cannot get ammunition that makes it fire bullets: `C_SeatWeapon` decides
  that once, when the mission starts (`m_launcher`). Canister shot would need more than this plan.

A new value of the component `projectile`, useful without alternatives too:

| Key | Without it | What it does |
|---|---|---|
| `direct_damage` | as `explosion_damage` | The damage to the vehicle that the projectile hits. The blast keeps `explosion_damage` |

Without it there is no real AP: a shell that gets through armour would also have a large blast.

Mistakes go into `errors.log` like others: ammunition that does not exist or is no ammunition, a table for one that the weapon does not take, a
component that the weapon does not have.

**Without `ammo_alternatives` nothing changes.** So the data is the switch, and an option in the menu is not needed.

### The values of what is loaded

- **When the tables are read,** each weapon gets one more component for each pair that has a table: a copy of its own, with the changes. They live as
  long as the item definitions, so a shell in the air keeps its values when the gunner switches.
- **`C_WeaponItem` remembers two things:** the ammunition that is loaded, and the one that is selected for the next reload.
- **`C_WeaponItem::GetWeaponComp()`** gives the component of what is loaded. The places that have a weapon in hand and read
  `GetDef()->GetComponent()` change to it: firing and sounds (`item_instances.cpp`), `shots.cpp`, `seat_weapon.cpp`, spread and delays
  (`player_weapons.cpp`, `human_control.cpp`, `human_controller.cpp`), the server's check of the rate of fire (`player_net.cpp`) and the AI
  (`ai_combat.cpp`, `squad_combat.cpp`, `squad_controller.cpp`).
- **`recoil`, `recoil_through_reticle` and `automatic`** are not in the component but in `S_ItemRules`. They are read in `player_weapons.cpp` and
  `human_controller.cpp`, each time with the weapon at hand, so they can come from the loaded pair in the same way.
- **What only knows the type,** such as the menus' information, keeps showing the default's values.
- What is read once has to be read again when the ammunition changes: the capacity (`m_capacity`) and a mounted gun's muzzle flash
  (`m_flashEffect`).

### Switching

A new key, **next ammunition**, selects the next kind that the soldier or the vehicle has. Kinds that are used up are passed over. What happens then
depends on the weapon:

| | Handheld weapons, mounted machine guns | Tank guns |
|---|---|---|
| The key | selects, and the reload starts after about half a second without another press, so that pressing twice skips a kind | only selects |
| What is loaded | is taken out | stays until it is fired |
| The selected kind goes in | at once | with the first reload after the gun is empty |
| Rounds given back | yes, as a magazine or belt with what was left in it | never |

A tank gun here is a mounted gun that fires projectiles (`C_SeatWeapon::m_launcher`), also one that stands on its own. All other mounted
guns are machine guns.

If the selected kind is used up, the next one that there is becomes the selected one, for all of them.

**Handheld weapons.** A reload with the same kind is exactly as today. With another kind the rounds in the weapon go back into the container as a
magazine of the old kind, and the fullest one of the new kind goes in. This also works for a weapon with `can_reload = false`, because it is emptied
first. An empty weapon gives nothing back.

Where the magazine that comes out goes:

- On the soldier's belt, else into the backpack, else the switch does not happen and a message says so (a new text in `data/texts`). Without a backpack
  the belt alone counts.
- This is looked at **before** anything is moved, with the place that the new magazine leaves free. So a refused switch changes nothing: the weapon
  stays loaded and the old kind selected.
- Most weapons reload from the belt alone. A magazine in the backpack has to be moved to the belt before it can be loaded again, as today, and the
  key passes over a kind that is only in the backpack. Launchers reload from the backpack, and for them it is the other way round.

The magazine that goes in is always used up, as the weapon is empty at that moment. So the one that comes out can take over its item number (uid),
and all machines agree on the number without a new way to hand them out. Two cases use up no magazine and need a rule of their own: an enemy's last
one, and the infinite ammunition cheat (single player).

**Mounted machine guns** do the same with the store of the vehicle or of the gun itself: the rest of the belt goes back there. The belt that goes in
is the fullest one in the store, as today.

**Tank guns.** The gun reloads when it does today: by the trigger or the reload key, and by itself after the shot when every seat is taken. Only the
kind that it takes is new. From this follows:

- **During a reload** the key selects for the shot after. The new shell counts as loaded from the start of the reload (`C_WeaponItem::Reload` puts the
  rounds in at once).
- **A gun that holds several shells** has to be shot empty first. While another kind is selected, the reload key does not top it up, since two kinds
  cannot be in it together.
- **The mission starts** with the default loaded, so the first shot is always the default.

### What the player sees

- **The HUD:** the count beside the weapon is of the selected kind. For handheld weapons and mounted machine guns the name of the kind is shown for
  a moment after switching.
- **A tank gun's two kinds** are shown while they differ, the loaded one before the count and the selected one below it:

  ```
  75 mm KwK
  AP   1/12
  Next: HE
  ```

  Here one AP shell is loaded, and 12 HE shells are left. "Next:" is a new text in `data/texts`.

- **The inventory** lists each kind as an item of its own already.
- **The key** is a new action in `ACTIONS` (`menu_tables.cpp`), in `keys.toml` and in the options' list of weapon keys, with a text in `data/texts`.
  F is free during play in both default layouts.
- **Existing profiles** have their own saved list of keys and would not get the new one. `C_KeyBindings::Load` has to add actions that are missing.
  Raising `BINDINGS_VERSION` instead would reset everybody's keys.

### Vehicles and mounted guns

- **The stock.** The missions fill a vehicle's store with the default ammunition alone. A new value says how much of an alternative it starts with,
  for example `stock = 20` in `[items.1200.ammo.1211]`. It is added when the mission starts. A saved game loads after that and replaces the whole
  store, so nothing is added twice.
- **The refill** in network games (`C_Car::Tick`, `C_StaticWeapon::Tick`) counts one kind for each gun (`m_refillBelow`). It has to count each kind
  and add to the one that is short.
- **The gunner** in a tank with a free crew seat still has to reload by himself, as today.

### Before a mission

The equipment screens have no page for ammunition: `STORE_PAGE_GROUPS` (`store_list.cpp`) leaves out group 4, which is the ammunition's. It is only
seen as a small picture at its weapon (`m_secondPicture`), and there is room for one kind.

- **A new page, Ammunition,** has an entry for each alternative that the stock has. The default stays where it is, at its weapon. The page is only
  there when there are alternatives.
- **There is a pattern for it:** the headgear page, which OpenHD2 added to the player screen of network games. The equipment screen of single player
  has not had an added tab yet, so whether one fits there has to be tried.
- **The tab's name** is a new text in `data/texts` too.
- **An entry says which weapons it is for,** in the information that is shown for an item.
- **Automatic equipping** goes on taking the default alone.
- **What puts an alternative into the stock:** a campaign or a map can list it by its own number, as `ITEM` (`AMMO` means the weapon's default).
  The original's missions list none. See Q10.

### Models of magazines

- **First person:** the magazine is a frame of its own, `magazine`, which the view gets separately from the weapon (`SetWeaponView`). Another
  kind can bring its frame from another file. This looks easy.
- **Third person:** it is `mag1`, `mag2` or `mag3` within the weapon's model, and three things use it: the copy that goes through the hand during a
  reload (`FindProjectile`, `AttachProjectile`), the choice of the reload animation, and how a long gun hangs on the back. Each weapon in
  the world has its own copy of the model, so the frame can be changed for one weapon alone.
- **Proposal:** `magazine_model` and `fpv_magazine_model` in `[items.<weapon>.ammo.<ammo>]`, each a model file with only the magazine. It takes the
  place of the original's frame, under the same name, at the same position.
- **To be tried first:** whether the engine lets the third-person frame be replaced so. This is the least certain part of the plan.

### Reload animations

The animation is that of the kind that goes in. There are two, and they are chosen in different places:

- **First person:** `fpv_animations.toml` has the player's own hands by the item's number. It gets the same pair: `[items.1200.ammo.1211]` with
  `reload`, and any other key that differs, such as `idle_empty`. What is not there is the weapon's. This gives every pair its own animation.
- **The soldier's body,** as others see it: `reload_animation` picks one of three slots, `reload_1` to `reload_3`, of the way the weapon is carried.
  All weapons that are carried so share them. The original's use the first two, so **a mod has one free slot for each way to carry.** That is enough
  for a drum beside a box magazine, but not for belts, drums and pans of several light machine guns. See Q11.
- **The times have to match:** the player cannot use the weapon until the first-person animation is over, nor before `reload_time` is. The pair can
  set both.
- **The magazine changes during the animation:** the old one should be seen going out and the new one going in. The body's animations already say when
  the magazine is in the hand (`AttachProjectile`), those of the first person do not. At first the new one is shown from the start.

The models and animations themselves belong in OpenHD2_mod.

### Network games

What is sent today does not say which ammunition is loaded:

| Message | Has | Problem |
|---|---|---|
| A soldier's reload (`C_NetActionMessage`) | the used magazine's uid or -1, the rounds in 8 bits | The kind is missing |
| A mounted gun's reload (`C_SeatWeaponReloadMessage`) | the seat | Every machine takes the default from its own copy of the store |
| A mounted gun's rounds (`C_SeatWeaponRoundsMessage`), when someone takes a seat | the seat, the rounds in 10 bits | The kind is missing |

- **New messages, only for weapons with alternatives.** The old ones stay as they are, and a game without such weapons sends exactly the same as
  today. That needs no higher version number.
  - What is selected is not sent: it matters to the others only once it is loaded. So who takes over a gun starts with the loaded kind selected.
  - For soldiers a new action, with the kind, the magazine's uid and the rounds. Actions have 5 bits; 0x13 to 0x1F are free.
  - For mounted guns a new message with the seat, the kind, the used item's uid and the rounds. The uid is for machine guns: today each machine picks
    the belt from its own copy of the store, and the belt that comes out has to get the same number everywhere. The
    messages' types have 3 bits: 0 to 3 are used and **4 ends the list**, so 5 to 7 are free.
- **The server checks** that the weapon takes the kind, that the player or the vehicle has it, that the rounds are not more than fit, and that a tank
  gun is empty. Today it believes the client's rounds.
- **The rounds that come back** need not be sent: the server counts a weapon's shots itself and fills the returned magazine by its own count. Whether
  it went to the belt or the backpack is sent, so that all machines put it in the same place.
- **The table checksum** has to include the alternatives, their values, their recoil and automatic fire, and `direct_damage`, not models and
  animations, but only where a table gives them. `ItemTableChecksum`
  adds every rule of every item, also those left at their defaults, so an unconditional new rule would change everybody's sum: players of this
  version and the one before would no longer match, without any mod.
- **A server with `checktables 0`** lets in everybody, as today. When it starts with alternatives in its tables, its console warns that players
  without the same tables may get a broken game. What can happen to them:
  - With this version and other tables, a player sees other values, the wrong kind or no reload. A kind that his tables do not have must not crash
    his game: it is taken as the default.
  - An older version does not know the new messages and reads what follows them wrongly. That cannot be mended from here. It begins with the first
    reload of a weapon that has alternatives.
  - The server itself has to stand any message, whatever the player's tables are. Its checks above see to that.
- **Who joins late** does not get a weapon's rounds today either and assumes a full one. He would assume the default kind until the next reload. The
  new messages can be sent to him for the weapons that have another kind loaded.
- **Capacity:** at most 255 rounds for a handheld weapon in network games, because of the 8 bits.
- **The 1.12-compatible build** does not read tables of mods or of the game's folder, so it never has alternatives. The built-in `items.toml` must
  not define any.

### Saved games

- `C_WeaponItem::SaveGame` gets a chunk with the loaded and the selected kind, and `C_SeatWeapon::SaveGame` too (it saves the rounds by itself). Both
  are only written when they differ from the default.
- Older versions skip chunks that they do not know. Saved games from before have none, which means the default.
- In a saved game from before a mod added alternatives, the vehicles have no stock of them.

### Where "the weapon's ammunition" is asked for

`GetAmmoItemId()` is called on 67 lines in 22 files. Each has to become one of three questions:

| Question | Where | For example |
|---|---|---|
| **Which kind is loaded or selected?** | reloads, the HUD, seats | `item_instances.cpp`, `interface_status.cpp`, `actor.cpp` (`GetSeatAmmoCount`) |
| **Is there any that fits?** | the AI, the squad, looting, menus of actions | `ai_combat.cpp`, `squad_*.cpp`, `interface_rollmenu.cpp`, `interface_signals.cpp` |
| **What is the default?** | equipment screens, campaign kits, supply boxes, cheats | `equipment_screen.cpp`, `game_menu.cpp`, `human_items.cpp`, `net_console_vars.cpp` |

Two functions beside `GetAmmoItemId()` would do: one that says whether a weapon takes a kind, one that counts all kinds that fit. The lines that
stay with the default need no change, so the work can be done step by step.

### The computer's soldiers

- **At first:** they use the default, and another kind only when it is used up.
- **Later:** a gunner loads by the target. The squad already knows what is armoured (`IsArmoured`). The table would say what a kind is good for, for
  example `use_against = "armour"`.
- A gunner's choice counts only from the shot after the one that is loaded. So he should choose when he sees a target, before he fires, and the first
  shot at a new kind of target is often the wrong shell, as it is for the player.
- An enemy's last magazine is never used up (`keepLastMagazine`). That has to hold for the default alone.

## Phases

Each can be merged by itself.

| Phase | What | Done when |
|---|---|---|
| **1. The core** | The tables, the components for each pair, recoil and automatic fire, `direct_damage`, the loaded kind in `C_WeaponItem`, saved games | Tests read the tables. Without alternatives the game plays as before and the checksum is the same |
| **2. Tank shells, single player** | The key, selecting, the HUD with the loaded and the selected kind, the stock | A tank with AP and HE can be played through a mission, saved and loaded |
| **3. Tank shells, network games** | The messages, the refill, late joiners, the server's checks | Two clients and a dedicated server agree on kind and rounds, also after a late join |
| **4. Handheld weapons and mounted machine guns** | Switching at once, magazines and belts given back, looting, supply boxes, the page for ammunition, network | The same with a submachine gun and two magazines, and with a mounted machine gun and two belts |
| **5. Models and animations** | The magazine's frame and the reload animation, first and third person | Both magazines are seen in the hands, on the back and on the ground, and each is reloaded in its own way |
| **6. The AI** | The choice by the target | Gunners use AP on armour and HE on the rest |

Shells come before magazines because they need no new magazine models, hardly touch the equipment screens and never give rounds back.
The trial for phase 5 should be made early: its result decides the keys for the models.

## Tests

- **In ctest:** the tables (values, mistakes, mods over each other), and that the checksum of tables without alternatives has not changed.
- **A harness suite** for `Reload`: the same kind, another kind, a partly used magazine, an empty weapon, `can_reload = false`, no magazine left, a
  full belt, a full belt and backpack. For a tank gun: selecting with a shell loaded, during a reload and with an empty gun.
- **In the game:** single player with old and new saved games. A dedicated server with two clients, one of them joining late. A 1.14 client of the
  version before on a server without alternatives.
- **Data for trying it out** is new, with item numbers from 500 up, and belongs in OpenHD2_mod.

## Open questions

| | Question | Proposal |
|---|---|---|
| **Q10** | Does a mission that offers a weapon also offer its alternatives? | Yes, as many as of the default, unless the pair says `offered = false`. Otherwise a mod with a new drum has to change the lists of all missions and maps |
| **Q11** | How can more than three ways to reload be shown on a soldier's body? | `reload_animation` can also name a pair's own files, one for each stance. The animation is taken from the slot at one place (`human_anim_player.cpp`), which looks possible. To be tried with the models |

## Still to be checked in the code

- Whether the equipment screen of single player has room for one more tab.
- That the item number of a used-up magazine can be given to another item at once, on the server and on the clients.
- Which action the new key can have. 14 is the headlights' and 63 the fire mode's, and none of the 64 (`CONTROL_COUNT`) seems to be left.
- What a restarted round does with a vehicle's store, which the stock has to follow.
- That the new key reaches a mounted gun (`C_SeatWeapon::ApplyControls`) as the reload key does.

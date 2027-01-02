# Mods

A mod is a `.dta` archive or a [folder](#a-mod-as-a-folder) in the `Mods` folder beside the game. Several can be there at once. This is about how they work together, and
how to make one that does. What the files of a mod look like is in [Data tables](Data_Tables.md), [Custom campaigns](Custom_Campaigns.md), the
[mission scripting reference](HD2_Mission_Scripting_Language.md) and the guide to
[making weapons](https://github.com/RellHaiser/OpenHD2_mod/blob/main/docs/Weapon_Pipeline.md).

## Playing with mods

Put the archives or folders into `Mods`; taking one out again undoes it. When two mods are in each other's way, the **higher** one has its way.

**MODS in the main menu** shows them in their order, the highest first. Pick one to see what it says of itself, to move it up or down, or to turn it on or
off. A `(!)` behind a mod says that it could not be loaded, that it [needs](#modtoml) another mod, another place or a newer OpenHD2, or that it does
not work together with one that is on: pick it to read which. When you go back
the order is saved, and the game asks whether to start again: the mods are loaded when it starts. Only the main menu has the screen, and only
with OpenHD2's `rw_data.dll`.

The screen writes `Mods\load_order.txt`, which can be changed by hand as well, and is the way for the dedicated server. It has one mod a line:

```
PistolAiming.dta
NewWeaponMod.dta
```

Mods that it does not name come after those, by name. `.dta` can be left out, and a folder has the same name as its archive: `NewWeaponMod.dta` also means
the folder `NewWeaponMod`. A `-` before the name turns a mod off. The screen names
every mod in the file, and leaves your comments and the rest as they are. The rest of what it can say is in [rw_data's documentation](../rw_data/README.md#mods).

| File | Says |
|---|---|
| `Mods\mods.log` | The [profile](#profiles), if another than `default` is used. Which archives and folders were loaded, in their order, and which were not, and why. Then the names and versions of those with a [description](#modtoml) |
| `Tables\OpenHD2\errors.log` | What is wrong with the mods or in their way: see [below](#what-the-game-says). It is not there when nothing is |
| `Tables\OpenHD2\names.log` | Which numbers the [names](Data_Tables.md#names-for-new-entries) of new items, sounds, effects and materials have |

### Profiles

A profile is a set of mods with its own order: one for each mod you play, one for a server, one without any. **PROFILE** at the top of the Mods screen
shows the current one, and opens the list of them. Pick one there, or create, rename or delete one. A new one begins with the mods of the current one.
What you change in the Mods screen goes into the current profile, and the others stay as they are. Another profile takes effect when the game starts again.

Two are always there:

- `default` is `Mods\load_order.txt`, and what you have without profiles.
- `vanilla` has all mods off. It cannot be changed. If you take a server's mods while you play it, they go into a profile called `server`.

A profile is a file, `Mods\profiles\<name>.txt`, written as `load_order.txt` is, with one difference: **mods that it does not name are off**. So a mod that
you add later comes into `default` alone, until you turn it on in another. `Mods\profile.txt` has the current one's name.

**From the command line**, the game and the dedicated server take a profile for one run, whatever `profile.txt` says:

```
OpenHD2.exe -modprofile cmp
OpenHD2DS.exe -modprofile "co-op server" -cmd exec ServerConfigs/coop.cfg
```

So shortcuts can start the game with different mods, and several servers can run from one folder. On the server it goes before `-cmd` or `-c`. When there is
no such profile, `load_order.txt` is used, and the logs say so. Avoid `-c` in such a name (`my-coop`): the game then starts in a window.
The environment variable `RW_DATA_MOD_PROFILE` does the same as `-modprofile`.

### Saved games

A saved game says which mods were in use when it was made. If one of them is missing now, turned off or there in another version, the main menu names it
and asks before it loads the game: a mission may be the mod's, or the soldiers may carry its weapons. YES loads it all the same. The quick load
in a mission does not ask, but says it in a line on the screen.

Mods that you have added since are not mentioned, nor is another order. Nothing is said of saved games from older versions of OpenHD2, which do not have the
list. Older versions and the original load the new ones, and do not see it.

## How several mods come together

**Most files are used whole:** a model, a texture, a mission, and the original's tables, such as `Tables\items.sav`. Of several mods with the same
file the highest one's is used, and nothing of the others'. Two mods that each have an `items.sav` do not work together, whatever they
changed in it.

**OpenHD2's tables come together value by value:** the files `Tables\OpenHD2\*.toml`. The game reads those of all mods, from the lowest to
the highest, and then the loose one in the game's folder. Each needs only what it changes. With this `items.toml` in one mod

```toml
[items.2]
weight = 0.9
```

and this one in another

```toml
[items.2.scope]
aim_mode = "iron_sights"
```

item 2 has both. If both mods had its `weight`, it would be the higher one's.

- **A small table goes over a whole one, wherever its mod is.** `items.toml` changes the `items.sav` that is used, also when that is a higher
  mod's.
- **What is the same as in the built-in table is no change.** The packages have copies of the built-in tables in the game's folder, and those do not undo
  what a mod changes. A mod's file can be such a copy too, with a few lines changed. To set a value back over
  a lower mod, [restore it](Data_Tables.md#restoring-a-value).
- **Texts are such tables too:** `Tables\OpenHD2\texts\english.toml` and those of the other languages ([Texts](Data_Tables.md#texts)). They can also change
  the game's own texts, which a mod's `Text\english\*.txt` cannot.
- **New items, sounds, effects and materials have names:** `[items."my_mod:rifle"]`, with the `id` of your `mod.toml` before the `:`. Then no two mods are in
  each other's way, and other mods can call yours by its name ([Names for new entries](Data_Tables.md#names-for-new-entries)).
- **What has a number needs one of its own.** If two mods have a new item (one with a `record`) of the same number, the higher mod's is used
  whole and the lower one's not at all. The same goes for new materials, sounds, effects, tyres, kits, voices and soldiers, those with a `name`, and for new maps with the same name.
  An item without a name can have a number from 500 to 4095: take some in a row away from other mods'. New texts need numbers from 30000 on; the name
  of an item [needs none](Data_Tables.md#an-items-name).
- **Do not change names or numbers later:** saved games, missions and other players' games go by the numbers, and a name's comes from the name.

## Making one

Lay the files out as the game's folder has them:

```
MyMod\mod.toml
MyMod\Tables\OpenHD2\items.toml
MyMod\Models\...
```

Put that folder into `Mods` as it is and try it there. When it is done, pack it, and give the archive to others. [hd2mod](#hd2mod) does both ends of it:

```
hd2mod new MyMod
hd2mod check MyMod
hd2mod pack MyMod
```

A loose file in the game's folder goes before the mods. If a change does not show, look whether there is one.

### A mod as a folder

`Mods\MyMod` works like `Mods\MyMod.dta`, for everything that a mod can have, in the same order with the archives:

- **Changed files need no packing.** The game reads them where they are. It looks which files there are when it starts, and most tables are read once in
  a run. In single player the console's `reloadtables` does both anew while a mission runs: [Trying out values](Data_Tables.md#trying-out-values).
- **While the folder is there, an archive of the same name is not used.** So the two can lie side by side. To try the archive, move the folder out of `Mods`,
  or rename it so that its name begins with a `.`.
- **What is a mod:** a folder in `Mods` that has a folder in it (`Models`, `Tables` ...) or a `mod.toml`. The game leaves others alone, such as one with a readme or
  with archives put away, and `mods.log` says so. The files belong right into it: `Mods\MyMod\Models`, not `Mods\MyMod\MyMod\Models`.
- Files and folders whose names begin with a `.` are left out, so it can be a Git repository.
- Give players the archive: it is one file, smaller, and cannot be half copied.

- An archive can have 2 GB. A larger mod stays a folder, or becomes two.

A map for network games also needs its line in the list of maps. The game's `mpmaplist.txt` is a loose file, so one in the archive is not used: add the map in
`Tables\OpenHD2\maps.toml` ([maps.toml](Data_Tables.md#mapstoml)). A new weapon goes there too, or no map allows it.

### hd2mod

A program for the command line, in every package of OpenHD2 beside the game: `hd2mod.exe`, or `./hd2mod` on other systems. It needs nothing else. Open a
command line in the game's folder. Without anything behind it, it lists all it can do.

| Command | Does |
|---|---|
| `hd2mod new MyMod` | Makes the folder `Mods\MyMod` with a `mod.toml`. `--id` and `--name` set what is in it |
| `hd2mod convert MyMod` | Makes [small tables](#from-a-whole-table-to-a-small-one) of the mod's whole ones |
| `hd2mod check` | Reads every table as the game does, with all mods that are on, and lists [what the game would say](#what-the-game-says). It also finds files that nothing reads, because of their name or folder. `hd2mod check MyMod` says only what is about that mod |
| `hd2mod values` | Shows every value that the mods change, with its file and line, the values of lower mods that it hides, the built-in one, and which mod [restores](Data_Tables.md#restoring-a-value) it. `hd2mod values items.27` shows those of one table or entry, and `--mod MyMod` those that a mod has |
| `hd2mod pack MyMod` | Makes `Mods\MyMod.dta` of the folder |
| `hd2mod schema` | For programs that edit tables: what the tables can have, as JSON ([schema.md](../tools/hd2mod/schema.md)) |

```
> hd2mod values items.27
items.toml
  items.27.weight = 4.5    (PistolAiming, line 2)
      not 3.9    (NewWeaponMod.dta, line 14)
```

- **A mod is a name in `Mods` or a path.** `--game FOLDER` says where the game is, if hd2mod is neither in its folder nor started there.
- `check` and `values` use the current [profile](#profiles), or the one that `--profile` names.
- Nothing is overwritten without `--force`, but for the archive that `pack` makes of a folder of the same name.
- **`check` does not look at everything:** it knows the tables and the texts, not models, textures, missions and scripts. Texts are checked for the languages
  that the game's folder has.
- `rw_data/tools/dta_pack.py` (Python) can still pack, also with keys, with LZ4 and in parts.

### mod.toml

What the mod says of itself, in its top folder. All of it can be left out, and so can the file:

```toml
id = "pistol_aiming"                # what other mods call it: small letters, digits, _, - and .
name = "Pistol aiming"
version = "2.1"
author = "Somebody"
description = "Pistols are aimed over their sights."
homepage = "https://example.com"
download = true                     # false: no server gives it to its players (see "Mods of a server")
needs = ["new_weapon_mod"]          # mods that have to be there too, by their ids
above = ["new_weapon_mod"]          # mods that have to be lower, if they are there
conflicts = ["old_pistols"]         # mods that it does not work with
needs_openhd2 = "1.14"              # the lowest version of OpenHD2 that it works with
```

The Mods screen shows the name, the version, the author and the description, of which about 400 characters fit.

The game says when a mod in `needs` is missing, one in `above` is higher, one in `conflicts` is on too, or its own version is older than `needs_openhd2`. It
loads the mods all the same, and does not change their order: that is `load_order.txt`'s, for the tables and all other files alike.

- **`conflicts`** is for two mods that cannot work together, such as two that each bring the same whole table or the same mission. It is enough when one of them
  says it. Two that only change the same values do not need it: the higher one has its way.
- **`needs_openhd2`** has two or three numbers, in quotes. Give the version you have tried the mod with, or an older one if you know that it is enough. The
  1.12-compatible build counts by its own numbers, which are lower: a mod that asks for 1.14 is not for it, and that build reads no mod's
  tables. Versions that do not know the two keys yet write "is not known" into `errors.log`, and go on.

### From a whole table to a small one

A mod that has a whole table of the original's, such as `items.sav`, `IngameSounds.def`, `effects.def`, `presets.def` or `Gamedata00.gdt`, works as ever, but not together with another that has the same one. A whole `mpmaplist.txt` does nothing in an archive. [`hd2mod convert`](Data_Tables.md#converting-an-original-table)
writes what is different from the original's:

```
hd2mod convert MyMod
hd2mod convert PistolAiming --base NewWeaponMod         # a mod for another mod
```

It converts all whole tables of the mod's folder at once, into its `Tables\OpenHD2`. **Then take the whole ones out:** one that stays still goes before a
lower mod's. Compare with what the mod was made from: the original's, which it takes from the game's archives, or the mod's that it is for (`--base`), which
then belongs into `needs` and `above`.

A weapon mod usually has three: `items.sav`, `FpvAnims.sav` and `IngameSounds.def`, and often a list of maps that allow its weapons, `mpmaplist.txt`.
New weapons that the campaigns have too are in `Gamedata00.gdt`, `Gamedata01.gdt` and `miss_itm.def` and in `presets.def`, and their explosions in `effects.def`.

**Sounds keep their numbers when they are converted**, and nearly all weapon mods number theirs right after the original's. Two such mods clash even
when both are converted. To make them fit, give the sounds [names](Data_Tables.md#names-for-new-entries) in the place of the numbers, in `sounds.toml` and where `items.toml` calls
them. Items can keep their numbers and have a name as well: with `number = 296` in `[items."my_mod:rifle"]` saved games go on.

## What the game says

In `Tables\OpenHD2\errors.log`, when it reads the tables; `reloadtables` writes the log anew. `hd2mod check` says the same without starting the game.

| Message | What to do |
|---|---|
| `Tables\items.sav: the one in A.dta is used, and not that of B.dta` | Both have the whole file. Convert one of them, or leave one out |
| `mpmaplist.txt: the one in the game's folder is used, and not that of A.dta` | The mod's maps are not in the list. Convert its `mpmaplist.txt` into a `maps.toml` |
| `Tables\OpenHD2\items.toml in A.dta: items 600 to 612: Tables\OpenHD2\items.toml in B.dta has others of the same number, which are not used` | One of the mods needs other numbers, or [names](Data_Tables.md#names-for-new-entries) |
| `Tables\OpenHD2\items.toml in A.dta, line 3: items."a:rifle".ammo_item has "b:rounds", which is no item of any mod that is there` | The mod with that item is missing or off, or the name is written wrong |
| `Tables\OpenHD2\items.toml in A.dta, line 9: the item "a:rifle" has the number 5001, because 5000 is that of "a:pistol"...` | It works. For the mods' makers: give one of the two a `number` or another name before the mod is out |
| `Tables\OpenHD2\texts\english.toml in A.dta: texts 30000, 30001: Tables\OpenHD2\texts\english.toml in B.dta has others of the same number, which are not used` | The same for texts. If one mod is to change the other's texts, this is as it should be |
| `Tables\OpenHD2\sounds.toml in A.dta, line 4: weapon_shooting.55 "Welrod" takes the place of "Walther P38"` | A's sound has the number of one in the whole `IngameSounds.def` that is used. One of them needs another number |
| `There is no mod profile "coop" (Mods\profiles\coop.txt): Mods\load_order.txt is used` | The name behind `-modprofile` or in `Mods\profile.txt` is wrong, or the file is gone. Pick a profile in the Mods screen |
| `Pistol aiming (A.dta) needs the mod "new_weapon_mod", which is not in the Mods folder` | Install it. An older version may have no `mod.toml` and work all the same |
| `Pistol aiming (A.dta) has to be above New Weapon Mod (B.dta): put it on an earlier line of Mods\load_order.txt` | Do so, or move it up in the Mods screen |
| `Pistol aiming (A.dta) needs OpenHD2 1.14.2 or newer, and this is 1.14` | Get the newer version. Until then the mod may work only in part |
| `Pistol aiming (A.dta) and Old Pistols (B.dta) do not work together: turn one of them off` | Do so in the Mods screen. For playing them in turn there are [profiles](#profiles) |
| `Tables\OpenHD2\items.toml in A.dta, line 12: ...` | A [mistake in the file](Data_Tables.md#mistakes-in-a-file); the rest of it counts |

## Mods of a server

**For players.** When a server refuses you because your mods are not its own, or you do not have the map that it plays, the game asks it which mods it uses,
and shows those that are not the same with you:

| Behind the mod | Means | What the button does |
|---|---|---|
| missing | You do not have it | Downloads it, if the server gives it out |
| turned off | You have the same one, but `load_order.txt` turns it off | Turns it on |
| other version | You have another version | Downloads the server's and turns yours off. Yours stays in `Mods` |
| not on the server | You use it, and the server does not. This can be why you cannot join | Nothing, unless you include it: then it turns it off |

Pick a mod to read more, or to leave it out. **Nothing is downloaded before you press DOWNLOAD**, which also shows how much it is. The server's mods are put into its
order, above your others. Then the game asks to start again, and you join as before.

- Mods can change the whole game: download them only from servers that you trust. The game takes nothing but `.dta` archives, puts them only into `Mods`, never writes over a file that is
  there, and checks that what came is what the server's list said. That does not say that a mod is a good one.
- When something goes wrong nothing is kept and nothing is changed. It is not continued where it stopped.
- A server whose mods only look or sound different lets you in, and says nothing.
- Joining from the command line (`-cmd join`) only names what is missing.

**For servers.** A server with mods says which they are on a TCP port, and gives them out if you allow it. It is a port of its own and no other of the game's, so you can limit, move or
close it without touching the game:

| `[Game]` | Server command | |
|---|---|---|
| `ModDownloads=1` | `moddownloads 1` | Players can download the mods. Off by default. **GIVE OUT MODS** on the Create Server screen, except in the 32-bit Windows version |
| `DownloadPort=31600` | `downloadport 31600` | The TCP port. By default the game's port + 4: 31571 for a game on the LAN (31567), 11005 for one listed on the internet with port 11001. 0: none, and the players are not told what they lack |
| `DownloadSpeed=500` | `downloadspeed 500` | The most KB a second that all downloads together may take. By default no limit |

The commands go before the settings, and are taken only before the session starts. The console says on which port it is and how many mods there are, and then who gets which.

- **Open the TCP port** in the firewall and the router, as the game's UDP ports. When it is closed players join as before, but are not told what they lack.
- **Only give out what you may.** A mod belongs to its author. One with `download = false` in its [mod.toml](#modtoml) is never given out, only named.
- A mod that is a [folder](#a-mod-as-a-folder) is only named as well: pack it into an archive. So is one whose file name has other characters than letters without accents, digits, spaces and `_-+.()`.
- The players are told of the mods in use, not of those that are off, and of nothing else on the computer.
- An address can have 4 connections at once, the server 32. It is plain HTTP: `http://<address>:31571/mods.toml` in a browser shows the list.
- Without mods, in the 1.12-compatible build and with the original's `rw_data.dll` there is no such port.

## Network games and servers

- What a player sees who does not have the server's mods, and how they get them, is under [Mods of a server](#mods-of-a-server).
- The dedicated server reads mods in the same way, from its own `Mods` folder. A player can have a mod as a folder and the server as an archive.
- Only the server needs a mod's `maps.toml`. The players need the maps themselves.
- The players need the same values as the server, not the same files: what counts is compared after all the tables have come together
  ([Network games](Data_Tables.md#network-games)).
- **The 1.12-compatible build** loads mods' archives and folders, but not their `Tables\OpenHD2` files: it plays with original clients and servers. A mod
  that is to work there needs the whole original table.
- With the original game's `rw_data.dll` in the place of OpenHD2's there are no mods, and one file of each table.

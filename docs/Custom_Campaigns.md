# Custom campaigns

A custom campaign, or a collection of missions, is a folder in the game's folder with one text file (or all of it is
[in one `.dta` file](#in-one-file)):

```
Campaigns\my_campaign\campaign.xml
Campaigns\my_campaign\raid1.bmp           pictures and videos of its own (optional)
Campaigns\my_campaign\text\english.txt    numbered texts (optional)
missions\my_raid1\...                     its missions, where the game has all of them
```

The folders are read when the game starts. `Campaigns\campaigns.log` says what was loaded and what was wrong with the
rest; a folder with a fault is left out, the others still load. It also names pictures and videos that are neither in the
folder nor among the game's, and items that the game does not have: the campaign is loaded without them.

Two examples on Sabre Squadron's own maps are in [examples/Campaigns](examples/Campaigns): copy the folder `Campaigns`
into the game's folder.

### In one file

The same folder can be in a `.dta` archive in the game's `Mods` folder, its missions and all they need with it: nothing else to
copy, and nothing in the game's folders. Lay the files out as they would be in the game's folder, and pack the folder around
them, not the campaign's own:

```
my_pack\Campaigns\my_campaign\campaign.xml
my_pack\Campaigns\my_campaign\raid1.bmp
my_pack\missions\my_raid1\...
my_pack\Scripts\my_raid1\...
```

```
hd2mod pack my_pack
```

- It needs OpenHD2's `rw_data.dll`, not the original game's.
- The folder also works without packing, as `Mods\my_pack` ([a mod as a folder](Mods.md#a-mod-as-a-folder)).
- That is with the folder in `Mods`, where the archive is made too ([hd2mod](Mods.md#hd2mod)).
- An archive can have 2 GB. `rw_data/tools/dta_pack.py` (Python) makes several of a larger pack, `my_pack_0.dta`, `my_pack_1.dta` and so on: all of them go in `Mods`.
- A file in the game's folders is taken before the same one in an archive, so a campaign can be tried loose and packed later:
  its saved games and progress stay.
- Textures, models and sounds go right into `Maps`, `Models` and `Sounds`: folders in those are only found on the disk.
- A video in an archive is copied to `GameMovie\from_archive.bik` while it plays. The copy stays if the game is closed
  in the middle of it, until the next such video.
- `Mods\mods.log` says which archives and folders were read, `Campaigns\campaigns.log` which campaigns are from which.
- A mod's own `text\english\*.txt` (or another language's) is read too, after the game's: a number the game has keeps its text.

## In the menu

`SINGLE PLAYER GAME` has two buttons for them, there even when nothing is installed:

- **CUSTOM CAMPAIGNS**: every campaign, with its picture and description, and a button for each of the modes it is made for
  (`modes`; the others are grey). A campaign played before opens on its list of missions, up to the next one, like the
  game's own.
- **CUSTOM MISSIONS**: the missions to play on their own, under the name of the collection or campaign they are from: all of
  a collection's, and those of a campaign that the player has completed. `START` or `CARNAGE`; `RESUME GAME` loads the
  mission's last quick save. `START` is grey when `modes` is only `carnage`, `CARNAGE` when `modes` has no `carnage`.

A list has at most 255 lines (a campaign's or collection's name is one too); what is after them is not shown. The game's own
campaign and single mission lists only have the game's own missions. A third `GameData\Gamedata02.gdt` is a custom campaign
too; it has no name, so its file's name is shown.

## The file

```xml
<CAMPAIGN id="author.desert" name="Desert Raid" modes="campaign,lonewolf" image="desert.bmp">
  <TEXT>Three nights behind the lines.</TEXT>
  <OPERATION name="LIBYA" intro="intro.bik">
    <MISSION dir="my_raid1" name="LIBYA - THE AIRFIELD" title="The Airfield" image="raid1.bmp"
             date="Libya - 3 May 1942 - 02:10" briefing="raid1.bik">
      <TEXT>The planes on the field must not fly tomorrow.</TEXT>
      <LOADING>We are at the fence.</LOADING>
      <OBJECTIVE text="Destroy the planes."/>
      <OBJECTIVE text="Everybody survives." bonus="1"/>
      <EQUIPMENT>
        <ITEM item_id="21" item_num="4"/>
        <AMMO item_id="21" item_num="86"/>
      </EQUIPMENT>
    </MISSION>
  </OPERATION>
</CAMPAIGN>
```

### CAMPAIGN

| Attribute | |
|---|---|
| `id` | **Needed.** What saved games and progress go by: never change it once people play. At most 40 letters, digits, `.`, `-`, `_`; not "quick". Case does not matter. Put your name in it, so that no other has it. |
| `name` | **Needed.** The name shown. The menu's list has room for about 35 letters. |
| `type` | `campaign` (as if left out), or `missions`: missions on their own, each a `MISSION` directly in `CAMPAIGN`, without operations. |
| `modes` | Which of `campaign`, `lonewolf`, `carnage` it is made for; left out: `campaign`. |
| `image` | Its picture. |
| `outro` | A video after the last operation. |

`TEXT` in it is its description.

### OPERATION

`name`, and `intro`: a video before it. The player picks a new squad for every operation.

An operation can end with a screen, after its last mission's debriefing. It has one when at least one of these is there:

- `END_TEXT`, a tag in `OPERATION`: its text, room for about 600 letters (left out: the operation's name).
- `end_image`: the photo on it, any `.bmp` about 1.46 times as wide as high (the place for it is 403 x 277 at 1024 x 768);
  it is only the photo, not a whole screen like a mission's picture. Left out: the training's.

Its heading, "CAMPAIGN COMPLETED", is the game's own for every operation.

### MISSION

| Attribute | |
|---|---|
| `dir` | **Needed.** The mission's folder in `missions`. |
| `name` | Its line in the menu's list. |
| `title` | The title above its description and on the loading screen (left out: `name`). |
| `date` | The line under the title: place, date, time. |
| `image` | The menu's picture. |
| `briefing` | A video before the equipment; a single mission has it too. |
| `movie` | A video right before the mission; not in a single mission. |
| `squad` | `1`: the squad's screen before the mission, to replace the dead (not an operation's first mission). |
| `solo` | `1`: one man goes; the player picks him when leaving the equipment screen. In a campaign it needs `EQUIPMENT`: without that screen the whole squad goes. |
| `hidden` | `1`: not in **CUSTOM MISSIONS**. |
| `cold` | `1`: breath can be seen, `0`: not. |
| `camouflage` | The paint on the squad's faces: `0` none, `1` or `2` the game's two sets. |

`cold` and `camouflage` left out: by the first letters of the mission's folder, as the game does for its own (`Arctic`,
`Norway`, ...).

In it:

- `TEXT`: the description. `LOADING`: the loading screen's text (left out: the description).
- `OBJECTIVE`: `text`, and `bonus="1"` for one that need not be done. **Their order is their number** in the mission's
  scripts: the first is objective 1. The first five that are not a bonus are listed under the description; `listed="0"`
  keeps one out of the list, `listed="1"` puts a bonus one in.
- `EQUIPMENT`: the equipment screen. Without it there is none, and the squad keeps what it has. `kind="full"` (or no
  `kind`) offers the items in it; in a later mission the squad also keeps what it carries. `kind="change"` offers what the squad brought back from the mission before; items in it
  only count when the mission is played on its own.
- `ITEM` and `AMMO`: `item_id` and `item_num` (left out: 1). `AMMO` is ammunition for the weapon `item_id`. An item of a mod can be given by its
  [name](Data_Tables.md#names-for-new-entries), here and in `KIT`: `item_id="my_mod:rifle"`.
- `REQUIRED`, in `EQUIPMENT`: `item_id` and `item_num` of what the mission cannot be done without. The squad is given it, from
  outside the store too, the screen lists it, and is not left without it. In a solo mission one man gets it all, and he has to
  be the one who goes, or be relieved of it. Ask for no more than one man can carry: in Lone Wolf there is only one.
- `KIT`, in `EQUIPMENT`: what `RECOMMENDED SELECTION` gives a soldier. Up to four are used, one for each soldier; with fewer it
  starts again from the first. Who gets which is the game's choice: a kit with a rifle goes to a good shot, a heavy one to a
  strong man. **Without any the game makes them up from the store**: a rifle or a submachine gun, its ammunition, a
  uniform and what else there is of use.

```xml
<EQUIPMENT>
  <ITEM item_id="21" item_num="4"/>  <AMMO item_id="21" item_num="86"/>
  <REQUIRED item_id="68" item_num="3"/>
  <KIT uniform="123" hands="21" backpack="228">
    <AMMO item_id="21" item_num="7"/>
    <ITEM item_id="54" item_num="2" in="backpack"/>
  </KIT>
</EQUIPMENT>
```

`KIT` has `head`, `uniform`, `hands`, `long_gun` (on the shoulder) and `backpack`, each an item's number, and in it `ITEM`
and `AMMO` with `in="belt"` (as if left out) or `in="backpack"`. Give all kits of a mission the same uniform: a
uniform does not always go to the man who gets the rest of its kit. What the store does not have is replaced by something like
it, or left out. A soldier who joins the squad in a later mission (`squad="1"`) comes with his kit, whatever the store has; without a
`KIT` he takes his from the store.

At most 99 missions.

### Pictures and videos

A name is looked for in the campaign's folder first (`pictures\raid1.bmp` works too), then among the game's own
(`Maps`, `GameMovie`). The subtitles of a video of your own are beside it: `raid1.txt` for `raid1.bik`.

A mission's picture is not only the photo: it is a 512 x 512 `.bmp` that covers the menu's upper right part, from the middle
to the right edge and from the top down, and nothing of it is transparent. The game's own (`Libye1.bmp`) are a copy of the
menu's background with the photo on it, at about 12, 100 to 438, 370. Take one of them and put your photo over its own.

### Texts

- UTF-8, or the game's code page. The game's fonts have the letters of Western Europe; the Czech, Polish, Slovak and
  Hungarian ones those of Central Europe. A letter they have not becomes `?`.
- `&quot;` `&amp;` `&lt;` `&gt;` for `"` `&` `<` `>`; no numbered ones (`&#228;`): write the letter itself. A tag has at
  most 255 characters, a `TEXT` 4095.
- Line breaks count as spaces.
- No `$` in a mission's `name`: the main menu's line about the last saved game breaks there.
- **Other languages, and texts for scripts:** `text\english.txt`, `text\german.txt` ... in the campaign's folder, named as the
  folders in the game's `Text`, with lines as the game's: `30001 "Destroy the planes."`. The mission's scripts use these
  numbers. So can `campaign.xml`: `text="#30001"`. What a language's file has not is taken from the English one. The numbers
  are the campaign's own, but the game's texts come first: stay above 30000.

## Saved games

They go by the `id`. New missions at the end keep them valid; missions put in between, or in another order, do not, nor
do videos, equipment or squad screens (`squad`) added to a mission or taken out. An operation's end screen can be added later.
Texts, pictures, kits and required items can change at any time, and
other campaigns can come and go. See
[HD2_Hardcoded_Game_Data.md](HD2_Hardcoded_Game_Data.md), section "Two campaigns are assumed in places".

## Not yet

- How strongly footprints show, and a mission without the wheels' dust. `Tables\OpenHD2\missions.toml` in the game's folder can say both, by the
  mission's folder: [Data_Tables.md](Data_Tables.md#missionstoml).
- Medals of an operation's own, and for certain soldiers.

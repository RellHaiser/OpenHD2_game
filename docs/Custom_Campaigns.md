# Custom campaigns

A custom campaign, or a collection of missions, is a folder in the game's folder with one text file:

```
Campaigns\my_campaign\campaign.xml
Campaigns\my_campaign\raid1.bmp           pictures and videos of its own (optional)
Campaigns\my_campaign\text\english.txt    numbered texts (optional)
missions\my_raid1\...                     its missions, where the game has all of them
```

The folders are read when the game starts. `Campaigns\campaigns.log` says what was loaded and what was wrong with the
rest; a folder with a fault is left out, the others still load.

Two examples on Sabre Squadron's own maps are in [examples/Campaigns](examples/Campaigns): copy the folder `Campaigns`
into the game's folder.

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

In it:

- `TEXT`: the description. `LOADING`: the loading screen's text (left out: the description).
- `OBJECTIVE`: `text`, and `bonus="1"` for one that need not be done. **Their order is their number** in the mission's
  scripts: the first is objective 1. The first five that are not a bonus are listed under the description; `listed="0"`
  keeps one out of the list, `listed="1"` puts a bonus one in.
- `EQUIPMENT`: the equipment screen. Without it there is none, and the squad keeps what it has. `kind="full"` (or no
  `kind`) offers the items in it; in a later mission the squad also keeps what it carries. `kind="change"` offers what the squad brought back from the mission before; items in it
  only count when the mission is played on its own.
- `ITEM` and `AMMO`: `item_id` and `item_num` (left out: 1). `AMMO` is ammunition for the weapon `item_id`.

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
- `&quot;` `&amp;` `&lt;` `&gt;` for `"` `&` `<` `>`. A tag has at most 255 characters, a `TEXT` 4095.
- Line breaks count as spaces.
- No `$` in a mission's `name`: the main menu's line about the last saved game breaks there.
- **Other languages, and texts for scripts:** `text\english.txt`, `text\german.txt` ... in the campaign's folder, named as the
  folders in the game's `Text`, with lines as the game's: `30001 "Destroy the planes."`. The mission's scripts use these
  numbers. So can `campaign.xml`: `text="#30001"`. What a language's file has not is taken from the English one. The numbers
  are the campaign's own, but the game's texts come first: stay above 30000.

## Saved games

They go by the `id`. New missions at the end keep them valid; missions put in between, or in another order, do not, nor
do videos, equipment or squad screens (`squad`) added to a mission or taken out. Texts and pictures can change at any time, and
other campaigns can come and go. See
[HD2_Hardcoded_Game_Data.md](HD2_Hardcoded_Game_Data.md), section "Two campaigns are assumed in places".

## Not yet

- A picture and text at an operation's end; recommended and required equipment.
- Folders inside `.dta` files.

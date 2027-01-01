# What OpenHD2 adds

Everything OpenHD2 has that the original game has not, and every setting that comes with it. The short version is in the
[README](../README.md#highlights).

- [Settings: where they are](#settings-where-they-are)
- [Campaigns and mods](#campaigns-and-mods)
- [Display](#display)
- [View](#view)
- [Graphics](#graphics)
- [Mouse](#mouse)
- [Sound](#sound)
- [Game](#game)
- [Without a setting](#without-a-setting)
- [For makers of maps and models](#for-makers-of-maps-and-models)

## Settings: where they are

They are in the game's own Setup menu (Display Setup, Graphics Setup, and the sound, mouse and game pages), in English, German,
French, Italian, Spanish and Czech. All of them are kept in one file, `settings.ini`, in the game's folder. If that folder cannot be
written to, the file is in `%APPDATA%\HD2SabreSquadron` on Windows, in `~/.local/share/HD2SabreSquadron` on Linux and in
`~/Library/Application Support/HD2SabreSquadron` on macOS. There is no registry and no `setup.exe`. An `LS3DF.ini` or
`HD2_Improved.ini` in the game's folder is not read: set the options in the menu.

Two programs do it differently. The 32-bit Windows build has no settings pages in its menu: it reads `LS3DF.ini` and `HD2_Improved.ini`, and
the original's set-up from the registry. The dedicated server reads its own `HD2_Improved.ini`, or takes the options from
[its config](#game).

Most settings are off by default, and off is how the original does it; the tables name the exceptions. [ls3df_ini.md](../ls3df/docs/ls3df_ini.md) and
[HD2_1.12_Improved_Fixes.md](HD2_1.12_Improved_Fixes.md) describe them in detail.

## Campaigns and mods

- **Custom campaigns:** a folder in `Campaigns` with a `campaign.xml`: names, pictures, videos, objectives, equipment, end screens
  ([guide](Custom_Campaigns.md)). Two buttons in the Single Player menu open them: **Custom Campaigns** and **Custom Missions**.
- **Saved games and progress** of a custom campaign are its own, and stay when others are installed or removed.
- **In one file:** a campaign also works from a `.dta` archive in `Mods`.
- **Mods:** every `.dta` archive in the `Mods` folder is loaded ahead of the game's files, in an order you can set
  ([how](Mods.md)). No game file is overwritten. A mod can also be a folder there, not packed: so its maker can try changes at once.
- **Mods screen:** MODS in the main menu lists the mods, says what each is and what it misses, moves them up and down and turns them on and off.
- **Mod profiles:** several sets of mods, each with its own order, to switch between in the Mods screen or with `-modprofile <name>`, which the
  dedicated server takes too ([how](Mods.md#profiles)). `vanilla` is the game without mods.
- **Mods of a server:** if you cannot join because your mods are not the server's, or its map is missing, the game shows which mods you lack, and
  downloads them from the server if its host allows it and you agree ([how](Mods.md#mods-of-a-server)).
- **Mods in saved games:** a saved game knows its mods. If one is missing, off or another version when you load it, the main menu says so and asks first
  ([more](Mods.md#saved-games)).
- **Mods together:** each mod's tables need only the values that it changes, and those of several mods come together. A mod can also
  [restore](Data_Tables.md#restoring-a-value) what a lower one changes. The game says what is
  in their way, such as two new items of one number, and what a mod's `mod.toml` finds missing: other mods, their order or a newer OpenHD2, or a mod that
  it does not work with.
- **hd2mod:** a tool beside the game for those who make mods. It turns whole tables of the original's into small files, checks a mod as the game would,
  shows which mod sets each value, and packs a folder into an archive ([how](Mods.md#hd2mod)).
- **Values tried out in the mission:** `reloadtables`, typed into the console of single player, reads all these tables again, without a new start
  ([how](Data_Tables.md#trying-out-values)).
- **A vehicle for the mission:** `spawnvehicle tiger`, typed into the same console, puts one in front of your soldier, with the values its model has in
  the original's missions or with others. Saved games keep it ([how](Data_Tables.md#spawning-a-vehicle)).
- **Names in the place of numbers:** new items, sounds, effects and materials of a mod can be called `my_mod:rifle` in all these tables. So two mods do not
  take the same number, and one can change what another has ([how](Data_Tables.md#names-for-new-entries)).
- **Tables to change:** text files in `Tables\OpenHD2` have what the original had fixed in its code: how weapons are handled and how the
  computer's soldiers fight with them, surfaces, the difficulty levels, the campaigns' special missions, fire support, effects and cameras,
  what soldiers can do, how the enemies and your squad see, aim and behave, ranks and medals, animations, sounds, supply boxes, the maps, rules, points
  and ranks of network games, how each vehicle drives, takes damage and sounds, its headlights, music and films, the text styles, and a new player's keys and options ([reference](Data_Tables.md)).
- **The original's own tables value by value:** mods can change single values of its items, materials, sounds, animations, particle effects, tyres,
  soldiers, kits, voices, faces, maps and campaign missions in the same way, without a copy of the whole table.
- **Texts and names:** a mod can change any text of the game, in every language, and give a new item its name where it gives it its values
  ([texts](Data_Tables.md#texts)).

## Display

| Setting | Key | What it does |
|---|---|---|
| Renderer | `[Render] SDLGPU`, `SDLGPUDriver`, `OpenGL` | OpenGL 3.3 (the default), Direct3D 12 (Windows), Vulkan (Windows and Linux) or Metal (macOS) |
| Monitor | `[Display] Adapter` | The display the game is on |
| Resolution | `[Display] Width`, `Height` | Any size, also one the display does not list |
| Window mode | `[Display] Fullscreen` | In a window or full screen. Full screen is borderless: it covers the display and leaves the desktop's mode as it is. A new installation starts full screen, at the display's size. A window opens where it was when the game was last left from its menu (`WindowX`, `WindowY`) |
| Widescreen | `[Graphics] HorPlus`, `MenuBars`, `[Render] Pillarbox` | The view keeps its height and gains at the sides ("Hor+"), menus keep their 4:3 shape or are stretched, or the whole game is drawn at 4:3, with bars or stretched over the screen. The default is the wider view with stretched menus |
| Stretch to the screen | `[Render] Stretch` | A picture of another shape fills the display instead of having bars. Greyed out in a window, with 4:3 WITH BARS and 4:3 STRETCHED, when the resolution has the display's shape, and when another monitor is chosen (the game takes its size) |
| VSync | `[Render] PresentMode` | `vsync`, `mailbox` (the newest whole frame, without waiting) or `immediate` |
| Frame limit | `[Graphics] FrameLimit` | The most frames a second, 40 to 240. The default is the original's 100. Takes effect at once |
| Low latency | `[Render] LowLatency` | Shows a frame as soon after your input as it can: on a fast PC 6 to 7 ms after the game reads it, instead of 24 to 26 ([measured](../ls3df/docs/ls3df_ini.md#low-latency-measured)) |
| Minimize on alt-tab | `[Render] MinimizeOnFocusLoss` | Off by default: full screen stays on the display when another window has the focus. The original minimizes |
| Pause in the background | `[Display] WaitInactive` | Off by default: the game and its sound go on while another window has the focus, a mission too, without the mouse and the keyboard. The original pauses |

## View

| Setting | Key | What it does |
|---|---|---|
| Field of view | `[Graphics] FieldOfView` | 60 to 120 degrees across a 4:3 screen. The original has 80 |
| Weapon FOV | `[Graphics] WeaponFieldOfView` | The same for the hands and the weapon |
| Original sights zoom | `[Graphics] OriginalSightsFov` | Sights, scopes and binoculars keep the original's angles whatever the field of view |
| Aimed weapon tilt | `[Graphics] SightsTilt` | An aimed weapon tilts a little, so that it hides less of the screen. The aim is unchanged |
| Unstretched HUD | `[Graphics] HudShape` | On screens wider than 4:3 the in-game HUD is not stretched: round compass, crosshair and scopes, the panels at the screen's edges. On by default; a change counts from the next mission. Greyed out with 4:3 WITH BARS, 4:3 STRETCHED and a 4:3 or narrower resolution, where it changes nothing |
| HUD size % | `[Graphics] HudSize` | With the setting above, or where that one is greyed out, the size of the HUD's panels and their texts, 70 to 125 per cent. The crosshair, the scopes, the maps, the information pages and the command map keep theirs. At most as large as fits side by side (120 at 16:10, 100 at 4:3) and never smaller than at 800x600 (83 in 720 lines); from the next mission |
| Cutscenes fill the screen | `[Graphics] CutsceneFill` | On screens wider than 16:9, without the bars at the sides |

## Graphics

### Light and shadow

| Setting | Key | What it does |
|---|---|---|
| Vehicle lighting | `[Graphics] VehicleLighting` | Vehicles darken in the shade, as soldiers do |
| Soldier lighting | `[Graphics] SoldierLighting` | Partial shade shows on soldiers, and changes gradually |
| Per-pixel lighting | `[Render] PerPixelLighting` | Soldiers, vehicles and weapons are lit for each pixel |
| Normal and specular maps | `[Render] SurfaceMaps` | For mods: soldiers, vehicles, weapons and props are lit by the `wall_normal.dds` and `wall_specular.dds` beside `wall.bmp` ([how](../ls3df/docs/ls3df_ini.md#surfacemaps)). The game has no such files, so without a mod nothing changes; walls and ground with a lightmap need the next option too |
| Maps on walls and ground | `[Render] LightmapDirections` | With normal and specular maps: walls and ground with a lightmap take theirs too, lit from where the level's lamps and sun are. The first visit to a place computes this, so the bumps appear bit by bit, for a minute or more in a large one; it is then kept on disk (`LightDirections.dat`, at most 512 MB) |
| Sun shadows | `[Render] SunShadows` | The shadows of soldiers and vehicles come from a shadow map on the graphics card |
| Detailed shadows | `[Render] DetailedShadows` | Those shadows have the shape of the real models, not of simplified ones |
| Seated soldiers' shadows | `[Graphics] SeatedShadows` | Soldiers in open vehicles keep their shadow |
| Ambient occlusion | `[Render] AmbientOcclusion`, `AmbientOcclusionStrength`, `AmbientOcclusionRadius`, `AmbientOcclusionFast` | Soft darkening where surfaces meet; `AmbientOcclusionFast` makes it at half the size, for a slower GPU |
| Smooth lightmaps | `[Render] BicubicLightmaps` | The levels' baked shadows have soft edges instead of steps |

### Water

| Setting | Key | What it does |
|---|---|---|
| Water reflections | `[Render] WaterReflections`, `WaterReflectionStrength` | Rivers, lakes and the sea reflect what is around them |
| Soft shorelines | `[Render] WaterShoreline`, `WaterShorelineDistance` | See-through water fades out where it is shallow |
| Moving water | `[Render] WaterMotion` | Still water drifts and sways |
| Sun glint on water | `[Render] WaterGlint` | The sun sparkles on the waves of still water |
| Smooth water animation | `[Render] WaterFrameBlend` | Animated water flows from frame to frame instead of jumping |

### Picture

| Setting | Key | What it does |
|---|---|---|
| Anti-aliasing | `[Render] MSAA` | 2, 4 or 8 samples |
| Alpha to coverage | `[Render] AlphaToCoverage` | With anti-aliasing: smooth edges on leaves, fences and wire too |
| Render scale | `[Render] RenderScale` | The 3D world at 50 to 200 % of the resolution; menus and HUD stay sharp |
| Sharpening | `[Render] Sharpening` | Brings out soft detail |
| Bloom | `[Render] Bloom`, `BloomStrength`, `BloomThreshold` | A soft glow around what is brightest |
| Tone curve | `[Render] ToneCurve`, `ToneCurveStrength` | A little more contrast; night missions stay readable |
| Soft particles | `[Render] SoftParticles`, `SoftParticlesDistance` | Smoke, dust and fire meet the ground without a hard line |
| Detail level fades | `[Render] LodFades`, `LodFadeTime` | Models fade into their simpler versions instead of popping |

### Textures

| Setting | Key | What it does |
|---|---|---|
| Anisotropic filtering | `[Graphics] AnisotropicFiltering` | Sharper ground and walls at shallow angles, up to 16x |
| Improved mipmaps | `[Graphics] ImprovedMipmaps` | Better small versions of textures, for the distance |
| Color key mipmaps | `[Graphics] ColorKeyMipmaps` | With the one above: less shimmer on distant leaves |
| Trilinear filtering | `[Graphics] TrilinearFiltering` | No visible steps between a texture's sizes |
| 32-bit image textures, 32-bit lightmaps | `[Graphics] TrueColorTextures`, `TrueColorLightmaps` | Full colour depth |
| 32-bit, half-size and compressed textures | `[Display] TrueColorTextures`, `HalfSizeTextures`, `CompressedTextures` | The texture choices of the original's set-up. Compressed ones are on by default |

### Ammunition belts

| Setting | Key | What it does |
|---|---|---|
| Moving ammunition belts | `[Graphics] MovingBelts` | For mods: machine guns' belts and strips move with the shots and run out, if the gun's model is made for it. On by default; off, they look as in the original. Takes effect at once, for your own picture only |

- **Strips that run through the gun:** the strip of a mounted gun slides through it with the shots and shows the rounds that are left, the empty
  cases or places of those fired, and nothing while the gun is reloaded. In the original a fixed strip moves on by a round and back again. It needs
  models made for it, such as OpenHD2_mod's Breda M37 and Type 92; other guns look as before ([how](Ammunition_Belts_Plan.md#the-model)).
- **Belts that hang:** the ammunition belt of a mounted gun hangs by its weight between the gun and its box, sways when the gun turns, and gets
  shorter at the end, until the last round is fired. In the original a short stiff piece hangs in the air and never ends. It needs models made for it,
  such as OpenHD2_mod's M1919A4, MG 34, MG 42, M2HB, twin .50 and TK vz. 37; other guns look as before ([how](Ammunition_Belts_Plan.md#the-model)).
  In the belt drums of its carried MG 34 and MG 42 and of the BMW's MG 34 one sees the rounds that are left
  ([how](Ammunition_Belts_Plan.md#the-drums)).

### Advanced

| Setting | Key | What it does |
|---|---|---|
| DDS textures | `[Graphics] DdsTextures` | For mods: a `wall.dds` beside `wall.bmp` takes its place, with its own size, format and mip levels, and no model has to be changed ([how](../ls3df/docs/ls3df_ini.md#ddstextures)). On by default; the original game has no such files |
| Near portal reach | `[Graphics] NearPortalDistance` | A camera just outside a room still draws it, for guns in embrasures. On by default at 100 (cm), which is enough for the game's bunkers; 0 turns it off |
| OpenGL buffer streaming | `[Render] OpenGLStreaming` | Against stutter with some OpenGL drivers |

## Mouse

| Setting | Key | What it does |
|---|---|---|
| Sensitivity scale | `[Mouse] SensitivityPercent` | 1 to 1000 % of what the slider sets, for speeds below or between its steps |
| Full fast turns | `[Mouse] FullTurns` | A fast turn is never cut short. The original stops at 54 degrees a frame |
| Mouse speed follows zoom | `[Mouse] ZoomMatched` | The view moves as fast across the screen through sights and scopes as without |

## Sound

| Setting | Key | What it does |
|---|---|---|
| Speakers | `[Sound] Speakers` | Headphones, stereo, quad, 5.1 or, by default, as set in Windows. With headphones, OpenAL places sounds around, above and below you (HRTF) |
| Walls muffle sounds | `[Sound] WallMuffling` | Sounds behind walls and closed doors are quieter and duller. What the AI hears is unchanged |
| Room reverb | `[Sound] RoomReverb` | Rooms get a reverb by their size and material: where the mission has none, or everywhere |
| Sound off | `[Sound] Disabled` | No sound at all |

The reverb that some missions of Sabre Squadron have can be heard again too.

## Game

| Setting | Key | What it does |
|---|---|---|
| Knife takedowns | `[Game] KnifeTakedown` | On by default. The stab in the back goes by where the two soldiers stand, not by one ray along the aim. In the co-op games you host, the next one decides |
| Knife takedowns in co-op | `[Game] CoopKnifeTakedown` | On the Create Server screen. The same in the co-op games you host, for every player. Without the key: as the one above |
| Takedown cue | `[Game] TakedownCue` | On by default, with the takedowns: the game's "Silent Kill" shows when a takedown would work |
| Carry bodies in co-op | `[Game] CarryBodies` | On the Create Server screen. Dead enemies can be picked up, carried and put down in co-op too, by the host's setting |
| Uniforms and disguise in co-op | `[Game] CoopDisguise` | On the Create Server screen. Uniforms can be swapped with a tied enemy and disguise the player in co-op too, by the host's setting, on maps that do not lock the enemies' uniforms |
| Multiplayer compass | `[Game] Compass` | On the Create Server screen. A soldier who carries the compass sees it in multiplayer too, by the host's setting: all of it in co-op, only the needle in the other games. The map has to allow the item (9) in `mpmaplist.txt` |
| Climb onto vehicles | `[Game] ClimbVehicles` | On by default, on the Create Server screen. A player's soldier can climb onto vehicles, as in the game's first version. In multiplayer the host's setting counts for every player |
| Vehicle headlights | `[Game] Headlights` | On by default. The driver of a vehicle switches its headlights with a key of his own, L at first (the options' keys page has it). The original's vehicles have the lamps, the glow and the beams, but nothing ever switched them on. They light the ground and walls ahead, and soldiers and vehicles in the beam. Mods can change their colour, power and size for each type of vehicle ([how](Data_Tables.md#headlights)). In multiplayer everybody sees them. The AI does not react to them. In the 1.12-compatible version in single player only |
| Fire modes | `[Game] FireModes` | On by default. A key, H at first (the options' keys page has it), switches the weapon in the hands between automatic fire and single shots: the Thompson, both Stens, the PPSh, the MP 44, the Bren and the ZB 26. The BAR switches to a slow rate of 350 rounds a minute instead. The mode is shown over the rounds, stays with the weapon and is saved. It works in multiplayer on every server. Mods can give other weapons modes ([more](Data_Tables.md#itemstoml)) |
| Matching mods only | `[Game] CheckTables` | On by default, on the Create Server screen. The games you host refuse players whose items, materials, tyres or rules (difficulty, fire support, soldiers, AI, vehicles, shots, planes and the files of animations) are not yours, and tell them which differ ([more](Data_Tables.md#network-games)). Not in the 1.12-compatible version |
| Give out mods | `[Game] ModDownloads`, `DownloadPort`, `DownloadSpeed` | Off by default, on the Create Server screen. Players can download the mods of the games you host. It has a TCP port of its own, by default the game's port + 4, where players are told which mods they lack also when this is off ([more](Mods.md#mods-of-a-server)). Not in the 1.12-compatible version |
| Skip intro movies | `[Game] SkipIntro` | The game starts in the main menu, without the logos and the intro. The intro can still be watched from the menu's FILMS |
| Look for updates | `[Game] UpdateCheck` | On by default, not in the 32-bit Windows version. When the game starts it asks GitHub for the newest version's number. If yours is older, the main menu offers to open the download page. "No" passes that version over. Nothing else is sent, and nothing is downloaded or installed |
| Simulation fixes | `[Fixes] Simulation` | On by default. Fixes to AI, vehicles, physics and timing ([list](HD2_1.12_Improved_Fixes.md#the-simulation-fixes)). In multiplayer the host's setting counts for every player |
| Language | `[Game] Language` | The language of the texts, of those installed. English if none is set. If the game does not have that language's texts, an installed one is used. OpenHD2's own menus and messages are in English, Czech, French, German, Italian and Spanish, and in English in any other language |

The host's seven are the last of the server rules on the Create Server screen, not in the options: they count for the games you
host, and in somebody else's game the host's count. A server's config can set them with the console commands `knifetakedowns`,
`carrybodies`, `coopdisguise`, `compass`, `climbvehicles`, `checktables` and `moddownloads`, each with 0 or 1 ([details](HD2_1.12_Improved_Fixes.md#game-options)), and the
simulation fixes with `simulationfixes`. The original's server answers each with "Unrecognised command" and runs on
without them. The [server launcher](../tools/server_launcher/README.md) has boxes for the first four.

The original's own options (gamma, detail level, volumes, mouse speed, subtitles, crosshair, voice chat) are in `settings.ini` too, and
are the same for every profile.

## Without a setting

- **64-bit:** the game and the server as 64-bit programs, for Windows, Linux and [macOS](../README.md#macos) (untested on Intel
  Macs); the server also for FreeBSD.
- **Videos** play through FFmpeg, without Bink's DLL.
- **Text input only while you type:** the system's text input is on only while you type, in a menu's edit field, the chat or the console.
  With it always on, KDE Plasma on Wayland held back the letters that have accents, the movement keys A, S and D too.
  (`AlwaysTextInput=1` under `[Platform]` in `settings.ini` brings that back; it is not in the menu.)
- **Cutscenes** show on screens wider than 16:9. In the original only the subtitles do.
- **Bug fixes:** crashes, hangs and network faults of the original ([list](HD2_1.12_Improved_Fixes.md#fixes-that-are-always-on)).
- **Hosting on a PC with IPv6:** a server, or a game hosted from the menus, is open on an IPv4 address, which the other players need to
  join it. On such a PC it could be open on an IPv6 address alone, and nobody could join.
- **Submersibles, dogs, trains and attacking planes in multiplayer:** they work for every player, also one who joins later. In the
  original they stand still or miss their collision and menus on the other players' machines, and a dog on a map crashes their game.
- **Ammo of mounted guns in multiplayer:** a stationary weapon or a vehicle's gun can use ammo with any item ID. In the
  original it has to be below 256, or the other players cannot reload the gun. The 1.12-compatible build keeps that limit.
- **More items for mods:** item IDs go up to 32767. The original has 500, 0 to 499, which are the slots of its `items.sav`; the others are
  written in [`items.toml`](Data_Tables.md#itemstoml). The 1.12-compatible build has the original's 500.
- **Any rate of fire for mods:** a firearm or launcher, in the hands or mounted, whose `attack_delay` is no multiple of 100 ms fires as often as
  it says, also above 600 rounds a minute. In the original the delay counts as the next multiple of 100, and its server refuses most of such a
  weapon's shots when the trigger is held. The game's own weapons fire as before ([how](Data_Tables.md#the-values-of-itemssav)). In network games the
  1.12-compatible build keeps the multiples of 100.
- **A cartridge case for each calibre, for mods:** a weapon throws out the empty case of its own ammunition, in its real size, when a mod has the model
  for it. The 2 cm flak guns then throw theirs too. Without the models all weapons throw the game's one case, as in the original
  ([how](Data_Tables.md#the-values-of-itemssav), [the models](Cartridge_Case_Models.md)).
- **Smoke that blocks sight, for mods:** an effect can hide what is behind it from the computer's soldiers and dogs, while shots pass: a smoke
  grenade, or smoke that a mission's script starts ([how](Data_Tables.md#smoke-that-cannot-be-seen-through)). The game's own effects are as before.
- **The radio for artillery attack** (item 244) works in multiplayer. In the original the other players' games crash when a strike ends, and only
  one of its shells does damage. A map offers it with `<ITEM item_id="244" item_num="1"/>` in its `ALLOWEDITEMS` in `mpmaplist.txt`.
  With this radio and the one for air raids (item 243) everyone near the caller now hears what is said
  ([more](HD2_1.12_Improved_Fixes.md#the-radios-for-fire-support)).
- **Version 1.14:** a server takes only players of its own version, so OpenHD2 does not play with the original, 1.12, or with its
  own 1.13. The
  [1.12-compatible build](https://github.com/RellHaiser/OpenHD2_game/blob/1.12-compatible/docs/1.12_Compatible_Build.md) plays with
  the original, and not with this one.
- **Internet games:** the list of servers comes from a community master server at `openhd2.org`, and a server lists itself there. GameSpy's
  is gone. Nothing has to be added to the hosts file. `Tables\OpenHD2\multiplayer.toml` can name another master server.
- **The right speed:** the game's clock keeps up with real time at every frame rate. The original's way of counting it loses 3 to 5 %, as
  measured in this port.
- **Prisoners in co-op:** a player who joins later can tie up and search the enemies who surrendered before he came, and the server lets
  nobody tie up an enemy who is armed or far away.
- **CD keys** are not checked, by the server or the game.
- **Crash reports:** `OpenHD2.RPT` beside the executable, with the call stack.
- **Server launcher:** a new version of the game's, for Windows and Linux ([how](../tools/server_launcher/README.md)).

## For makers of maps and models

The engine draws these when a map asks for them. There is no setting, and no map of the game uses them. The first three are written in the
user properties of a mesh's frame in the `.4ds` file ([format](../ls3df/docs/4ds_format.md)); [render_device.md](../ls3df/docs/render_device.md)
explains their numbers. Every renderer draws all four.

| What | How | Example |
|---|---|---|
| A texture that moves: rivers, drifting clouds | `uvscroll <u> <v>`, in textures a second | `uvscroll 0.04 -0.01` |
| Ripples that bend the reflection on water. The material needs a texture and an environment texture, multiplied × 2 (operation 4) and read by the reflection vector (source 0 or 1); without these the key does nothing. Water Reflections does not mirror the scene in it | `ripples <bend> <growth> <speed>` | `ripples 0.1 0.1 -0.75` |
| Trees and bushes that sway in the wind | `sway <x> <z> <bottom> <top> <path> <seconds>` | `sway 0.04 0.03 0 6 1 1.3` |
| A reflection that stays in its place while the player looks around | the material's [flags](../ls3df/docs/4ds_format.md): environment coordinates from source 1 (the bits `0x00007000`) | `0x00001000` |

**A vehicle with several guns:** every seated gunner holds his own. In the original all of them hold the first pair of grips in the vehicle, the dummies
`LWS` and `RWS`. OpenHD2 takes the pair below the gunner's `SEAT<nn>` first, then `LWS<nn>` and `RWS<nn>` with the seat's number, then the original's. For
a model that is also for the original, give one gun the plain names. The others get the numbered ones, and their seats leave out the digit 1 in their properties (`SEAT8`
for `SEAT18`): in the original those gunners keep their hands in their laps, and in OpenHD2 they hold their guns.

<div align="center">

<img src="docs/images/logo.png" alt="OpenHD2" width="160">

# OpenHD2

**A community remaster of *Hidden & Dangerous 2: Sabre Squadron***

Modern renderers, widescreen, low input lag, 64-bit, Linux and macOS builds, fuller co-op, custom campaigns, mods and many fixes.<br>
Built on the [HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron) decompilation.

[![Build](https://img.shields.io/github/actions/workflow/status/RellHaiser/OpenHD2_game/build.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=build)](https://github.com/RellHaiser/OpenHD2_game/actions/workflows/build.yml)
[![Tests](https://img.shields.io/github/actions/workflow/status/RellHaiser/OpenHD2_game/tests.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=tests)](https://github.com/RellHaiser/OpenHD2_game/actions/workflows/tests.yml)
[![Last commit](https://img.shields.io/github/last-commit/RellHaiser/OpenHD2_game/main?style=flat-square)](https://github.com/RellHaiser/OpenHD2_game/commits/main)
[![Issues](https://img.shields.io/github/issues/RellHaiser/OpenHD2_game?style=flat-square)](https://github.com/RellHaiser/OpenHD2_game/issues)
[![Pull requests](https://img.shields.io/github/issues-pr/RellHaiser/OpenHD2_game?style=flat-square)](https://github.com/RellHaiser/OpenHD2_game/pulls)

![Windows](https://img.shields.io/badge/Windows-x64-0078D6?style=flat-square)
![Linux](https://img.shields.io/badge/Linux-x64%20%7C%20arm64-FCC624?style=flat-square&logo=linux&logoColor=black)
![macOS](https://img.shields.io/badge/macOS-arm64%20%7C%20x64-333333?style=flat-square&logo=apple&logoColor=white)
![FreeBSD](https://img.shields.io/badge/FreeBSD-server-AB2B28?style=flat-square&logo=freebsd&logoColor=white)
![Renderers](https://img.shields.io/badge/renderers-Direct3D%2012%20%7C%20Vulkan%20%7C%20Metal%20%7C%20OpenGL-5C2D91?style=flat-square)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-Ninja-064F8C?style=flat-square&logo=cmake&logoColor=white)
[![Decompilation](https://img.shields.io/badge/based%20on-HD2__SabreSquadron-4B5320?style=flat-square&logo=github&logoColor=white)](https://github.com/RellHaiser/HD2_SabreSquadron)
![Needs the original game](https://img.shields.io/badge/needs-the%20original%20game-8B0000?style=flat-square)

[Highlights](#highlights) · [Downloads](#downloads) · [Installing](#installing) · [Platforms](#platforms) · [Mods](#mods) · [Building](#building) · [Documentation](#documentation) · [Contributing](#contributing) · [Licences](#licences)

</div>

---

> [!IMPORTANT]
> OpenHD2 has no game files in it. You need your own copy of *Hidden & Dangerous 2: Sabre Squadron*, version 1.12, for
> example from GOG or Steam.

## About

*Hidden & Dangerous 2* is Illusion Softworks' squad shooter about the SAS in the Second World War. OpenHD2 gives it a new
executable, engine and dedicated server that run on today's systems and can be improved further, and uses the data of the
game you have.

It is based on a decompilation: the original program, written again as readable C++. That work goes on in
[HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron), which stays as close to the original as it can. This
repository builds on it with improvements and new features, most of them optional settings.

## Highlights

- **Modern renderers:** Direct3D 12, Vulkan, Metal and OpenGL, with sun shadows, water reflections, ambient occlusion and more.
- **Made for today's screens:** real widescreen with a HUD that is not stretched, HUD size and field-of-view settings, any resolution, and
  up to 240 frames a second.
- **Quick to react:** a low latency mode shows your input sooner. On a fast PC the screen shows it 6 to 7 ms after the game reads it,
  instead of 24 to 26.
- **64-bit, on Windows, Linux and macOS:** native builds, with the settings in the game's own menu.
- **Better sound:** 3D sound for headphones, walls that muffle, and rooms that echo.
- **Fuller co-op:** the host can allow what only single player had: carrying bodies, and uniforms as a disguise. Knife takedowns
  can go by where the two soldiers stand, in single player too.
- **Custom campaigns and missions:** a folder or a single file each, with a place of their own in the menu.
- **Mods without overwriting files:** put an archive in the `Mods` folder, take it out again.
- **Multiplayer stays open:** a dedicated server of its own, and a list of Internet servers from a community master server, in
  place of GameSpy's, which is gone. This is version 1.14: the original, 1.12, and this
  game refuse each other. To play with the original's servers and players, take the 1.12-compatible build.

**[All features and settings →](docs/Features.md)**

## Installing

### Downloads

<!-- downloads: made by tools/build/downloads.py, do not edit -->

<table>
<tr><th rowspan="2" width="180" align="left">System</th><th colspan="2">OpenHD2 <a href="https://github.com/RellHaiser/OpenHD2_game/releases/tag/v1.13.3">v1.13.3</a><br><sub>30 December 2026</sub></th><th colspan="2">1.12-compatible <a href="https://github.com/RellHaiser/OpenHD2_game/releases/tag/v1.12.4">v1.12.4</a><br><sub>30 December 2026</sub></th></tr>
<tr><th width="160">x64</th><th width="160">arm64</th><th width="160">x64</th><th width="160">arm64</th></tr>
<tr>
<td><img alt="Windows" src="https://img.shields.io/badge/Windows-0078D6?style=flat-square"></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-windows-x64.7z"><b>⬇&nbsp;17.4&nbsp;MB</b></a></td>
<td align="center">–</td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-windows-x64.7z"><b>⬇&nbsp;6.3&nbsp;MB</b></a></td>
<td align="center">–</td>
</tr>
<tr>
<td><img alt="Linux" src="https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black"></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-linux-x64.tar.gz"><b>⬇&nbsp;32.9&nbsp;MB</b></a></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-linux-arm64.tar.gz"><b>⬇&nbsp;32.5&nbsp;MB</b></a></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-linux-x64.tar.gz"><b>⬇&nbsp;46.7&nbsp;MB</b></a></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-linux-arm64.tar.gz"><b>⬇&nbsp;46.2&nbsp;MB</b></a></td>
</tr>
<tr>
<td><img alt="macOS" src="https://img.shields.io/badge/macOS-333333?style=flat-square&logo=apple&logoColor=white"> <sub>11 or later</sub></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-macos-x64.tar.gz"><b>⬇&nbsp;8.5&nbsp;MB</b></a></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-macos-arm64.tar.gz"><b>⬇&nbsp;7.8&nbsp;MB</b></a></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-macos-x64.tar.gz"><b>⬇&nbsp;10.1&nbsp;MB</b></a></td>
<td align="center">not built</td>
</tr>
<tr>
<td><img alt="FreeBSD" src="https://img.shields.io/badge/FreeBSD-AB2B28?style=flat-square&logo=freebsd&logoColor=white"> <sub>server</sub></td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.13.3/OpenHD2-v1.13.3-server-freebsd-x64.tar.gz"><b>⬇&nbsp;33.3&nbsp;MB</b></a></td>
<td align="center">–</td>
<td align="center"><a href="https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-server-freebsd-x64.tar.gz"><b>⬇&nbsp;38.1&nbsp;MB</b></a></td>
<td align="center">–</td>
</tr>
</table>

The **1.12-compatible** build is for playing with the original game: on original servers, and with original players on yours. It leaves out some features ([which ones](https://github.com/RellHaiser/OpenHD2_game/blob/1.12-compatible/docs/1.12_Compatible_Build.md)).

<!-- /downloads -->

### Steps

1. **Copy the game's folder** and work in the copy. The original's programs cannot use
   OpenHD2's files.
2. **Download OpenHD2** for your system from [the table above](#downloads), or [build it](#building).
3. **Extract all of it** into the copied folder, and replace the files that are there.
4. **Run** `OpenHD2.exe`, or `./OpenHD2` on Linux and macOS. On a Mac, [allow the files](#macos) first.

<details>
<summary><b>Tips and troubleshooting</b></summary>

- **In a window:** start it with `-window`, whatever the settings say.
- **Folder names:** avoid ` -c` and `-cmd` in them. The game looks for these switches anywhere in the command line, and starts
  as a console without a window.
- **Everything together:** the package's `LS3DF.dll` and `rw_data.dll` belong to `OpenHD2.exe`. It crashes with the original
  `LS3DF.dll`, and mods need this `rw_data.dll`.
- **Linux** also needs OpenAL Soft and a Vulkan or OpenGL 3.3 driver.
- **New versions:** when it starts, the game asks GitHub for the newest version's number, sends nothing about you, and offers
  the download page if yours is older. LOOK FOR UPDATES in the game options turns it off. (Not in the 32-bit Windows version.)
- **After a crash,** `OpenHD2.RPT` beside the executable says where it was. Please attach it to an
  [issue](https://github.com/RellHaiser/OpenHD2_game/issues). The next crash overwrites it.
- **A more useful crash report (Windows x64):** if you can make the crash happen again, first put the `.pdb` files of your version beside
  `OpenHD2.exe`. The report then names the functions it was in. You don't need them to play.
  Download: <!-- symbols: made by tools/build/downloads.py, do not edit -->[v1.12.4 (1.12-compatible)](https://github.com/RellHaiser/OpenHD2_game/releases/download/v1.12.4/OpenHD2-v1.12.4-windows-x64-symbols.7z)<!-- /symbols -->.

</details>

## Platforms

| System | Architecture | Game | Server | Renderers |
|---|---|:---:|:---:|---|
| **Windows** | `x64` | ✅ | ✅ | OpenGL · Direct3D 12 · Vulkan |
| **Linux** | `x64` `arm64` | ✅ | ✅ | OpenGL · Vulkan |
| **FreeBSD** | `x64` | untested | ✅ | – |
| **macOS** | `arm64` (Apple silicon) | ✅ | ✅ | OpenGL · Metal |
| **macOS** | `x64` (Intel) | untested | untested | OpenGL · Metal |

OpenGL is the default. The renderer can be changed in the game's Setup menu, with the other settings.

### macOS

The packages are not signed by an Apple developer, so macOS stops their files with a warning. To allow them, extract the package
into the copied game folder and run this there in Terminal, once, before the first start:

```bash
xattr -dr com.apple.quarantine .
```

## Mods

Put a mod's `.dta` archive in a `Mods` folder beside the executable. Its files go before the game's, and taking it out again
undoes it. **MODS** in the main menu shows them, turns them on and off and sets their order (`Mods/load_order.txt`), and `Mods/mods.log` says what was loaded. Several mods can change the
same [data table](docs/Data_Tables.md), each its own values: [how mods work together](docs/Mods.md).

A folder in `Mods` that is laid out like the game's is a mod too. For those who make mods, `hd2mod` is beside the game: it converts the original's
tables, checks a mod, shows what each mod changes, and packs a folder into one file ([how](docs/Mods.md#hd2mod)):

```
hd2mod check MyMod
hd2mod pack MyMod
```

More in the [guide to mods](docs/Mods.md), in [rw_data's documentation](rw_data/README.md#mods), and in the
[mission scripting reference](docs/HD2_Mission_Scripting_Language.md) for missions of your own. Items, surfaces, soldiers,
animations, sounds, multiplayer maps, the rules, music, films and more can be changed in text files: [data tables](docs/Data_Tables.md).

### Custom campaigns

A campaign, or a collection of single missions, is a folder in `Campaigns` with a `campaign.xml`, or all of it in one `.dta` file in
`Mods`. It is played from **Custom Campaigns** and **Custom Missions** in the Single Player menu, and has its own saved games and
progress. The [guide](docs/Custom_Campaigns.md) has all of it, with examples.

## Dedicated server

```bash
OpenHD2DS -cmd -exec ServerConfigs/NAME.cfg
```

It runs in a folder with the game's data. The [server launcher](tools/server_launcher/README.md) edits the configurations and
starts it from a window, with the [co-op options](docs/Features.md#game) too. Details:
[hd2ds_sabresquadron](hd2ds_sabresquadron/README.md).

## Building

OpenHD2 builds with CMake 3.21, Ninja and Python 3. No game files are needed.

**Windows:** Visual Studio with the C++ tools and its *C++ Clang compiler for Windows* component, in the *x64 Native Tools*
prompt:

```bash
cmake --preset windows-x64-clang
cmake --build --preset windows-x64-clang
```

**Linux:** Clang and `libvorbis-dev`:

```bash
cmake --preset linux
cmake --build --preset linux
```

Everything lands in `build/<preset>/bin`. This copies the game into a game folder (`--component server` for the server):

```bash
cmake --install build/linux --prefix "/path/to/the/game" --component game
```

The other presets, what each needs, the options, the packages and CI are in [tools/build](tools/build/README.md).

## Repository

| Path | Contents |
|---|---|
| [`src`](src) | The game: gameplay, AI, physics, menus, multiplayer, scripts |
| [`ls3df`](ls3df/README.md) | The LS3D engine, `LS3DF`: graphics, sound, video, input |
| [`ls3drf`](ls3drf/README.md) | The dedicated server's engine, `LS3DRF`: without graphics or sound |
| [`rw_data`](rw_data/README.md) | The game's archives and the `Mods` folder |
| [`hd2ds_sabresquadron`](hd2ds_sabresquadron/README.md) | What only the dedicated server has; the rest of it is `src` |
| [`tools`](tools/README.md) | Building, tests, debugging, the server launcher |
| [`data`](data) | OpenHD2's own [data tables](docs/Data_Tables.md) and the texts of its menus, built into the programs |
| [`docs`](docs) | Documentation |
| [`licenses`](licenses) | Licences of the [third-party code](#licences) in this repository |

Paths under `_re/` in comments and documents are in [HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron).

## Documentation

**Playing and modding**

- [All features and settings](docs/Features.md)
- In detail: [graphics and engine options](ls3df/docs/ls3df_ini.md), [fixes and game options](docs/HD2_1.12_Improved_Fixes.md)
- [Mods and how they work together](docs/Mods.md)
- [Custom campaigns and missions](docs/Custom_Campaigns.md)
- [Mission scripting language](docs/HD2_Mission_Scripting_Language.md)
- [Making weapons](https://github.com/RellHaiser/OpenHD2_mod/blob/main/docs/Weapon_Pipeline.md), with its scripts in OpenHD2_mod
- [`.4ds` models](ls3df/docs/4ds_format.md) and [`.5ds` animations](ls3df/docs/5ds_format.md)
- [Flowing rivers, rippling water, swaying trees](docs/Features.md#for-makers-of-maps-and-models) for maps of your own

**Working on the code**

- [Known bugs and quirks of the game](docs/HD2_Known_Bugs_and_Quirks.md) and [of the server](docs/HD2DS_Known_Bugs_and_Quirks.md)
- [Data tables](docs/Data_Tables.md): what can be changed in text files
- [Game data that is fixed in the code](docs/HD2_Hardcoded_Game_Data.md)
- [64-bit and other systems](docs/Cross_Platform_64bit_Plan.md)
- [Renderers](ls3df/docs/render_device.md), [sound](ls3df/docs/sound_device.md), [video](ls3df/docs/video_device.md) and
  [input](ls3df/docs/input_device.md)

## Contributing

- **Bugs:** open an [issue](https://github.com/RellHaiser/OpenHD2_game/issues) with your system, the renderer, what you did, and
  `OpenHD2.RPT` if there is one.
- **Code:** pull requests go to `main`. Follow the style around you, keep a change of behaviour behind an option, and leave
  the network format as it is: the 1.12-compatible build has this code too, and has to play with original clients and servers.
- **The original's code,** and what matches it, belongs in
  [HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron).
- **Third-party code or libraries:** add them to [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md), with their licence.

## Licences

OpenHD2 uses these projects, with thanks to their authors:

| Project | Used for | Licence |
|---|---|---|
| [SDL 3](https://github.com/libsdl-org/SDL) | Graphics, window and input | zlib |
| [OpenAL Soft](https://github.com/kcat/openal-soft) | Sound | LGPL 2 or later |
| [FFmpeg](https://ffmpeg.org) | Video | LGPL 2.1 or later |
| [libogg](https://github.com/xiph/ogg) and [libvorbis](https://github.com/xiph/vorbis) | Music | BSD 3-Clause |
| [LZ4](https://github.com/lz4/lz4) | Compression in mod archives (`rw_data`, changed) | BSD 2-Clause |
| [toml++](https://github.com/marzer/tomlplusplus) | Reading the data tables | MIT |
| [FidelityFX CAS](https://github.com/GPUOpen-Effects/FidelityFX-CAS) | Sharpening (changed) | MIT |
| [DirectShow base classes](https://github.com/microsoft/Windows-classic-samples) | Video in the 32-bit Windows build (rewritten) | MIT |

[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) has the details. Every package has it too, with the licence texts at
its end. The source code of FFmpeg and OpenAL Soft is beside the packages, as `third-party-sources`.

**Sharing a package:** keep `THIRD-PARTY-NOTICES.txt` in it, and offer `third-party-sources` with it.

## Legal

OpenHD2 is an unofficial, non-commercial community project. It is not affiliated with the developers or publishers of
*Hidden & Dangerous 2*. The game, its name and its content belong to their respective owners.

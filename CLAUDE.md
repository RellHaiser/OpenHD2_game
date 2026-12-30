# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

OpenHD2 is a remaster of *Hidden & Dangerous 2: Sabre Squadron*, built on a decompilation
([HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron)) that stays faithful to the original. This repository adds fixes and
features. Paths under `_re/` in comments and documents are in HD2_SabreSquadron, not here.

**No game data or assets in this repository:** never commit the game's files (`.dta`, original DLLs, unpacked data), nor models, animations,
textures, sounds or changed copies of its text files. Those go into the companion mod, [OpenHD2_mod](https://github.com/RellHaiser/OpenHD2_mod),
whose `mod/` folder is laid out like the game's (`Models` ...). Preferably it holds only what we made or modified. The guide to
making weapons and the scripts for models and animations are there too. New data of our own that is plain text does belong here, in `data/`:
values (`data/tables`) and the texts of our menus and messages (`data/texts`, [Texts](#texts)).

## Commands

CMake 3.21, Ninja and Python 3. On Windows, run from Visual Studio's *x64* (or *x86*) *Native Tools* prompt, matching the preset. All
presets, options, packaging and how to make a release: `tools/build/README.md`.

```bash
cmake --preset windows-x64-clang            # or linux, macos-arm64, freebsd, windows-x86-clang, windows-x86 (MSVC)
cmake --build --preset windows-x64-clang    # into build/<preset>/bin; --target game | dedicated_server | ls3df | ls3drf | rw_data
cmake --build --preset windows-x64-clang --target CMakeFiles/game.dir/src/game/actor.cpp.obj   # one file (.o off Windows)
ctest --preset windows-x64-clang            # the tests that need no game files
ctest --preset windows-x64-clang -R test_hud_shape      # one test
cmake --install build/windows-x64-clang --prefix "<game folder>" --component game   # or server
```

New `.cpp` files under `src/` are picked up by the next build.

Harness suites (parts of `src/` built with a faked engine; separate from ctest, and CI runs them on every pull request):

```bash
python tools/harness/run_suites.py --portable           # all but the MSVC one
python tools/harness/run_suites.py "net.*" shots        # by name or pattern; --list prints them
```

On Windows they need 32-bit MinGW at the path written in `run_suites.py` and each `.bat`. Off Windows they use `$CXX`, on x86-64 only.

Checks, by what was changed:

| Changed | Run |
|---|---|
| `ls3df/` or `ls3drf/` | `python ls3df/tools/check.py`, `python ls3drf/tools/check.py` (also in ctest): system and device calls stay in the backends |
| A shared header (`win_types.h`, `ci_path.h`, `rw_data.h`, `layout.h`, `ms_rand.h`) | Copy it over its other copies, then `python tools/checks/check_shared.py`. |
| An engine class, or `src/ls3d/i3d.h` / `igraph.h` | `python tools/checks/engine_layout.py` and `engine_vtables.py` |
| The engine's shaders | `python tools/checks/metal_shaders.py` |
| CMake files | `python tools/build/compare_builds.py A.exe B.exe` on `windows-x86` builds from before and after |

The engines' differential tests (`ls3df_tests`, `ls3drf_tests`) need the original game (`HD2_DIR`) and a 32-bit Windows build.

## Architecture

**Binaries.** `OpenHD2` (`src/` + `ls3df`) and `OpenHD2DS`, the dedicated server (the same `src/` compiled with `HD2_DEDICATED`, +
`ls3drf`). Both also link `rw_data`, the `.dta` archive layer and `Mods` folder.

- A change in `src/` nearly always affects both programs: build both `game` and `dedicated_server`. Server code goes in
  `#ifdef HD2_DEDICATED` blocks. The client-only files the server leaves out are listed in `hd2ds_sabresquadron/CMakeLists.txt`, and
  `hd2ds_sabresquadron/src/*_ds.cpp` has empty stand-ins: a new function in a client-only file that shared code calls needs one there.
- `ls3drf` began as a cut-down copy of `ls3df`; a fix in one does not reach the other.

**The game and engine boundary.** `src/ls3d/i3d.h` and `igraph.h` are a hand-written mirror of the engine's classes, not its headers. The game
calls virtual methods by slot and reads fields by offset (`LS3D_OFFSET(x86, x64)`, `LS3D_ENGINE(client, server)`), so slot order and offsets
must match both engines. `LS3D_LAYOUT32` asserts the original's layouts in 32-bit builds only.

**Inside the game** (`src/game`, `src/net`, `src/script`, `src/common`):

- `app.cpp` has `WinMain`/`main` and the main loop (`RunGame`). `C_GameApp` (`game_app.h`) owns the application states (menus, mission,
  debriefing); `C_game` (`game.h`) is the running mission; `mission_loader.cpp` loads its scene.
- Subsystems are `C_Module` globals (`module.h`: physics, items, scripts, sight, sound, actors, shots, camera ...). `ModuleManager` broadcasts
  init, `Tick`, `Update`, mission start and stop, save and load, and `WriteState`/`ReadState` (a joining client's full state) to them. The
  module id is also its saved-game chunk id and its network channel.
- Game objects derive from `C_Actor` (`actor.h`), created by `E_ActorType`. The big classes are split over many files: `human_*.cpp`,
  `vehicle_*.cpp`, `car_*.cpp`, `interface_*.cpp` (the HUD).
- **Roles.** Single player runs a server and a client pass in one process. `g_gameRole` (`GAME_ROLE_*`, `pending.h`) says which sides run
  here; the client test is constant false in the dedicated server.
- `src/net`: game packets go over the game's own UDP transport (`C_NetTransport`, session port + 1); only the session uses DirectPlay 8,
  through `transport.h`, with a native implementation for portable builds. See `src/net/transport.md`.
- `data/tables/*.toml` hold values the original had in its code, built into both programs; `Tables\OpenHD2\*.toml` changes them, and the
  original's tables (`docs/Data_Tables.md`). A value for items, holsters or materials goes there, not into an `if` on a number.
- `src/script` compiles and runs the missions' scripts (`docs/HD2_Mission_Scripting_Language.md`).

**The engine** (`ls3df/src`): the scene graph and renderer (`i3d`), window and textures (`igraph`), sound (`isnd`). Everything
system-specific is behind devices with interchangeable backends: `gfx` (Direct3D 8, SDL_GPU, OpenGL), `audio`, `input`, `platform`, `video`. Each has a
document in `ls3df/docs`.

**Platform macros** (`win_types.h`): `LS3D_POSIX` is off Windows; `LS3D_PORTABLE` is POSIX or 64-bit Windows. Portable builds keep all settings in
`settings.ini`; 32-bit Windows uses the registry, `HD2_Improved.ini` and `LS3DF.ini`, and the dedicated server `HD2_Improved.ini`.

## Rules for changes

- **Keep a change of behaviour behind an option.** The usual path: a reader in `improved_options.cpp`, documented in the header's comment; a row in
  `settings_keys.h` (the Options menu is built from it); its texts in `data/texts` ([Texts](#texts)); `docs/Features.md` and
  `docs/HD2_1.12_Improved_Fixes.md`.
- **An option that affects other players** is the host's: it goes through `host_options.h`, not this machine's setting. The simulation fixes ask
  `host_options::SimulationFixes()`.
- **Leave the network format as it is.** The `1.12-compatible` branch gets this code through merges from `main` and plays with original clients
  and servers (`compat_112.h`, `game_version.h`). Saved games stay compatible too.
- **Keep the original's quirks** unless a fix is intended. `Quirk kept` marks a deliberate oddity, not a bug to tidy up. The bug lists are
  `docs/HD2_Known_Bugs_and_Quirks.md` (game) and `docs/HD2DS_Known_Bugs_and_Quirks.md` (server).
- **`windows-x86` (MSVC) is the reference build.** CI does not build it, nor any 32-bit one: do it by hand. Floating-point results
  matter: 32-bit builds use x87 on purpose, others switch off contraction, and the flags in `cmake/` are deliberate.
- **Frame rates go above the original's 100.** What the original does once per frame needs `frame_steps.h`.
- **Third-party code or libraries** go into `THIRD-PARTY-NOTICES.md` with their licence (`tools/build/README.md`, *Licences*).

## Texts

Our own texts are in `data/texts/<language>.txt`, in UTF-8, and built into both programs (`src/game/port_texts.h`). A new text gets a new key in
every file there. A line is `<key>    "<text>"`, the keys in order. `python tools/checks/port_texts.py` checks the files and the keys that the code
uses (also in ctest).

- **Take the next free key from 24000 to 24999:** `port_texts.py --next` prints it. The original has none there, in any language (checked in
  December 2026).
- **A key must not be one of the original game's.** The game keeps the first text it has for a key, and ours are added after the loaded text files.
  So a text file in the game's `Text/<language>`, a player's or a mod's, can also change one of ours. After all of them come the mods' tables
  `Tables\OpenHD2\texts\<language>.toml`, which can change any text (`src/game/text_table.h`, `docs/Data_Tables.md`).
- The code shows a text with `g_texts.Get(id)`, as the original's. The words are only in the files, the English ones too. A language that has no file
  shows them in English.
- A text can have the characters of the language's Windows code page (Czech 1250, the others 1252), without typographic quotes and dashes: the game's
  fonts have none.

## Server commands and hd2sm

The server manager, hd2sm ([OpenHD2_ServerManager](https://github.com/RellHaiser/OpenHD2_ServerManager), Rust), has to be kept up to date with every
server command added, renamed or changed here. **This matters most for a command the server takes only before it hosts:** nobody can set it
on a running server, so hd2sm has to write it into the config it starts the server with. A change here that adds a command is not finished until
hd2sm has it too: make that change in its repository, or say plainly that it is still to be done.

Here, a new command is:

- a keyword in `src/net/net_console_commands.cpp` (`KEYWORDS` and its `KEY_` id, before `rpctoken`, which stays last);
- a row in `SETTINGS` in `src/net/rpc_game.cpp`, which says when it can be set: `SETTING_SWITCH` at any time, `SETTING_LAUNCH_SWITCH` only before
  the session starts;
- for a host's option, a line in the config that `src/game/mp_settings.cpp` writes for the server started from the Create Server screen;
- its name, its values and when it can be set in `hd2ds_sabresquadron/docs/management-protocol.md`.

In hd2sm (`crates/hd2sm-core/src` unless named otherwise):

- `console.rs` has a copy of the keyword table, in the same order, and each keyword's id is its place in it;
- `model.rs` and `rules.rs` have the profile's setting, which the start script (`script.rs`) sends;
- `diff.rs` (`openhd2_hot`) says whether a running server takes it or needs a restart. It must agree with `rpc_game.cpp`;
- `crates/hd2sm-web` has it in the profile editor, and `docs/07-operator-guide.md` in the table of OpenHD2's own settings.

## Comment conventions

- `// 0x0048d950` after a function or global is its address in the original executable, `(DS 0x...)` the original server's; `+0x08` is a member's
  original offset. Keep them when moving code. New code has none.
- `Fix:` is a crash or memory bug fixed without changing play; `Fix (1.12-improved, <ID>)` a fix of a bug by its ID in the lists above;
  `(Port)` something the original does not have.

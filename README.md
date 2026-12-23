# Hidden & Dangerous 2: Sabre Squadron — C++ source port

A reconstruction of the game client of *Hidden & Dangerous 2: Sabre Squadron* (Illusion Softworks)
as readable, compilable C++, written from the decompiled 32-bit executable. The engine is LS3D; the
port keeps its structure, names and data formats so that it can stand in for the original code.

This repository holds no files of the game. Running anything built from it needs an installed copy
of the game and its data.

## Status

**Runnable (2026-11-06).** The port builds into `OpenHD2.exe`, a drop-in replacement for the original
executable, entirely from the hand-ported sources. It has been played from the main menu to the end of
missions, in single player and as a multiplayer client. In play, its combat against the AI has so far
seemed identical to the original's.

No live game logic is known to be left unported: 10,777 of the executable's functions are ported, and what
remains is compiler library code, small helpers the port keeps inline, or code the original cannot reach.
That rests on a sweep of the remaining functions, not on a proof (see [TRIAGE.md](https://github.com/RellHaiser/HD2_SabreSquadron/blob/ce34da13de59fceb23c74440a79f22088c4c76a7/_re/TRIAGE.md)).

Tested by playing:

- **Single player:** every mission loads. Africa1, Africa2 and Africa6 played to the end, with the
  end-of-mission screen and stat increases. Part of the Tutorial's training, Africa5 and Operation Snowball.
- **Gameplay:** infantry weapons, grenades, launchers, explosives, fixed machine guns, vehicles and their
  weapons, the aqualung and submarines, squad orders, the tactical map, stealth and disguise, the
  inventory, saving and loading in a mission.
- **Multiplayer, as a client:** an internet server and a LAN server, in deathmatch, cooperative, occupation
  and objectives; a cooperative game with other people on the original's dedicated server.
- **Other:** full screen and windowed, sound, the video settings' gamma slider.

Not tested yet:

- Hosting from the game with another player joined. (LAN and internet listen servers have been started and spawned in;
  no report yet of another player joining.) The port's dedicated server has hosted a client: see
  [hd2ds_sabresquadron](hd2ds_sabresquadron/README.md).
- The other missions past loading, the few squad orders that need particular gear, and a side-by-side
  measurement against the original of how the fights balance.

Known problem: one crash while healing a teammate in a cooperative game, not explained yet.

[RUNNING.md](https://github.com/RellHaiser/HD2_SabreSquadron/blob/ce34da13de59fceb23c74440a79f22088c4c76a7/_re/RUNNING.md), in the old repository, keeps the details: the bugs found by running, the tools
and what was exercised.

## Running

You need an installed copy of the game, *Hidden & Dangerous 2: Sabre Squadron* version 1.12, and a build of
[LS3DF](https://github.com/RellHaiser/LS3DF), the engine port (its `main` branch is in `ls3df/`). Work in a
copy of the game's folder.

1. Build the port (below) and put its `LS3DF.dll` in the folder. **The game's original
   `LS3DF.dll` does not work with the port**: it writes 16 bytes through 12-byte results, which a modern
   compiler's stack layout does not survive, so it crashes loading a mission. An older LS3DF build lacks
   the fixes for rain, loading a saved game and the sky.
2. Put `OpenHD2.exe` in the folder too, with `OpenHD2.pdb` if you want crash
   reports with names.
3. Run `OpenHD2.exe`. It uses the folder's `rw_data.dll`, Bink and Vorbis libraries, and the installed
   game's settings and data as they are.

- `-window` runs in a window whatever the game's setup says. This is the port's own switch.
- Do not use `-c`: it is the console mode, and hides the window. The game looks for ` -c` and `-cmd` with a
  plain text search, so avoid them in folder names too.
- A crash writes `OpenHD2.RPT` next to the executable, with the call stack. The next crash overwrites it.

## Building

The port builds with CMake and Ninja on Windows, Linux and FreeBSD. On Windows it needs Visual Studio with the C++ x86
tools, Python 3, and `dlltool` from LLVM or MinGW. In Visual Studio's *x86 Native Tools* prompt, from the repository
root:

```bash
cmake --preset windows-x86
```

```bash
cmake --build --preset windows-x86
```

The game, the dedicated server and their DLLs land in `build/windows-x86/bin`. To copy what the game needs into its
folder (`--component server` for the server's):

```bash
cmake --install build/windows-x86 --prefix "C:\Games\Hidden and Dangerous 2 copy" --component game
```

- `windows-x86` is Microsoft's compiler. The releases are Clang's, `windows-x86-clang`, which also needs Visual Studio's
  *C++ Clang compiler for Windows* component. Both are 32-bit: the game's math depends on their x87 floats.
- `windows-x86-debug` stops at wrong call conventions and stack overruns, and is the first thing to try when something
  goes wrong.
- On Linux use the preset `linux` or `linux-gcc`. [tools/build/README.md](tools/build/README.md) has the other presets,
  what each needs, and how to run the tests.
- The icon, `src/resources/hd2.ico`, is the port's own, not the original game's.

### CI

`.github/workflows/build.yml` builds the 32-bit Windows release (Clang) and the reference (MSVC) as required jobs, and
Windows x64, Linux and FreeBSD, whose packages are released too, as jobs that may fail. It also makes the packages, which `release.yml` publishes for a tag.

## Approach

- **Hand ports (`src/`, except `src/tier1`).** Each subsystem is rewritten from the decompilation and the
  assembly into C++ that follows the original's naming style: `C_Class`, `S_Struct`, PascalCase methods,
  `m_` members. Declarations carry the original address as a `// 0x00XXXXXX` comment.
- **Tier 1 (`src/tier1`).** A generated, mechanical translation of the whole program, which kept every
  function present while the hand port proceeded. It is not part of the executable, and is kept for
  reference.
- **Behaviour.** The original's behaviour is kept, including its oddities (commented `Quirk kept`). Plain
  crash and memory bugs are fixed (commented `Fix:`). Copy protection is dropped.
- **Validation.** Ported code is checked against the original's assembly and, for engine-heavy parts, run in
  test harnesses against stub engines and the game's own data (vehicle models, scripts, tables), with
  mutation testing of the tests. Since it became runnable, the port has also been tested by playing it,
  comparing with the original where something looks wrong.

Related ports, each a drop-in for the game's own DLL: [LS3DF](https://github.com/RellHaiser/LS3DF) (the
engine) and [rw_data](https://github.com/RellHaiser/rw_data) (the archives). The port needs LS3DF; rw_data is
optional. Both are included here as subtrees (`ls3df/`, `rw_data/`). `ls3drf/` holds LS3DRF, the engine without
sound or rendering that the dedicated server loads; it is maintained here (its old repository, readher/LS3DRF, is
archived). The game's joystick DLL, `IJoy.dll`, is not needed: nothing in the port calls it. Its port is kept in
[IJOY](https://github.com/RellHaiser/IJOY).

## Layout

| Path | Contents |
|---|---|
| `src/common` | Strings (`C_str`), chunked data files (`C_chunk`), configuration files, file wrappers |
| `src/ls3d` | The LS3D engine interfaces the game uses: math, `I3D_*` (scene, frames, visuals), `IGraph`, `rw_data` |
| `src/game` | The game: app core and modules, actors (humans, vehicles, items, ...), AI, physics, interface, sound |
| `src/net` | Multiplayer: the network game, transport, replication, console commands, GameSpy, the firewall |
| `src/script` | The mission script language |
| `src/tier1` | Generated code (see above), not built into the executable |
| `tools` | Build scripts, tests, test harness, checks, debugging tools, and model and animation (`.4ds`, `.5ds`) tools ([index](tools/README.md)) |
| `ls3df` | The LS3D engine DLL, `LS3DF.dll` ([RellHaiser/LS3DF](https://github.com/RellHaiser/LS3DF), kept in sync with `git subtree --prefix=ls3df`); builds on its own too, and has its own tests |
| `rw_data` | The virtual file system DLL, `rw_data.dll` ([RellHaiser/rw_data](https://github.com/RellHaiser/rw_data), kept in sync with `git subtree --prefix=rw_data`); `src/ls3d/rw_data.h` forwards to its header; builds on its own too |
| `ls3drf` | The dedicated server's engine DLL, `LS3DRF.dll`: LS3DF's port without sound, video, input or the render device (began as [readher/LS3DRF](https://github.com/readher/LS3DRF), now archived: this folder is its source). Its code began as a copy of LS3DF's, so LS3DF's fixes are carried over by hand ([how](ls3drf/README.md#source-and-ls3df)) |
| `hd2ds_sabresquadron` | The dedicated server, `HD2DS_SabreSquadron.exe`: built from `src/` with `HD2_DEDICATED`; hosts maps and a client has played on it ([status](hd2ds_sabresquadron/README.md#status)) |
| `docs` | [Mission scripting language reference](docs/HD2_Mission_Scripting_Language.md), [custom campaigns](docs/Custom_Campaigns.md) |

### The reverse-engineering workspace

The `_re` folder (decompilation exports, Ghidra scripts, the differential test harnesses, review notes and logs) is
not in this repository, except for the harness suites that need no game files, now in
[tools/harness](tools/harness/README.md). It is kept in HD2_SabreSquadron, [as it was at the move](https://github.com/RellHaiser/HD2_SabreSquadron/tree/ce34da13de59fceb23c74440a79f22088c4c76a7/_re).
Where the documents or comments here name a path under `_re/`, it is a path there.

## Legal

This is an unofficial, non-commercial reconstruction for preservation and study, not affiliated
with the game's developers or publishers. *Hidden & Dangerous 2* and its content belong to their
respective owners.

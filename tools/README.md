# Tools

Run the Python scripts from the repository root. Each file's header has its usage.

## Build (`build/`)

How to build, test and package the port, and the scripts CMake and CI use: see [build/README.md](build/README.md).

## Tests (`tests/`)

`ctest --preset NAME` runs `test_rpc`, `test_crash_report`, `test_settings_store`, `test_frame_clock`, `test_frame_steps`,
`test_hud_shape`, `test_item_table` and `test_material_table`, with rw_data's tests and the engines' boundary checks
([build/README.md](build/README.md#tests)). The others run by themselves:

| Test | What it tests |
|---|---|
| `test_collision.py` | The level collision loader, on an installed game's archives (`--game`) |
| `compiler_floats.cpp`, `compare_compilers.py` | Two compilers' floating-point results, bit for bit ([build/README.md](build/README.md#clang-on-windows)) |
| `x87_vs_sse2.bat` | The 32-bit build's x87 arithmetic against SSE2 (32-bit MSVC) |

## Test harness (`harness/`)

31 suites that test the port's own code (network, script module, physics, actors, shots and more) with the engine faked.
They need a compiler and no game files: see [harness/README.md](harness/README.md).

## Checks (`checks/`)

| Check | What it compares |
|---|---|
| `check_shared.py` | The copies of the shared portability headers, which must be identical |
| `engine_layout.py`, `engine_vtables.py`, `vtable_audit.py` | `src/ls3d`'s mirror of the engine's classes with the engines' own layouts, virtual tables and arguments (CI runs the first) |
| `macos_layout.py` | On a Mac: the engines' and the game's classes on arm64 with those on x86_64 |
| `check_package.py` | A package's files with the list of them, its data with `data/`, its notices with the licences it needs, its libraries with what the engine takes from them (CI runs it) |
| `macos_package.py` | On a Mac: a package's libraries load, and its server and game start |
| `metal_shaders.py` | The engine's Metal shaders with the sources they are made of, and with the bindings the renderer uses (CI runs it) |
| `layout_offsets.py` | A class's layout with its members' original offset comments (32-bit MinGW) |
| `ds_port_compare.py` | Which functions compile differently for the dedicated server (with the commands of the `windows-x86` build) |
| `name_audit.py` | Model and animation names in the source with the unpacked game's files |

## Data tables (`tables/`)

`convert_items.py` and `convert_materials.py` translate a table of the original game into OpenHD2's format, whole or only what a mod changes
([docs](../docs/Data_Tables.md#converting-an-original-table)).

## Debugging a running game or server (`debug/`)

| Tool | What it does |
|---|---|
| `debugrun.cpp` | A small debugger: runs the game and logs exceptions and stacks |
| `send_keys.ps1`, `shot.ps1`, `to_menu.ps1` | Send input to the running game, take a picture of its window, skip the opening videos |
| `client_coverage.py`, `port_symbols.py` | The functions a run of the `windows-x86-coverage` build entered; the original addresses each function ports |
| `ls3df_cov.cpp` | The functions of the original `LS3DF.dll` a program runs, for `ls3df/tests` |
| `ds_conlog.cpp`, `ds_conlog_compare.py` | Log a dedicated server's console; compare two logs |
| `ds_relay.py`, `ds_packets.py`, `dp8_packets.py` | Record the traffic between a client and a server; decode it |
| `ds_query.py` | Send GameSpy queries to a server |

## This folder

- `rename.py` renames an identifier everywhere in `src/`.
- `dump4ds.py`, `hd2_4ds.py`, `hd2_5ds.py`, `render4ds.py` and the `build_*.py` scripts here work on models and
  animations; `gun_clearance.py` and `roof_contact.py` measure them.
- `weapon_check.py` checks a weapon's model for the frames, names and limits the game needs ([Making weapons](../docs/Weapon_Pipeline.md)).
- `sculta.py`, `shapes.py`, `bake.py`, `paint.py`, `surf.py`, `hands.py` and `weapon_kit.py` make a weapon from a script: shape, texture, models on a
  donor's rig and check pictures ([Making weapons](../docs/Weapon_Pipeline.md#with-the-scripts)). They need numpy and Pillow.
- `holster_patcher.py` edits the holster table in an executable.
- `server_launcher/` is the dedicated server's launcher ([README](server_launcher/README.md)).

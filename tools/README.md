# Tools

Run the Python scripts from the repository root. Each file's header has its usage.

## Build (`build/`)

`build_game.py`, `build_rw_data.py`, `build_check.py` (every source compiled, with diagnostics) and `link_check.py`,
with the shared toolchain and the packaging scripts: see [build/README.md](build/README.md). `penter.cpp` is what
`build_game.py --coverage` links in. `cl32.bat` runs the newest Visual Studio's 32-bit `cl`.

## Tests (`tests/`)

| Test | What it tests |
|---|---|
| `test_rpc.py` | The dedicated server's management protocol. Needs no game files |
| `test_crash_report.py` | The crash report off Windows. Needs no game files |
| `test_settings_store.py` | The settings store and the registry calls over it. Needs no game files |
| `test_collision.py` | The level collision loader, on an installed game's archives (`--game`) |
| `x87_vs_sse2.bat` | The 32-bit build's x87 arithmetic against SSE2 (32-bit MSVC) |

## Test harness (`harness/`)

24 suites that test the port's own code (network, script module, physics, actors, shots and more) with the engine faked.
They need a compiler and no game files: see [harness/README.md](harness/README.md).

## Checks (`checks/`)

| Check | What it compares |
|---|---|
| `check_shared.py` | The copies of the shared portability headers, which must be identical |
| `engine_layout.py`, `engine_vtables.py`, `vtable_audit.py` | `src/ls3d`'s mirror of the engine's classes with the engines' own layouts, virtual tables and arguments |
| `layout_offsets.py` | A class's layout with its members' original offset comments (32-bit MinGW) |
| `ds_port_compare.py` | Which functions compile differently for the dedicated server (MSVC) |
| `name_audit.py` | Model and animation names in the source with the unpacked game's files |

## Debugging a running game or server (`debug/`)

| Tool | What it does |
|---|---|
| `debugrun.cpp` | A small debugger: runs the game and logs exceptions and stacks |
| `send_keys.ps1`, `shot.ps1`, `to_menu.ps1` | Send input to the running game, take a picture of its window, skip the opening videos |
| `client_coverage.py`, `port_symbols.py` | The functions a `build_game.py --coverage` run entered; the original addresses each function ports |
| `ls3df_cov.cpp` | The functions of the original `LS3DF.dll` a program runs, for `ls3df/tests` |
| `ds_conlog.cpp`, `ds_conlog_compare.py` | Log a dedicated server's console; compare two logs |
| `ds_relay.py`, `ds_packets.py`, `dp8_packets.py` | Record the traffic between a client and a server; decode it |
| `ds_query.py` | Send GameSpy queries to a server |

## This folder

- `rename.py` renames an identifier everywhere in `src/`.
- `dump4ds.py`, `hd2_4ds.py`, `hd2_5ds.py`, `render4ds.py` and the `build_*.py` scripts here work on models and
  animations; `gun_clearance.py` and `roof_contact.py` measure them.
- `holster_patcher.py` edits the holster table in an executable.
- `server_launcher/` is the dedicated server's launcher ([README](server_launcher/README.md)).
- `address_ledger.py`, `coverage_map.py` and `port_stats.py` read the reverse-engineering data in `_re/`, which this
  repository no longer has. They run only in HD2_SabreSquadron.

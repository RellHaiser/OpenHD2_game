# Building the port

The port builds with CMake and Ninja, here, in CI and for the release packages.

`CMakeLists.txt` builds the game, the dedicated server, their engines (LS3DF and LS3DRF) and rw_data, all into
`build/<preset>/bin`. It needs CMake 3.21, Ninja and Python 3.

| Preset | Compiler | Also needed |
|---|---|---|
| `linux`, `linux-debug` | Clang | libvorbisfile (`libvorbis-dev`) |
| `linux-gcc` | GCC | the same |
| `macos` | Apple Clang | `brew install ninja libvorbis` |
| `freebsd` | Clang | `pkg install cmake ninja python3 curl libvorbis` |
| `windows-x86`, `windows-x86-debug` | MSVC, 32-bit: **the reference build** | Visual Studio's *x86 Native Tools* prompt; LLVM or MinGW, for `dlltool` |
| `windows-x86-coverage` | the same, recording which functions of the game run ([client_coverage.py](../debug/client_coverage.py)) | the same |
| `windows-x64` | MSVC, 64-bit | Visual Studio's *x64 Native Tools* prompt |

```bash
cmake --preset linux
```

```bash
cmake --build --preset linux
```

- **One target:** add `--target game`, `dedicated_server`, `ls3df`, `ls3drf` or `rw_data` to the second command.
- **The headers of SDL3, OpenAL Soft and FFmpeg** are taken from `SDL3_DIR`, `OPENAL_DIR` and `FFMPEG_DIR`, else from
  `deps/` beside the checkout, else downloaded into the build folder. The engine loads the libraries themselves when
  the game runs.
- **One file:** `--target CMakeFiles/game.dir/src/game/actor.cpp.o` compiles that file alone, for the game (`.obj` with
  MSVC).
- **New source files** are found by themselves at the next build.
- **Installing:** `cmake --install build/linux --prefix DIR --component game` (or `server`) copies the executable and its
  libraries into an installed game's folder.
- **The DLLs of SDL3, OpenAL Soft and FFmpeg:** on Windows, when those three folders have them, the build puts them
  beside `LS3DF.dll`, and installing copies them.

Options, added to the first command as `-DNAME=ON` or `-DNAME=OFF`:

| Option | Default | What it does |
|---|---|---|
| `HD2_CLIENT` | on | Builds the game and LS3DF. Off, the server needs no libvorbisfile or engine headers. |
| `HD2_SERVER` | on | Builds the server and LS3DRF. |
| `HD2_TESTS` | on | Builds the tests that need no game files. |
| `HD2_FETCH_HEADERS` | on | Downloads the engine headers when they are not found. |
| `HD2_LARGE_ADDRESS_AWARE` | on | Lets the 32-bit Windows executables use up to 4 GB. |
| `HD2_COVERAGE` | off | Records which functions run. |
| `HD2_ASAN` | off | Builds the game with AddressSanitizer (MSVC). |

`rw_data/` and `ls3df/` also build on their own (`cmake -G Ninja -S ls3df -B build`), as in their own repositories.

## Tests

```bash
ctest --preset linux
```

This runs the tests that need no game files. Each preset has it, except `windows-x86-coverage`.

| Test | What it tests |
|---|---|
| `rw_data_test_ci_path`, `rw_data_test_dta`, `rw_data_test_mods` | rw_data: its path layer, its log against the original's, its Mods folder ([run_test.py](../../rw_data/tests/run_test.py)). On 32-bit Windows `rw_data_test_dta` also runs the original `rw_data.dll`, when `RW_DATA_ORIGINAL` names it |
| `test_rpc` | The dedicated server's management protocol, over the loopback |
| `test_settings_store` | The settings store and the registry calls over it (not in 32-bit Windows builds, which use the registry) |
| `test_crash_report` | The crash report's signal handler (not on Windows) |
| `ls3df_boundaries`, `ls3drf_boundaries` | Each engine's Windows, Direct3D and other system calls stay in their backends (`tools/check.py` of each) |

The engines' own tests compare them with the original DLLs, so they need the game and the `windows-x86` preset. The
targets `ls3df_tests` and `ls3drf_tests` build them: see [ls3df](../../ls3df/README.md#tests) and
[ls3drf](../../ls3drf/README.md#tests). The other tests and checks are in [tools/README.md](../README.md).

## Keeping the reference build the same

The 32-bit MSVC build must not change its code. `cmake/PlainFlags.cmake` leaves out the flags CMake adds by itself, and
the objects link in a fixed order. `compare_builds.py` compares two builds of a binary, section by section: run it on
builds from before and after a change to the CMake files.

```bash
python tools/build/compare_builds.py A/HD2_Port.exe B/HD2_Port.exe
```

## Packages

`package.py` gathers a build into a folder and an archive, to be copied into an installed game's folder:

```bash
python tools/build/package.py build/linux-gcc
```

It makes `build/linux-gcc/package/hd2-port-linux-x64.tar.gz`, or `hd2-port-windows-x86.7z` from `build/windows-x86`.
`--bundle DIR` adds the libraries that `linux_bundle.sh` or `windows_bundle.py` gathered (SDL3, FFmpeg, and OpenAL Soft
on Windows).

## Files here

| File | What it is |
|---|---|
| `package.py` | Makes the packages. |
| `linux_bundle.sh`, `windows_bundle.py`, `ffmpeg_win32.sh` | Gather or build the libraries a package brings along. |
| `engine_headers.sh` | Downloads the headers of SDL3, OpenAL Soft and FFmpeg. |
| `compare_builds.py` | Compares two builds of a binary. |
| `penter.cpp` | Records the functions that run, for `HD2_COVERAGE`. |
| `msvc.py`, `cl32.bat` | Find and run Visual Studio's compiler, for the checks and tests that call it themselves. |

## CI

`.github/workflows/build.yml` builds everything with the presets and runs their tests, and `release.yml` runs it for a tag. None of its
jobs needs game files.

| Job | Preset | Also | Package |
|---|---|---|---|
| Windows x86 MSVC (required) | `windows-x86` | the tests | `hd2-port-windows-x86.7z` |
| Windows x64 MSVC | `windows-x64` | the tests, the engine layouts | |
| Ubuntu GCC, x86_64 and arm64 | `linux-gcc` | the tests | `hd2-port-linux-<arch>.tar.gz` |
| Ubuntu Clang, x86_64 and arm64 | `linux` | the same | |
| FreeBSD x86_64 Clang, in a VM | `freebsd` | the same | `hd2-port-server-freebsd-x64.tar.gz` |

Only the Windows x86 job must pass for a release: another one that fails leaves its package out.

- `macos.yml` builds the `macos` preset, on `main` and by hand (Actions, macOS, Run workflow). macOS is not supported
  yet, and GitHub often has no Mac free.
- `tests.yml` runs the harness suites ([tools/harness](../harness/README.md)).

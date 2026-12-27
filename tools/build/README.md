# Building the port

The port builds with CMake and Ninja, here, in CI and for the release packages.

`CMakeLists.txt` builds the game, the dedicated server, their engines (LS3DF and LS3DRF) and rw_data, all into
`build/<preset>/bin`. It needs CMake 3.21, Ninja and Python 3.

| Preset | Compiler | Also needed |
|---|---|---|
| `linux`, `linux-debug` | Clang | libvorbisfile (`libvorbis-dev`) |
| `macos-arm64`, `macos-x64` | Apple Clang, for Apple silicon and for Intel Macs; either Mac builds both | `brew install ninja`, and libvorbisfile ([macos_bundle.sh](#packages), or on Apple silicon `brew install libvorbis`) |
| `freebsd` | Clang | `pkg install cmake ninja python3 curl libvorbis` |
| `windows-x86`, `windows-x86-debug` | MSVC, 32-bit: **the reference build** | Visual Studio's *x86 Native Tools* prompt; LLVM or MinGW, for `dlltool` |
| `windows-x86-coverage` | the same, recording which functions of the game run ([client_coverage.py](../debug/client_coverage.py)) | the same |
| `windows-x64-clang`, `windows-x86-clang` | Clang (`clang-cl`), 64-bit, **the Windows release**, and 32-bit ([more](#clang-on-windows)) | Visual Studio's *x64* or *x86 Native Tools* prompt, and its *C++ Clang compiler for Windows* component |

The 32-bit Windows presets are for building by hand: CI does not build them, and no release has their packages. After a change to
code that only they compile, or that has to match the original's layouts (`LS3D_LAYOUT32`), build `windows-x86` yourself.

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
| `rw_data_test_dta_pack` | The archive packer: a mod too large for one archive is spread over several ([test_dta_pack.py](../../rw_data/tests/test_dta_pack.py)) |
| `test_rpc` | The dedicated server's management protocol, over the loopback |
| `test_settings_store` | The settings store and the registry calls over it (not in 32-bit Windows builds, which use the registry) |
| `test_frame_clock`, `test_frame_steps` | The main loop's clock and frame limit, and what the original does once a frame, at frame rates above 100 |
| `test_hud_shape` | Where the unstretched HUD's edges are for each shape of screen, and the limits of its size |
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
python tools/build/compare_builds.py A/OpenHD2.exe B/OpenHD2.exe
```

## Clang on Windows

`windows-x86-clang` and `windows-x64-clang` build everything with Clang and its linker, against Microsoft's headers and
C runtime. The Windows release is the 64-bit one's. MSVC's `windows-x86` stays the reference, whose code the port's
changes are checked against. Before Clang took over the releases (2026-12-23), its build was played, and the engines'
tests against the original DLLs passed with it.

Use a Clang that Visual Studio's C++ library accepts: its own (`where clang-cl` should name `VC\Tools\Llvm\x64\bin`
first), or a newer LLVM.

What else was compared, without the game's files (Clang 22.1 against MSVC 14.52, 32-bit):

- **The engines' maths** (`compare_math`, with MSVC's `LS3DRF.dll` in the original's place): the same bits, 100,000
  rounds of each function.
- **The arithmetic the game's code is made of** (`tools/tests/compiler_floats.cpp`), at the 24-bit x87 precision the
  game sets: the same bits, but for the three exceptions below. The 64-bit builds' are the same without exception.
- **The files:** the same exports and ordinals. The executables import the engine and rw_data by name, where MSVC's
  import by number. Windows XP has not been tried.
- **Tests that need no game:** `ctest`, the crash report's test (`tools/harness/script_module/crash_test.cpp`) and the
  sound, window, level-of-detail and other tests of LS3DF have the same results.

The exceptions:

- An integer beyond 2^24 turned into a float: MSVC rounds it to a float first, Clang only with the next operation. The
  result can differ in its last bit.
- A value that leaves a float's range on the way (above 3.4e38, or below 1.2e-38): Clang can keep it in an x87 register,
  where MSVC stores infinity or zero.
- A float cast to an integer type that cannot hold it, which C++ leaves undefined.

At the x87's full precision many more results differ in the last bit. That is what the code before the game's first
frame, and on other threads, runs at.

To run the engines' tests again, on a PC with the game (`HD2_DIR` names its folder):

```bat
cmake --preset windows-x86-clang
cmake --build --preset windows-x86-clang --target ls3df_tests ls3drf_tests
python ls3drf\tests\run_tests.py build\windows-x86-clang\ls3drf-tests
```

LS3DF's tests are run one by one, from `build\windows-x86-clang\ls3df-tests`: see [ls3df](../../ls3df/README.md#tests).

When the release has a bug, build the same commit with MSVC (`windows-x86`), to see whether Clang is the cause.

To compare two compilers' arithmetic, build `--target compiler_floats` with each preset, then:

```bat
build\windows-x86\tests\compiler_floats_game.exe msvc.bin --pc24
build\windows-x86-clang\tests\compiler_floats_game.exe clang.bin --pc24
python tools\tests\compare_compilers.py msvc.bin clang.bin
```

## Packages

`package.py` gathers a build into a folder and an archive, to be extracted into an installed game's folder:

```bash
python tools/build/package.py build/linux
```

It makes `build/linux/package/OpenHD2-linux-x64.tar.gz`, or `OpenHD2-windows-x64.7z` from `build/windows-x64-clang` (and
`OpenHD2-windows-x86.7z` from `build/windows-x86-clang`, by hand only). Each has the game and the dedicated server, with the files
at the top of the archive: no folder is around them.
`--bundle DIR` adds the libraries that `linux_bundle.sh` or `windows_bundle.py` gathered (SDL3, FFmpeg, and OpenAL Soft
on Windows). Windows x64 needs it: the game's `vorbisfile.dll` is 32-bit, so its bundle has a 64-bit one.

macOS needs it too. Its libraries are built first, because LS3DF links one of them (`x64` instead of `arm64` for Intel Macs, which
also needs `nasm`):

```bash
sh tools/build/macos_bundle.sh arm64 build/bundle-arm64
cmake --preset macos-arm64 -DVORBISFILE_LIBRARY="$PWD/build/bundle-arm64/libvorbisfile.3.dylib"
cmake --build --preset macos-arm64
python3 tools/build/package.py build/macos-arm64 --bundle build/bundle-arm64
python3 tools/checks/macos_package.py build/macos-arm64/package/OpenHD2-macos-arm64
```

The last line loads every library of the package and starts the server and the game without data.

### Licences

Each package has `THIRD-PARTY-NOTICES.txt` and a `licenses` folder with the licence of all third-party code in it.
`package.py` stops when one is missing, or when a library is not in the list of `third_party.py`. For a new library:

1. Add it to `LICENSES` in `third_party.py`, and have the script that gathers it put its licence into the bundle's
   `licenses`.
2. Add it to [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md) and the main README.
3. If it is under the LGPL, add its source to `write_sources` in `third_party.py`.

The LGPL asks for the source of FFmpeg and OpenAL Soft beside the packages that have them. CI makes that archive:

```bash
python tools/build/third_party.py sources OpenHD2-third-party-sources.tar.gz
```

## Files here

| File | What it is |
|---|---|
| `package.py` | Makes the packages. |
| `linux_bundle.sh`, `macos_bundle.sh`, `windows_bundle.py`, `ffmpeg_windows.sh`, `vorbis_win64.sh` | Gather or build the libraries a package brings along. |
| `third_party.py` | The licences a package needs, and the archive of the LGPL libraries' sources. |
| `downloads.py` | Fills the download table of the main README from the published releases. |
| `engine_headers.sh` | Downloads the headers of SDL3, OpenAL Soft and FFmpeg. |
| `compare_builds.py` | Compares two builds of a binary. |
| `penter.cpp` | Records the functions that run, for `HD2_COVERAGE`. |
| `msvc.py`, `cl32.bat` | Find and run Visual Studio's compiler, for the checks and tests that call it themselves. |

## CI

`.github/workflows/build.yml` builds everything with the presets and runs their tests, and `release.yml` runs it for a tag. None of its
jobs needs game files.

| Job | Preset | Also | Package |
|---|---|---|---|
| Windows x64 Clang (required) | `windows-x64-clang` | the tests | `OpenHD2-windows-x64.7z` |
| Ubuntu Clang, x86_64 and arm64 | `linux` | the tests | `OpenHD2-linux-<arch>.tar.gz` |
| FreeBSD x86_64 Clang, in a VM | `freebsd` | the same | `OpenHD2-server-freebsd-x64.tar.gz` |
| Third-party sources (required) | – | – | `OpenHD2-third-party-sources.tar.gz` |

Only Windows x64 (with the job that makes its FFmpeg) and the sources must pass for a release: another one that fails leaves its
package out.

- `macos.yml` builds, tests and packages the `macos-arm64` and `macos-x64` presets, on `main` and by hand (Actions, macOS,
  Run workflow), and `release.yml` runs it for a tag. Its packages are the artifacts `OpenHD2-macos-arm64` and
  `OpenHD2-macos-x64`. Pull requests do not run it, and a release goes out without them if need be: GitHub often has no Mac free.
- `downloads.yml` fills the README's download table ([`downloads.py`](downloads.py)) when a release is published, and commits
  that to `main`. The 1.12-compatible build has columns of its own: its releases have a tag on that branch that
  starts with `v1.12.` (`v1.12.1`) or ends in `-1.12`. The numbers are in [`game_version.h`](../../src/game/game_version.h).
- `tests.yml` runs the harness suites ([tools/harness](../harness/README.md)), and the check of the game's mirror of the engines' classes
  ([`engine_layout.py`](../checks/engine_layout.py), 32-bit and 64-bit). A release does not wait for it.

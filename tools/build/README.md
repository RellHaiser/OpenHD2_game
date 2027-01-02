# Building the port

The port builds with CMake and Ninja, here, in CI and for the release packages. To publish a version, see
[Making a release](#making-a-release).

`CMakeLists.txt` builds the game, the dedicated server, their engines (LS3DF and LS3DRF) and rw_data, all into
`build/<preset>/bin`. It needs CMake 3.21, Ninja and Python 3 (3.12 for making packages).

| Preset | Compiler | Also needed |
|---|---|---|
| `linux`, `linux-debug` | Clang | libvorbisfile (`libvorbis-dev`) |
| `macos-arm64`, `macos-x64` | Apple Clang, for Apple silicon and for Intel Macs; either Mac builds both | `brew install ninja`, and libvorbisfile (`brew install libvorbis`) or, for Intel Macs, `STATIC_LIBS_DIR` (below) |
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

- **One target:** add `--target game`, `dedicated_server`, `ls3df`, `ls3drf` `rw_data` or `hd2mod` to the second command.
- **The headers of SDL3, OpenAL Soft and FFmpeg** are taken from `SDL3_DIR`, `OPENAL_DIR` and `FFMPEG_DIR`, else from
  `deps/` beside the checkout, else downloaded into the build folder. The engine loads the libraries themselves when
  the game runs.
- **One file:** `--target CMakeFiles/game.dir/src/game/actor.cpp.o` compiles that file alone, for the game (`.obj` with
  MSVC).
- **New source files** are found by themselves at the next build.
- **SDL3 and Vorbis inside the engine:** the 64-bit packages' LS3DF has them linked in. Such a build needs their static
  libraries first (on Windows from the *x64 Native Tools* prompt):

  ```bash
  python tools/build/static_libs.py build/static-libs
  cmake --preset linux -DSTATIC_LIBS_DIR="$PWD/build/static-libs"
  ```

  Other builds load SDL3 when the game runs, and link the system's libvorbisfile. For developing there is no difference.
- **Installing:** `cmake --install build/linux --prefix DIR --component game` (or `server`) copies the executable, its
  libraries and the [data tables](../../docs/Data_Tables.md) (`Tables/OpenHD2`) into an installed game's folder.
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
| `test_update_check`, `test_downloads` | What the update check makes of the update file (not in 32-bit Windows builds), and the file and tag check themselves |
| `test_frame_pacer` | `LowLatency`'s frame pacing: the frames and the delay on a made-up CPU and GPU |
| `test_hud_shape` | Where the unstretched HUD's edges are for each shape of screen, and the limits of its size |
| `test_item_table` and the other `test_*_table`, `test_*_tables`, `test_fpv_animations`, `test_sounds`, `test_map_list`, `test_campaign_changes` | The [data tables](../../docs/Data_Tables.md): the built-in files have the original's values, and what changed, wrong and new values do |
| `test_table_layers` | Several [mods](../../docs/Mods.md)' tables and texts over each other, and what the mods say of themselves |
| `test_hd2mod` | [`hd2mod`](../../docs/Mods.md#hd2mod), on a made-up game's folder: a mod made, converted, checked and packed ([test_hd2mod.py](../tests/test_hd2mod.py)) |
| `test_hd2mod_schema` | What [`hd2mod schema`](../hd2mod/schema.md) says of the tables, against the game's own checks: a mod with every value at its limits, and past them ([test_hd2mod_schema.py](../tests/test_hd2mod_schema.py)) |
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
`OpenHD2-windows-x86.7z` from `build/windows-x86-clang`, by hand only). Each has the game, the dedicated server and [`hd2mod`](../../docs/Mods.md#hd2mod), with the files
at the top of the archive: no folder is around them.

Of `data/`, the tables are in `Tables/OpenHD2`, where players and mods can change them. The programs have the tables and the texts
built in as well. The texts are not files in the package: a player's or a mod's own text file changes them ([how](../../CLAUDE.md#texts)).

The 64-bit Windows build's `.pdb` files, for the function names in a crash report, go into
`OpenHD2-windows-x64-symbols.7z`; the 32-bit package has them in it.
`--bundle DIR` adds the libraries that `ffmpeg.sh` (Linux), `windows_bundle.py` or `macos_bundle.sh` gathered (FFmpeg, OpenAL
Soft but on Linux, and SDL3 for 32-bit Windows). The build of a 64-bit package needs `STATIC_LIBS_DIR` ([above](#building-the-port)):
`package.py` takes the licences of SDL3 and Vorbis from there, and stops without them.

For macOS (`x64` instead of `arm64` for Intel Macs, which also needs `nasm`):

```bash
sh tools/build/macos_bundle.sh arm64 build/bundle-arm64
python3 tools/build/static_libs.py --arch arm64 build/static-arm64
cmake --preset macos-arm64 -DSTATIC_LIBS_DIR="$PWD/build/static-arm64"
cmake --build --preset macos-arm64
python3 tools/build/package.py build/macos-arm64 --bundle build/bundle-arm64
python3 tools/checks/macos_package.py build/macos-arm64/package/OpenHD2-macos-arm64
```

The last line loads every library of the package and starts the server and the game without data.

CI checks every package with [`check_package.py`](../checks/check_package.py): its files, its licences, that all of `data/` is in it, and that its libraries
load and have the functions the engine calls. It has the list of each package's files: a new one goes in there.

```bash
python tools/checks/check_package.py build/linux/package/OpenHD2-linux-x64.tar.gz
```

### Licences

Each package has `THIRD-PARTY-NOTICES.txt`: the notices, and after them the licence texts of all third-party code in it.
`package.py` stops when one is missing, or when a library is not in the list of `third_party.py`. For a new library:

1. Add it to `LICENSES` in `third_party.py`, and have the script that gathers it put its licence into the bundle's
   `licenses`. One that is linked into LS3DF goes into `IN_LS3DF` instead, since no file shows that it is there. **Never an LGPL
   library:** a player must be able to replace those.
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
| `static_libs.py` | Builds SDL3 and Vorbis as static libraries, for LS3DF in the 64-bit packages. |
| `ffmpeg.sh` | Builds FFmpeg for a package: one library with what LS3DF calls, or five DLLs for 32-bit Windows. |
| `macos_bundle.sh`, `windows_bundle.py` | Gather or build the libraries a package brings along. |
| `third_party.py` | The licences a package needs, and the archive of the LGPL libraries' sources. |
| `downloads.py` | Fills the download table and the symbols' link of the main README from the published releases, and makes the update file, `updates.json`. |
| `check_tag.py` | Checks that a release's tag has the version of its code. |
| `engine_headers.sh` | Downloads the headers of SDL3, OpenAL Soft and FFmpeg. |
| `compare_builds.py` | Compares two builds of a binary. |
| `penter.cpp` | Records the functions that run, for `HD2_COVERAGE`. |
| `msvc.py`, `cl32.bat` | Find and run Visual Studio's compiler, for the checks and tests that call it themselves. |

## CI

`.github/workflows/build.yml` builds everything with the presets and runs their tests, and `release.yml` runs it for a tag. None of its
jobs needs game files.

A push or pull request that changes only files in `docs` folders runs neither this nor `tests.yml` and `macos.yml`: nothing there is
built, tested or packaged. One other file is enough to run them all, a `README.md` too. By hand they always run (Actions, Run workflow).

| Job | Preset | Also | Package |
|---|---|---|---|
| Windows x64 Clang (required) | `windows-x64-clang` | the tests | `OpenHD2-windows-x64.7z`, `OpenHD2-windows-x64-symbols.7z` |
| Ubuntu Clang, x86_64 and arm64 | `linux` | the tests | `OpenHD2-linux-<arch>.tar.gz` |
| FreeBSD x86_64 Clang, in a VM | `freebsd` | the same | `OpenHD2-server-freebsd-x64.tar.gz` |
| Third-party sources (required) | – | – | `OpenHD2-third-party-sources.tar.gz` |

Only Windows x64 (with the job that makes its FFmpeg) and the sources must pass for a release: another one that fails leaves its
package out.

- `macos.yml` builds, tests and packages the `macos-arm64` and `macos-x64` presets, on `main` and by hand (Actions, macOS,
  Run workflow), and `release.yml` runs it for a tag. Its packages are the artifacts `OpenHD2-macos-arm64` and
  `OpenHD2-macos-x64`. Pull requests do not run it, and a release goes out without them if need be: GitHub often has no Mac free.
- `downloads.yml` fills the README's download table and its link to the symbols ([`downloads.py`](downloads.py)) when a release is published, and commits
  that to `main`. The 1.12-compatible build has columns of its own: its releases have a tag on that branch that
  starts with `v1.12.` (`v1.12.1`) or ends in `-1.12`. The numbers are in [`game_version.h`](../../src/game/game_version.h).
- `updates.yml` then publishes `updates.json` on GitHub Pages, for the game's [update check](../../src/game/update_check.h). It
  always runs on `main`, for both builds. The repository's Settings, Pages, Source has to be *GitHub Actions*,
  and the custom domain `updates.openhd2.org`: the address built into the released games, so it has to stay.
- A release's tag has to be its code's version, `v1.13.1` or `v1.13` for 1.13.0: `release.yml` stops at another one
  ([`check_tag.py`](check_tag.py)). A tag that is no version (`v2026-12-17-1.12`) makes a release that the update check never offers.
- `tests.yml` runs the harness suites ([tools/harness](../harness/README.md)), and the check of the game's mirror of the engines' classes
  ([`engine_layout.py`](../checks/engine_layout.py), 32-bit and 64-bit). A release does not wait for it.

## Making a release

There are two lines of releases, each from its own branch with its own version in
[`game_version.h`](../../src/game/game_version.h):

| Build | Branch | Tag |
|---|---|---|
| Full game | `main` | `v1.14`, `v1.14.1` |
| 1.12-compatible | `1.12-compatible` | `v1.12.3` |

The tag's own copy of `release.yml`, `package.py` and `downloads.yml` makes the release. So merge `main` into `1.12-compatible`
before a release there: without that it has the old ones.

1. **Set the version** in `game_version.h`, higher than the last release's of that build. A fix raises the third number. The second
   one locks out all players of older versions, so raise it only when they could not play together.
   **Set it in [`test_version.cpp`](../tests/test_version.cpp) too** (`expected`): the test has the version of each build written out, and
   without that the builds fail in their tests, and no draft is made. Commit both files together, and see that Build, macOS and Tests pass on
   that commit. They run by themselves on `main`, except after a change of only `docs` folders; on
   `1.12-compatible` start them by hand (Actions, Run workflow).
2. **Tag that commit and push the tag.** The tag is `v` and the version; a third number of 0 may be left out.

   ```bash
   git tag v1.14
   git push origin v1.14
   ```

   `release.yml` stops at once when the tag is not the code's version.
3. **Look at the draft** that it makes on the Releases page, `OpenHD2 v1.14`:
   - Every system's package is there: windows-x64 (and its symbols), linux-x64, linux-arm64, macos-x64, macos-arm64 and
     server-freebsd-x64. A warning in the run names each that is missing. **Get it before you publish** (*Re-run failed jobs*: the
     draft's job runs again after them): players of a system without a package are not told of the version.
   - Write the text. Try a package.
4. **Publish it**, with *Set as a pre-release* off. *Set as the latest release* is for the full game only.
5. **Look at the update file**, some minutes later. Publishing runs `downloads.yml` (the README's table), and after it `updates.yml`:

   ```bash
   curl https://updates.openhd2.org/updates.json
   ```

   It has to name the new version, its tag and all its packages (FreeBSD's is not in the list). From then on, older versions offer it
   when they start.

What the update check never offers: a draft, a pre-release, a tag that is no version (`v1.14-rc1`), and a version that is not
higher than the player's. Versions up to v1.13.1 and v1.12.2 have no update check, nor have 32-bit Windows builds.

| When | Do |
|---|---|
| The update file still has the old version | See whether *Downloads* and then *Updates* ran (Actions). Run *Updates* by hand, on `main` |
| Files were added to a published release, or replaced | Run *Downloads* by hand: GitHub starts nothing for that. *Updates* follows |
| A published release is bad | Make it a draft or a pre-release: the update file goes back to the version before. Then release a higher version: whoever has the bad one is offered nothing else |
| `updates.openhd2.org` does not answer | Settings, Pages: the source is *GitHub Actions*, the custom domain is set. Its CNAME record points to `rellhaiser.github.io` |

To see the question in the game before publishing, start an older version with `HD2_UPDATE_FILE` naming a file like `updates.json` that has
a higher version.

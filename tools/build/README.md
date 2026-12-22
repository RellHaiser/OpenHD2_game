# Building the port

The port builds with CMake and Ninja: CI and the release packages use nothing else. The Python scripts it replaces are
still here, and make the same code, but nothing checks that any more: a flag changed in CMake does not reach them.

## CMake

`CMakeLists.txt` builds the game, the dedicated server, their engines (LS3DF and LS3DRF) and rw_data, all into
`build/<preset>/bin`. It needs CMake 3.21, Ninja and Python 3.

| Preset | Compiler | Also needed |
|---|---|---|
| `linux`, `linux-debug` | Clang | libvorbisfile (`libvorbis-dev`) |
| `linux-gcc` | GCC | the same |
| `macos` | Apple Clang | `brew install ninja libvorbis` |
| `freebsd` | Clang | `pkg install cmake ninja python3 curl libvorbis` |
| `windows-x86`, `windows-x86-debug` | MSVC, 32-bit: **the reference build** | Visual Studio's *x86 Native Tools* prompt; LLVM or MinGW, for `dlltool` |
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
- **New source files** are found by themselves at the next build.

Options, added to the first command as `-DNAME=ON` or `-DNAME=OFF`:

| Option | Default | What it does |
|---|---|---|
| `HD2_CLIENT` | on | Builds the game and LS3DF. Off, the server needs no libvorbisfile or engine headers. |
| `HD2_SERVER` | on | Builds the server and LS3DRF. |
| `HD2_FETCH_HEADERS` | on | Downloads the engine headers when they are not found. |
| `HD2_LARGE_ADDRESS_AWARE` | on | Lets the 32-bit Windows executables use up to 4 GB. |
| `HD2_COVERAGE` | off | Records which functions run. |
| `HD2_ASAN` | off | Builds the game with AddressSanitizer (MSVC). |

`rw_data/` and `ls3df/` also build on their own (`cmake -G Ninja -S ls3df -B build`), as in their own repositories.

### Keeping the reference build the same

The 32-bit MSVC build must not change its code. `cmake/PlainFlags.cmake` leaves out the flags CMake adds by itself, and
the objects link in a fixed order. `compare_builds.py` compares two builds of a binary, section by section: run it on
builds from before and after a change to the CMake files.

```bash
python tools/build/compare_builds.py A/HD2_Port.exe B/HD2_Port.exe
```

### Packages

`package.py` gathers a build into a folder and an archive, to be copied into an installed game's folder:

```bash
python tools/build/package.py build/linux-gcc
```

It makes `build/linux-gcc/package/hd2-port-linux-x64.tar.gz`, or `hd2-port-windows-x86.7z` from `build/windows-x86`.
`--bundle DIR` adds the libraries that `linux_bundle.sh` or `windows_bundle.py` gathered (SDL3, FFmpeg, and OpenAL Soft
on Windows).

## The scripts

They share one toolchain module and one data file, which was decision 6 of the 64-bit plan
(`docs/Cross_Platform_64bit_Plan.md`).

| File | What it is |
|---|---|
| `targets.json` | Each target's sources, include directories, defines, flags per compiler family, dependencies and outputs. |
| `toolchain.py` | Finds and drives the compilers: MSVC x86 and x64 (via `vcvars32.bat` / `vcvars64.bat`), clang-cl, GCC, Clang and Apple Clang. It expands `targets.json` into command lines. |

These scripts use the toolchain module:

| Script | Target in `targets.json` | Other toolchains |
|---|---|---|
| `tools/build/build_game.py` | `game` | MSVC x64, GCC and Clang link (the gnu family against the engine's and rw_data's shared libraries: each library's `gnu_lib` in `targets.json`); clang-cl compiles only |
| `hd2ds_sabresquadron/build.py` | `dedicated_server` (inherits `game`) | the same, with LS3DRF |
| `tools/build/build_rw_data.py` | `rw_data` | compile only |
| `tools/build/build_check.py` | `src_check` | the gnu family checks syntax only |
| `tools/build/link_check.py` | `src_check` (its link) | MSVC x86 only |

`ls3df/build.py` and `ls3drf/build.py` keep their own toolchain code for now. `targets.json` lists both
as external libraries: their import libraries and how they are built. Their `gcc` target builds the
POSIX shared library, with the SDL3, OpenAL Soft and FFmpeg headers that `engine_headers.sh` fetches (the
versions the Windows build ships; headers only, since the engine loads those libraries at run time).

### Using them

The default of every script is unchanged: the 32-bit MSVC x87 reference build, with byte-for-byte the
same `cl` and `link` command lines as before the move. Two options choose another compiler:

- `--toolchain msvc|clang-cl|gcc|clang|apple-clang`. The default is `msvc` on Windows, `gcc` on Linux,
  `clang` on FreeBSD, and `apple-clang` on macOS. `$CXX` overrides the gnu family's driver, and
  `$CLANG_CL` overrides clang-cl's.
- `--arch x86|x64|arm64`. The default is `x86` with the msvc family, and the host's architecture otherwise.

For example:

```bash
python tools/build/build_game.py --arch x64
```

```bash
python tools/build/build_check.py src/game --toolchain clang-cl
```

```bash
python tools/build/build_game.py --toolchain gcc --arch x64
```

Every build other than MSVC x86 compiles only, into its own folder (`%TEMP%\hd2_game_msvc_x64`, `/tmp/hd2_game_gcc_x64`
and so on), so its objects never mix with the reference build's. The game is not yet 64-bit clean, and
not yet portable (work streams B and D), so these builds are expected to fail until those streams land.
Their errors are the backlog.

The gnu family always gets the common flags of the plan, `-fno-strict-aliasing -fsigned-char
-ffp-contract=off -fwrapv` (`families.gnu.common` in `targets.json`). clang-cl gets the same flags through
`/clang:`.

### targets.json

Flags are templates, one per compiler family: `msvc` covers cl and clang-cl, and `gnu` covers GCC, Clang
and Apple Clang. Placeholders in them are filled in at build time:

- `{defines}`, `{late_defines}` and `{config_defines}` become `/D…` or `-D…`.
- `{includes}` becomes `/I"…"` or `-I…`.
- `{arch}` becomes the family's architecture flags, for example `/arch:IA32` for MSVC x86.
- `{common}` becomes the common non-MSVC flags.
- `{options}` becomes the flags of script options, such as `--coverage`.
- Any other `{name}` comes from the chosen configuration (`release`, `checked`, `debug`).

The order of the msvc templates is the order the reference command lines always had. Keep it, so the
32-bit binaries do not change. To check a change to the data or the module, dump the command lines that
the scripts would run before and after it (patch `subprocess.run` to record instead of running) and
compare them.

## CI

`.github/workflows/build.yml` builds everything with the CMake presets, and `release.yml` runs it for a tag. None of its
jobs needs game files.

| Job | Preset | Also | Package |
|---|---|---|---|
| Windows x86 MSVC (required) | `windows-x86` | rw_data's tests, the compile check | `hd2-port-windows-x86.7z` |
| Windows x64 MSVC | `windows-x64` | rw_data's tests, the engine layouts, the management protocol | |
| Ubuntu GCC, x86_64 and arm64 | `linux-gcc` | rw_data's tests, the crash report, the management protocol | `hd2-port-linux-<arch>.tar.gz` |
| Ubuntu Clang, x86_64 and arm64 | `linux` | the same | |
| FreeBSD x86_64 Clang, in a VM | `freebsd` | the same | `hd2-port-server-freebsd-x64.tar.gz` |

Only the Windows x86 job must pass for a release: another one that fails leaves its package out.

- `macos.yml` builds the `macos` preset, on `main` and by hand (Actions, macOS, Run workflow). macOS is not supported
  yet, and GitHub often has no Mac free.
- `tests.yml` runs the harness suites ([tools/harness](../harness/README.md)).

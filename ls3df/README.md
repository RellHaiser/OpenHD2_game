# LS3DF.dll — source port

Clean C++17 rewrite of `LS3DF.dll`, the LS3D engine (version 5.59.5, build of 16 August 2004)
that runs Hidden & Dangerous 2 and Sabre Squadron:

- **I3D** — the scene graph (frames, visuals, sectors and portals, lights, sounds, models and
  animation), the renderer, collision queries, lightmaps, the model / scene / animation loaders
  and the vertex / index buffer managers;
- **IGraph** — the window, the Direct3D 8 device, textures and image loading (BMP / TGA / DDS,
  DXT compression), screenshots, DirectInput;
- **IShow** — video into textures (DirectShow, Ogg Vorbis, Bink);
- **ISND** — DirectSound sounds, 3D sounds and the listener, EAX, the voice manager.

It builds into a drop-in replacement DLL: the same 60 exports with the same ordinals
([ls3df.def](ls3df.def)), and the same class layouts and virtual tables, because the game reads
and calls engine objects directly. Every function carries the original's address as a
`// 0x1000xxxx` comment. The original's quirks that the game can observe are kept (and
commented); plain memory bugs (reads of freed memory, overruns, leaks, endless loops) are fixed,
each with a comment. [docs/porting_notes.md](docs/porting_notes.md) lists them by module.

It also runs as a 64-bit library, on Windows, Linux and macOS, with SDL3, OpenAL Soft, FFmpeg, SDL_GPU (Direct3D 12 and Vulkan) and
OpenGL 3.3 (macOS: OpenGL only) in place of Win32 and DirectX. [docs/cross_platform.md](docs/cross_platform.md) tracks that
work. The 32-bit Windows build can use the same backends, chosen in [LS3DF.ini](docs/ls3df_ini.md), and draws with Direct3D 8
without them.

What it can do beyond the original (shadows, water, anti-aliasing, 3D sound and more) is off until it is turned on:
[all features](../docs/Features.md), [the keys in detail](docs/ls3df_ini.md).

The companion port of `rw_data.dll`, the game's data-file layer, is in [rw_data](../rw_data/README.md).

The engine's file formats, as the source reads them: [docs/4ds_format.md](docs/4ds_format.md)
(models and mission scenes) and [docs/5ds_format.md](docs/5ds_format.md) (animations).

## Status

> **It is the engine OpenHD2 runs on**, played in single player, co-op and multiplayer. With the
> original executable it was only tried briefly (October 2026): the menus, two cooperative
> multiplayer missions, the music, and the intro and credits movies, without obvious problems. Much
> of the DLL is also verified against the original by the differential tests below. With the
> original executable, use it in a copy of the game folder and keep the original DLL.

| Part | Verified against the original by |
|---|---|
| Math exports (vectors, matrices, quaternions, planes) | `compare_math`: all 55 bit-exact under the game's FPU precision |
| DXGetErrorString8 | `compare_dxerr8`: 2,067,333 result codes |
| Image resizing | `compare_resize`: 30,000 images |
| Textures: image loaders, conversion, colour keys, mip maps, cache files, DDS / DXT decoding | `compare_texture`: 6,000 cases |
| The DXT (S3TC) encoder | `compare_s3tc`: 23,000 images, 373,000 blocks |
| Sound driver, sounds, 3D sounds, listener, voice manager | `compare_isnd`: 1,000,000 operations on fake DirectSound objects |
| IGraph's keyboard, mouse and timer | `compare_input`: 400,000 operations on fake DirectInput objects |
| IGraph's window procedure and message loop | `compare_window`: 400,000 operations on hidden test windows |
| Frames, lights, cameras, sectors, portals, occluders, areas, models, animation | `compare_frame`: 800,000 random operations |
| Materials | `compare_material`: 800,000 operations |
| Vertex / index buffer managers | `compare_buffers`: 400,000 operations, node for node |
| Meshes, mesh levels, face groups | `compare_mesh`: 500,000 operations |
| Collision queries (rays, picking, moving spheres) | `compare_collision`: 2,000,000 random queries and scene changes |
| The lightmap baker | `compare_lightmap`: 20,000 rounds of bakes and light probes |
| Model, scene, animation and shadow loading | `compare_loader`: all 6,200 of the game's files plus 14 synthetic ones, member by member |
| IShow: Ogg music streaming, Bink movies, AVI and other files through DirectShow, into textures | `compare_show`: 80,000 operations on the game's music and movies, 24 AVI playbacks |
| The OpenAL Soft sound backend (new, optional; the original has none to compare with) | `test_audio_openal`: 190 checks of DirectSound's behaviour, rendered on OpenAL Soft's loopback device |
| The FFmpeg video backend (new, optional) | `test_video_ffmpeg`: beside Bink and DirectShow, all 68 of the game's movies (101,158 frames, 49.7 dB) and AVI graphs frame for frame |
| The SDL3 window, clock and input backends (new, optional) | `test_platform_sdl3`: beside the Win32 window, what IGraph is told for the same messages; all 132 keys, the mouse and the focus rules of the input device |
| The scene's weather: rain and snow particles, their vertices, the weather settings | `compare_weather`: 140,000 frames, every vertex |
| The rest of the renderer, IGraph's device and window creation, ISND start-up, IShow's full-screen playback and drawing | not compared with the original; they run in the game |

The tests are described [below](#tests); each one's header says what it compares and what it
leaves out.

## Using the DLL

The build makes `build\LS3DF.dll` (32-bit, the C runtime linked statically: nothing
to install). In a **copy** of the game folder, replace `LS3DF.dll` with it. It needs the game's own
`rw_data.dll`, `binkw32.dll` and `vorbisfile.dll` / `ogg.dll` (shipped with the game) and the
system's `d3d8.dll`, DirectInput 8 and DirectSound. To play sound through OpenAL Soft instead
([docs/ls3df_ini.md](docs/ls3df_ini.md#sound)), also copy `build\soft_oal.dll` and put
`[Sound]` / `OpenAL=1` in an `LS3DF.ini` next to the DLL. To decode the movies with FFmpeg
instead of Bink ([docs/ls3df_ini.md](docs/ls3df_ini.md#video)), copy the five FFmpeg DLLs from
`build` (`avutil-59.dll`, `avcodec-61.dll`, `avformat-61.dll`, `swscale-8.dll`,
`swresample-5.dll`) and put `[Video]` / `FFmpeg=1` in it. To run the window, keyboard, mouse and
clock on SDL3 ([docs/ls3df_ini.md](docs/ls3df_ini.md#platform)), copy `build\SDL3.dll` and
put `[Platform]` / `SDL3=1` in it.

## Building

Requirements:

- Windows with Visual Studio 2019 or 2022 and its C++ x86 tools ("Desktop development with C++");
  build in its x86 Native Tools prompt;
- CMake 3.21, Ninja and Python 3;
- `dlltool`, LLVM's or MinGW's (32-bit), used to make the import
  libraries of `binkw32`, `rw_data` and `vorbisfile` from [lib/](lib) — set `DLLTOOL` to its
  path if CMake does not find it;
- OpenAL Soft 1.23 or later, 32-bit: its headers to compile, its library to copy next to the DLL
  (`%OPENAL_DIR%`, else `deps\openal-soft-x86` next to the checkout; how to build it:
  [docs/sound_device.md](docs/sound_device.md#the-openal-soft-backend));
- FFmpeg 7.1, a 32-bit shared build: its headers to compile, its five DLLs to copy next to the DLL
  (`%FFMPEG_DIR%`, else `deps\ffmpeg-x86` next to the checkout; how to build a small one:
  [docs/video_device.md](docs/video_device.md#the-ffmpeg-backend));
- SDL 3.2 or later, 32-bit: its headers to compile, `SDL3.dll` to copy next to the DLL
  (`%SDL3_DIR%`, else `deps\sdl3-x86` next to the checkout; how to build it:
  [docs/platform.md](docs/platform.md#the-sdl3-implementation));
- the SDL_GPU backend's shader compiler, `dxc`: the Windows SDK's (installed with Visual Studio's
  C++ tools) for Direct3D 12, and the Vulkan SDK's (`%VULKAN_SDK%`) for Vulkan. Without the
  Vulkan SDK the backend is built for Direct3D 12 only.

```bat
cmake -G Ninja -S . -B build
cmake --build build                         rem the DLL: build\LS3DF.dll (+ .pdb)
cmake --build build --target ls3df_tests    rem the tests: build\ls3df-tests\compare_*.exe
python tools\check.py                       rem check the device boundaries
python tools\check.py --64                  rem compile every source and header for x86-64 with Clang
```

Add `-DCMAKE_BUILD_TYPE=Debug` to the first command for a debug build. On other systems the same commands make
`libls3df.so` or `libls3df.dylib`, without the tests. In the game's repository (HD2_SabreSquadron, OpenHD2_game) the
presets build LS3DF with the rest: the DLL is then in `build\windows-x86\bin`, and the tests in
`build\windows-x86\ls3df-tests`.

## Tests

The tests in [tests/](tests) are differential: each loads the **original** `LS3DF.dll` from your
copy of the game (it is not part of this repository) and compares it with the port, most of them
on random operations with a seed, some on the game's own files. They run the original on fake
Direct3D / DirectSound objects, so they need no graphics or sound hardware. (`compare_show` also
plays test files through Windows' own DirectShow, and the sound card when there is one: without
one, the files with sound fail to open on both sides alike.)

- The original: the test's first argument, else `%HD2_DIR%\LS3DF.dll`, else the `LS3DF.dll` on
  the DLL search path. The game folder must be on `PATH` in any case (the original imports
  `rw_data.dll`, `binkw32.dll`, `vorbisfile.dll` and `ogg.dll` from it). A DLL that is not the
  original MSVC 6 build is refused.
- `compare_loader` loads the port's built DLL (with its `.pdb`) next to
  the original, mounts the game's `.dta` archives, and takes the list of file names from the
  archives unpacked to folders: `%HD2_UNPACKED%`, else `HD2_Unpacked` next to the game folder.
  `compare_weather` loads the built DLL the same way (and needs no game files).
- `compare_show` plays the game's music from the unpacked `Sounds` folder (found the same way) and
  its movies from the game folder's `Gamemovie`.

```bat
set PATH=C:\Games\Hidden and Dangerous 2;%PATH%
cd build\ls3df-tests
compare_math.exe "" 50000 --pc24
compare_frame.exe "" 200000 1
compare_loader.exe "" "" 0 100000
```

Each test prints what it covered and ends with "identical" / "0 differ" (exit code 0) or the
first difference (exit code 1); `compare_loader ... "" all` lists every difference instead.

## Layout

| Path | What |
|---|---|
| `src/core` | log and errors, version, CPU detection, engine start-up (`DllMain`), containers (the original's dynamic array, MSVC 6's multiset) |
| `src/math` | the math exports |
| `src/i3d` | the scene graph, renderer, collision, lightmaps, loaders, buffer managers |
| `src/igraph` | IGraph, textures, image loading and conversion, the DXT encoder, IShow |
| `src/gfx` | the render device all drawing goes through, and its backends: Direct3D 8 (the default), SDL_GPU and OpenGL 3.3; the frame recorder the render tests replay ([docs/render_device.md](docs/render_device.md)) |
| `src/audio` | the sound device all sound goes through, and its backends: DirectSound (the default) and OpenAL Soft ([docs/sound_device.md](docs/sound_device.md)) |
| `src/input` | the input device IGraph reads the keyboard and mouse through, and its backends: DirectInput (the default) and SDL3 ([docs/input_device.md](docs/input_device.md)) |
| `src/platform` | the window and its messages, the cursor, time, threads, locks and events, and their implementations: Win32 (the default) and SDL3 for the window, cursor and clock, POSIX off Windows, and the standard library's threads, locks and events in the portable builds ([docs/platform.md](docs/platform.md)) |
| `src/video` | the video device IShow plays its movies and DirectShow files through, and its backends: Windows (Bink, DirectShow and the texture renderer; the default) and FFmpeg ([docs/video_device.md](docs/video_device.md)) |
| `src/isnd` | ISND |
| `src/dshow` | the DirectShow base classes the video backend's texture renderer is built on |
| `src/dx` | Direct3D 8 declarations (the Windows SDK no longer has them): the types the renderer uses (`d3d8_types.h`), the interfaces only the backend uses (`d3d8.h`); DirectSound's and DirectInput's types (`dsound_types.h`, `dinput_types.h`); DXGetErrorString8 |
| `src/external` | the interfaces of `rw_data.dll`, Bink and vorbisfile |
| `tests` | the differential tests and their fake Direct3D device |
| `lib` | import definitions for the DLLs the engine imports |
| `ls3df.def` | the exports and their ordinals |

## Third-party code

The original statically links code it did not write; the port rewrites it from the binary as
well:

- the DirectShow base classes (`strmbase.lib` of the DirectX 9 SDK, © Microsoft — Microsoft now
  publishes their source under the [MIT licence](../licenses/DirectShow-BaseClasses.txt) in
  Windows-classic-samples);
- `DXGetErrorString8` (`dxerr8.lib` of the DirectX 8.1 SDK, © Microsoft): its table of result
  code names;
- the S3TC (DXT) encoder library;
- the tree behind MSVC 6's `std::multiset` (Dinkumware), kept because the buffer managers depend
  on its exact shape.

`src/dx/d3d8_types.h` and `d3d8.h` declare Direct3D 8 as Microsoft's SDK did; `src/external`
declares the interfaces of Bink (RAD Game Tools), vorbisfile (Xiph.Org) and `rw_data.dll`.

The sharpening filter in `resample.hlsl` is a simplified version of AMD's FidelityFX CAS
([MIT licence](../licenses/FidelityFX-CAS.txt)).

The optional backends use libraries that are not part of this repository, loaded at run time from
their own DLLs: OpenAL Soft (LGPL 2 or later), FFmpeg (built LGPL 2.1 or later, without GPL
parts) and SDL3 (zlib licence). Whoever passes on those DLLs with the game passes on their
licences, and for the LGPL ones their sources, with them: OpenHD2's packages do
([THIRD-PARTY-NOTICES.md](../THIRD-PARTY-NOTICES.md)).

## Disclaimer

This is an unofficial fan project, not affiliated with or endorsed by Illusion Softworks,
2K / Take-Two Interactive or any other holder of rights to Hidden & Dangerous 2. The source was
written by analysing the behaviour of the original DLL; the repository contains no files of the
game (no binaries, data or assets). You need your own copy of the game to use or test it.
Trademarks belong to their owners.

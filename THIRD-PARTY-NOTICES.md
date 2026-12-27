# Third-party notices

OpenHD2 uses the third-party code below. In a package, the licence texts of everything in it follow at the end of this file,
each under its name. The repository has those of the code that is in the repository, in its `licenses` folder.

## Libraries that come with the packages

Unmodified. SDL 3, libogg and libvorbis are built into `LS3DF` (`LS3DF.dll`, `libls3df.so`, `libls3df.dylib`); in the 32-bit
Windows package SDL 3 is `SDL3.dll`. The others are files of their own that the game loads when it runs.

| Library | Licence | Licence texts | In the packages for |
|---|---|---|---|
| [SDL 3](https://github.com/libsdl-org/SDL): graphics, window, input | zlib | `SDL3-LICENSE.txt`, `SDL3-BUNDLED.txt` | Windows, Linux, macOS |
| [OpenAL Soft](https://github.com/kcat/openal-soft): sound | LGPL 2 or later | `OpenAL-Soft-COPYING.txt`, `OpenAL-Soft-BUNDLED.txt` | Windows, macOS |
| [FFmpeg](https://ffmpeg.org): video | LGPL 2.1 or later | `FFmpeg-COPYING.LGPLv2.1.txt`, `FFmpeg-BUNDLED.txt`, `FFMPEG-BUILD.txt` | Windows, Linux, macOS |
| [libogg](https://github.com/xiph/ogg) and [libvorbis](https://github.com/xiph/vorbis): music | BSD 3-Clause | `OGG-COPYING.txt`, `VORBIS-COPYING.txt` | Windows x64, Linux, macOS |
| [MinGW-w64](https://www.mingw-w64.org)'s runtime, in FFmpeg's and OpenAL Soft's DLLs | ZPL 2.1, MIT, BSD and others | `MinGW-w64-runtime.txt` | Windows |

- The `-BUNDLED` texts are the licences of the code that is built into SDL, OpenAL Soft and FFmpeg.
- FFmpeg: this software is based in part on the work of the Independent JPEG Group. FFmpeg has changed the group's files
  (`jfdctfst.c`, `jrevdct.c`); its [repository](https://github.com/FFmpeg/FFmpeg) shows how.
- OpenAL Soft's 3D sound for headphones is based on the KEMAR HRTF measurements by Bill Gardner and Keith Martin, MIT Media
  Laboratory, copyright 1994.
- The same DLLs have parts of GCC's own runtime libraries in them, under the GCC Runtime Library Exception.
- On Linux the game uses the system's OpenAL Soft, which the package does not have.

### The LGPL libraries: FFmpeg and OpenAL Soft

OpenHD2 uses FFmpeg and OpenAL Soft, which are covered by the GNU Lesser (Library) General Public License.

- **Their source code** is in `OpenHD2-<version>-third-party-sources.tar.gz`, beside the packages of each
  [release](https://github.com/RellHaiser/OpenHD2_game/releases). For a development build it is the artifact
  `OpenHD2-third-party-sources` of the same run. The scripts that build FFmpeg, and OpenAL Soft for macOS, are in it too.
- **You can replace them** with your own versions: put libraries of the same names beside the executable. FFmpeg is one
  library in the 64-bit packages (`openhd2_ffmpeg.dll`, `libopenhd2_ffmpeg.so`, `libopenhd2_ffmpeg.dylib`), linked from
  FFmpeg's own and nothing else: the archive with the sources has the script that builds it, also from a changed source. Or
  delete it and put the five libraries of a standard FFmpeg 7 there (`avutil`, `avcodec`, `avformat`, `swscale`,
  `swresample`). A Mac with Apple silicon runs only signed libraries: `codesign -s - <file>`.
- **You may modify OpenHD2 for your own use**, and reverse engineer it to debug such modifications.

## Code in this repository

| Code | Licence | Where |
|---|---|---|
| [LZ4](https://github.com/lz4/lz4), copyright 2011-2020 Yann Collet. rw_data's LZ4 decoder and the packer's LZ4 and LZ4 HC compressors were written from its library (`lib`), and changed for the game's archives | BSD 2-Clause: [`LZ4.txt`](licenses/LZ4.txt) | `rw_data/src/dta_lz4.cpp`, `rw_data/tools/dta_pack.py` |
| [FidelityFX CAS](https://github.com/GPUOpen-Effects/FidelityFX-CAS), copyright 2017-2019 Advanced Micro Devices. The sharpening filter, simplified | MIT: [`FidelityFX-CAS.txt`](licenses/FidelityFX-CAS.txt) | `ls3df/src/gfx/sdlgpu/shaders/resample.hlsl` |
| [DirectShow base classes](https://github.com/microsoft/Windows-classic-samples), copyright Microsoft. Rewritten from the original `LS3DF.dll`; only the 32-bit Windows build has them | MIT: [`DirectShow-BaseClasses.txt`](licenses/DirectShow-BaseClasses.txt) | `ls3df/src/dshow` |
| [toml++](https://github.com/marzer/tomlplusplus), copyright Mark Gillard. Reads the data tables; unchanged, one header | MIT: [`tomlplusplus.txt`](licenses/tomlplusplus.txt) | `third_party/tomlplusplus/toml.hpp` |

The original game also had other companies' code built in, which OpenHD2 has rewritten along with the rest of the game. It is
listed under "Third-party code" in the READMEs of [LS3DF](https://github.com/RellHaiser/OpenHD2_game/blob/main/ls3df/README.md#third-party-code)
and [LS3DRF](https://github.com/RellHaiser/OpenHD2_game/blob/main/ls3drf/README.md#third-party-code). The game's own part is
the GameSpy SDK's client code (`src/net/gamespy*`).

## Trademarks

All names and trademarks belong to their owners. None of them endorses OpenHD2.

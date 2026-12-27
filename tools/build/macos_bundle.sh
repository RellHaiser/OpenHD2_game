#!/bin/sh
# Builds the shared libraries a macOS package brings along, for one architecture: SDL3, OpenAL Soft, an FFmpeg 7 that
# decodes Bink (the game's videos) and libvorbisfile, at engine_headers.sh's versions. Homebrew's are no use in a
# package: they are for the Mac's own macOS and architecture, and it has none for Intel Macs any more. Their files go to
# DIR, by the names LS3DF loads or links them by, and their licences to DIR/licenses, for tools/build/package.py
# --bundle DIR. LS3DF links DIR/libvorbisfile.3.dylib (cmake -DVORBISFILE_LIBRARY=...).
#
#   sh tools/build/macos_bundle.sh arm64|x64 DIR
#
# Needs Xcode's command line tools, cmake, python3 and, for x64, nasm. Either architecture builds on either Mac.
set -eu

case "${1:-}" in
    arm64) arch=arm64 ;;
    x64) arch=x86_64 ;;
    *) echo "usage: macos_bundle.sh arm64|x64 DIR" >&2; exit 2 ;;
esac
out=$(mkdir -p "${2:?usage: macos_bundle.sh arm64|x64 DIR}/licenses" && cd "$2" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
tag() { sed -n "s/^$1=//p" "$here/engine_headers.sh"; }
# (The compiler, the linker and CMake all read it. The same as CMakePresets.json's.)
export MACOSX_DEPLOYMENT_TARGET=11.0
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
jobs=$(sysctl -n hw.ncpu)

fetch() {   # fetch URL FOLDER: also kept as FOLDER.tar.gz
    mkdir "$work/$2"
    curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors "$1" -o "$work/$2.tar.gz"
    tar -xzf "$work/$2.tar.gz" -C "$work/$2" --strip-components=1
}
quiet() {   # quiet LOG COMMAND...: its output only when it fails
    log="$work/$1.log"
    shift
    "$@" > "$log" 2>&1 || { tail -60 "$log"; exit 1; }
}
# (build-NAME, not NAME-build: SDL's CMake files take a path that starts as the source folder's for one inside it.)
cmake_library() {   # cmake_library NAME OPTION...: builds and installs $work/NAME
    name=$1
    shift
    quiet "$name-configure" cmake -S "$work/$name" -B "$work/build-$name" -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_ARCHITECTURES=$arch -DCMAKE_INSTALL_PREFIX="$work/install-$name" "$@"
    quiet "$name-build" cmake --build "$work/build-$name" -j "$jobs"
    quiet "$name-install" cmake --install "$work/build-$name"
}

echo "SDL3"
fetch "https://github.com/libsdl-org/SDL/archive/refs/tags/$(tag SDL3_TAG).tar.gz" sdl
cmake_library sdl -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DSDL_HIDAPI_LIBUSB=OFF
cp -L "$work/install-sdl/lib/libSDL3.0.dylib" "$out"
python3 "$here/third_party.py" licenses SDL3 "$work/sdl.tar.gz" "$out/licenses"

echo "OpenAL Soft"
fetch "https://github.com/kcat/openal-soft/archive/refs/tags/$(tag OPENAL_TAG).tar.gz" openal
cmake_library openal -DLIBTYPE=SHARED -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF \
    -DALSOFT_REQUIRE_COREAUDIO=ON -DALSOFT_BACKEND_PORTAUDIO=OFF -DALSOFT_BACKEND_JACK=OFF -DALSOFT_BACKEND_SDL2=OFF
cp -L "$work/install-openal/lib/libopenal.1.dylib" "$out"
python3 "$here/third_party.py" licenses OpenAL-Soft "$work/openal.tar.gz" "$out/licenses"

# FFmpeg (LGPL, the default): linux_bundle.sh's parts.
echo "FFmpeg"
fetch "https://github.com/FFmpeg/FFmpeg/archive/refs/tags/$(tag FFMPEG_TAG).tar.gz" ffmpeg
options="--enable-shared --disable-static --disable-programs --disable-doc --disable-everything --disable-autodetect
 --enable-decoder=bink,binkaudio_dct,binkaudio_rdft --enable-demuxer=bink --enable-protocol=file
 --enable-swscale --enable-swresample"
# (Beside each other: @loader_path. Always as a cross build, so that either Mac builds either architecture.)
# shellcheck disable=SC2086
(cd "$work/ffmpeg" &&
    quiet ffmpeg-configure ./configure --prefix="$work/ffmpeg-install" --install-name-dir=@loader_path $options \
        --enable-cross-compile --target-os=darwin --arch=$arch --cc="clang -arch $arch" --host-cc=clang &&
    quiet ffmpeg-build make -j "$jobs" && quiet ffmpeg-install make install)
for name in avutil.59 avcodec.61 avformat.61 swscale.8 swresample.5; do
    cp -L "$work/ffmpeg-install/lib/lib$name.dylib" "$out"
done
python3 "$here/third_party.py" licenses FFmpeg "$work/ffmpeg.tar.gz" "$out/licenses"
{
    echo "FFmpeg $(tag FFMPEG_TAG) (LGPL 2.1 or later), built by tools/build/macos_bundle.sh."
    echo
    echo "Source: https://github.com/FFmpeg/FFmpeg/archive/refs/tags/$(tag FFMPEG_TAG).tar.gz"
    echo "Configure options:"
    # shellcheck disable=SC2086
    echo $options
} > "$out/licenses/FFMPEG-BUILD.txt"

# libogg and libvorbis' decoder in one library, as vorbis_win64.sh makes it for Windows.
echo "Vorbis"
fetch "https://github.com/xiph/ogg/archive/refs/tags/$(tag OGG_TAG).tar.gz" ogg
fetch "https://github.com/xiph/vorbis/archive/refs/tags/$(tag VORBIS_TAG).tar.gz" vorbis
sources="ogg/src/bitwise.c ogg/src/framing.c"
for name in analysis bitrate block codebook envelope floor0 floor1 info lookup lpc lsp mapping0 mdct psy registry res0 \
            sharedbook smallft synthesis window vorbisfile; do
    sources="$sources vorbis/lib/$name.c"
done
# shellcheck disable=SC2086
(cd "$work" && quiet vorbis-build clang -arch $arch -O2 -w -DHAVE_ALLOCA_H -dynamiclib \
    -install_name @loader_path/libvorbisfile.3.dylib -o "$out/libvorbisfile.3.dylib" \
    -Iogg/include -Ivorbis/include -Ivorbis/lib $sources)
cp "$work/ogg/COPYING" "$out/licenses/OGG-COPYING.txt"
cp "$work/vorbis/COPYING" "$out/licenses/VORBIS-COPYING.txt"

ls -l "$out" "$out/licenses"

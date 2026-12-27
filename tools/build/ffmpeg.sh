#!/bin/sh
# Builds the FFmpeg that a package brings along, from its source at engine_headers.sh's tag: what the game's videos need
# (Bink, AVI and WAV), swscale and swresample. As one shared library with only the functions that LS3DF calls,
# openhd2_ffmpeg.dll, libopenhd2_ffmpeg.so or libopenhd2_ffmpeg.dylib; for 32-bit Windows as FFmpeg's own five DLLs.
#
#   sh tools/build/ffmpeg.sh windows-x86|windows-x64|linux|macos-arm64|macos-x64 DIR
#
# DIR gets the library, and DIR/licenses its licence, the notices of the code in it under others, and FFMPEG-BUILD.txt: the
# source, options and functions it was made of.
#
# FFmpeg is under the LGPL: a player must be able to put a changed one in its place. So it stays a file of its own with
# nothing in it but FFmpeg and the compiler's runtime, and is never built with --enable-gpl, --enable-version3 or
# --enable-nonfree. FFMPEG_SOURCE=<folder> builds a changed source instead. The archive with the sources
# (third_party.py) has this script, and works without the rest of the repository.
#
# Needs curl, tar, make and python3; for Windows MinGW-w64 (Ubuntu: gcc-mingw-w64-i686, gcc-mingw-w64-x86-64), for Linux a C
# compiler, for macOS Xcode's tools (either Mac builds for both). Linux and macOS on x64 also need nasm.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
usage="usage: ffmpeg.sh windows-x86|windows-x64|linux|macos-arm64|macos-x64 DIR"
system=${1:?$usage}
out=$(mkdir -p "${2:?$usage}/licenses" && cd "$2" && pwd)
tag=$(sed -n 's/^FFMPEG_TAG=//p' "$here/engine_headers.sh" | tr -d '\r')
url="https://github.com/FFmpeg/FFmpeg/archive/refs/tags/$tag.tar.gz"
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
# (The compiler, the linker and FFmpeg's configure read it. The same as CMakePresets.json's.)
export MACOSX_DEPLOYMENT_TARGET=11.0

parts="--disable-programs --disable-doc --disable-network --disable-autodetect --disable-avdevice --disable-avfilter
 --disable-postproc --disable-everything --enable-protocol=file --enable-demuxer=bink,avi,wav
 --enable-decoder=bink,binkaudio_rdft,binkaudio_dct,rawvideo,pcm_s16le,pcm_u8,adpcm_ms,adpcm_ima_wav,msvideo1,cinepak
 --enable-swscale --enable-swresample"
one="--enable-static --disable-shared --enable-pic"
windows="--target-os=mingw32 --enable-cross-compile --disable-x86asm --enable-w32threads --extra-ldflags=-static-libgcc"
case $system in
    windows-x86) cc=i686-w64-mingw32-gcc
                 options="--arch=x86 --cross-prefix=i686-w64-mingw32- $windows --enable-shared --disable-static $parts" ;;
    windows-x64) cc=x86_64-w64-mingw32-gcc library=openhd2_ffmpeg.dll
                 options="--arch=x86_64 --cross-prefix=x86_64-w64-mingw32- $windows $one $parts" ;;
    linux) cc=cc library=libopenhd2_ffmpeg.so options="$one $parts" ;;
    macos-arm64 | macos-x64)
        [ "$system" = macos-arm64 ] && arch=arm64 || arch=x86_64
        cc="clang -arch $arch" library=libopenhd2_ffmpeg.dylib
        # (Always as a cross build, so that either Mac builds either architecture.)
        options="--arch=$arch --target-os=darwin --enable-cross-compile --host-cc=clang $one $parts" ;;
    *) echo "$usage" >&2; exit 2 ;;
esac

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
quiet() {   # quiet LOG COMMAND...: its output only when it fails
    log="$work/$1.log"
    shift
    "$@" > "$log" 2>&1 || { tail -60 "$log"; exit 1; }
}

if [ -e "$here/ffmpeg-$tag.tar.gz" ]; then
    cp "$here/ffmpeg-$tag.tar.gz" "$work/ffmpeg.tar.gz"         # (beside this script in the archive with the sources)
else
    curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors "$url" -o "$work/ffmpeg.tar.gz"
fi
python3 "$here/third_party.py" licenses FFmpeg "$work/ffmpeg.tar.gz" "$out/licenses"
mkdir "$work/source" "$work/build"
if [ -n "${FFMPEG_SOURCE:-}" ]; then
    source=$(cd "$FFMPEG_SOURCE" && pwd)
    from="A changed source: $source"
else
    tar -xzf "$work/ffmpeg.tar.gz" -C "$work/source" --strip-components=1
    source="$work/source"
    from="Source: $url"
fi

cd "$work/build"
if [ "$system" = windows-x86 ]; then
    # (winpthread linked statically, the rest of the C runtime from msvcrt.dll.)
    # shellcheck disable=SC2086
    quiet configure "$source/configure" --prefix="$work/install" $options --extra-libs="-Wl,-Bstatic -lwinpthread -Wl,-Bdynamic"
    quiet make make -j "$jobs"
    quiet install make install
    for dll in avutil-59 avcodec-61 avformat-61 swscale-8 swresample-5; do
        cp "$work/install/bin/$dll.dll" "$out/"
        i686-w64-mingw32-strip --strip-unneeded "$out/$dll.dll"
    done
    linked="Five DLLs, with winpthread linked in."
else
    # shellcheck disable=SC2086
    quiet configure "$source/configure" $options --cc="$cc"
    quiet make make -j "$jobs"

    # The functions: the engine's list (LS3D_FF_FUNCTIONS), and the one that says which licence FFmpeg was built under.
    if [ -e "$here/ffmpeg_functions.txt" ]; then
        cp "$here/ffmpeg_functions.txt" functions.txt
    else
        python3 "$here/third_party.py" functions > functions.txt
    fi
    archives="libavformat/libavformat.a libavcodec/libavcodec.a libswscale/libswscale.a libswresample/libswresample.a
 libavutil/libavutil.a"
    # shellcheck disable=SC2086
    case $system in
        windows-x64)
            { echo EXPORTS; cat functions.txt; } > one.def
            $cc -shared -s -static-libgcc -o "$out/$library" one.def -Wl,--start-group $archives -Wl,--end-group \
                -lbcrypt -lm -Wl,-Bstatic -lwinpthread ;;
        linux)
            { echo '{ global:'; sed 's/$/;/' functions.txt; echo 'local: *; };'; } > one.map
            $cc -shared -s -o "$out/$library" -Wl,-soname,$library -Wl,--version-script=one.map -Wl,-Bsymbolic -Wl,-z,defs \
                -Wl,--gc-sections $(sed 's/^/-Wl,-u,/' functions.txt) -Wl,--start-group $archives -Wl,--end-group -lm -lpthread ;;
        macos-*)
            sed 's/^/_/' functions.txt > one.txt
            $cc -dynamiclib -o "$out/$library" -install_name "@loader_path/$library" -Wl,-exported_symbols_list,one.txt \
                -Wl,-dead_strip $(sed 's/^/-Wl,-u,_/' functions.txt) $archives
            strip -x "$out/$library" ;;
    esac
    linked="Its static libraries linked into one, $library, which exports:
$(cat functions.txt)"
fi
cat > "$out/licenses/FFMPEG-BUILD.txt" <<EOF
FFmpeg $tag (LGPL 2.1 or later), built by tools/build/ffmpeg.sh $system with $cc.

$from
Configure options:
$(echo $options)
$linked
EOF
ls -l "$out" "$out/licenses"

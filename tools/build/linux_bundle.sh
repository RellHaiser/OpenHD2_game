#!/bin/sh
# Builds the shared libraries a Linux package brings along, for systems whose packages have no such versions
# (Ubuntu 24.04 and Linux Mint 22 have no SDL3 and FFmpeg 6, not 7): SDL3 and an FFmpeg 7 that decodes Bink
# (the game's videos), with the versions engine_headers.sh fetches the headers of. Their files go to DIR, each under the
# name LS3DF loads it by, and their licences to DIR/licenses, for tools/build/package.py --bundle DIR. Needs cmake,
# nasm, python3, and SDL3's X11, Wayland and audio development packages.
#
#   sh tools/build/linux_bundle.sh DIR
set -eu

out=$(mkdir -p "${1:?usage: linux_bundle.sh DIR}" && cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
SDL3_TAG=$(sed -n 's/^SDL3_TAG=//p' "$here/engine_headers.sh")
FFMPEG_TAG=$(sed -n 's/^FFMPEG_TAG=//p' "$here/engine_headers.sh")
work=$(mktemp -d)
jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)

mkdir -p "$out/licenses"

curl -fsSL "https://github.com/libsdl-org/SDL/archive/refs/tags/$SDL3_TAG.tar.gz" -o "$work/sdl.tar.gz"
tar -xzf "$work/sdl.tar.gz" -C "$work"
python3 "$here/third_party.py" licenses SDL3 "$work/sdl.tar.gz" "$out/licenses"
cmake -S "$work"/SDL-* -B "$work/sdl-build" -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=ON -DSDL_STATIC=OFF \
      -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DCMAKE_INSTALL_PREFIX="$work/sdl-install" > "$work/sdl.log"
cmake --build "$work/sdl-build" -j "$jobs" > /dev/null
cmake --install "$work/sdl-build" > /dev/null
cp -L "$work"/sdl-install/lib*/libSDL3.so.0 "$out"

# FFmpeg (LGPL, the default): Bink video and audio, the Bink container, files; swscale and swresample.
CONFIGURE="--enable-shared --disable-static --disable-programs --disable-doc --disable-everything --disable-autodetect
 --enable-decoder=bink,binkaudio_dct,binkaudio_rdft --enable-demuxer=bink --enable-protocol=file
 --enable-swscale --enable-swresample --disable-avdevice --disable-avfilter --disable-postproc"
curl -fsSL "https://github.com/FFmpeg/FFmpeg/archive/refs/tags/$FFMPEG_TAG.tar.gz" -o "$work/ffmpeg.tar.gz"
tar -xzf "$work/ffmpeg.tar.gz" -C "$work"
python3 "$here/third_party.py" licenses FFmpeg "$work/ffmpeg.tar.gz" "$out/licenses"
# shellcheck disable=SC2086
(cd "$work"/FFmpeg-* && ./configure --prefix="$work/ff-install" $CONFIGURE > "$work/ff.log" && make -j "$jobs" > /dev/null && make install > /dev/null)
# (The names LS3DF loads: video_ffmpeg.cpp, and FFMPEG_LINUX in tools/checks/check_package.py.)
for name in avutil.so.59 avcodec.so.61 avformat.so.61 swscale.so.8 swresample.so.5; do
    cp -L "$work/ff-install/lib/lib$name" "$out"
done
cat > "$out/licenses/FFMPEG-BUILD.txt" <<EOF
FFmpeg $FFMPEG_TAG (LGPL 2.1 or later), built by tools/build/linux_bundle.sh.

Source: https://github.com/FFmpeg/FFmpeg/archive/refs/tags/$FFMPEG_TAG.tar.gz
Configure options:
$(echo $CONFIGURE)
EOF
rm -rf "$work"
ls -l "$out" "$out/licenses"

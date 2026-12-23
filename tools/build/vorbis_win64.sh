#!/bin/sh
# Builds the 64-bit vorbisfile.dll the Windows x64 LS3DF.dll links to (the game's own, with its ogg.dll and vorbis.dll,
# is 32-bit), cross-compiled with MinGW-w64 from Xiph.Org's sources at engine_headers.sh's tags. libogg and libvorbis'
# decoder are linked into it, so it is one DLL that imports only Windows' own, and the game's ogg.dll and vorbis.dll
# stay as they are.
#
#   sh tools/build/vorbis_win64.sh DIR     (DIR/bin/vorbisfile.dll, DIR/OGG-COPYING.txt, DIR/VORBIS-COPYING.txt)
#
# Needs curl, tar and x86_64-w64-mingw32-gcc (Ubuntu: gcc-mingw-w64-x86-64), or another one in CC.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
OGG_TAG=$(sed -n 's/^OGG_TAG=//p' "$here/engine_headers.sh")
VORBIS_TAG=$(sed -n 's/^VORBIS_TAG=//p' "$here/engine_headers.sh")
CC=${CC:-x86_64-w64-mingw32-gcc}

dir=${1:?usage: vorbis_win64.sh DIR}
mkdir -p "$dir/bin"
dir=$(cd "$dir" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"

for name in ogg vorbis; do
    tag=$OGG_TAG
    [ $name = ogg ] || tag=$VORBIS_TAG
    curl -fsSL "https://github.com/xiph/$name/archive/refs/tags/$tag.tar.gz" -o $name.tar.gz
    mkdir $name
    tar -xzf $name.tar.gz -C $name --strip-components=1
done

# (libvorbis' library without its encoder's setup, vorbisenc, and its test programs: barkmel, psytune and tone.)
sources="ogg/src/bitwise.c ogg/src/framing.c"
for name in analysis bitrate block codebook envelope floor0 floor1 info lookup lpc lsp mapping0 mdct psy registry res0 \
            sharedbook smallft synthesis window vorbisfile; do
    sources="$sources vorbis/lib/$name.c"
done
# (Its .def's exports, without the bare LIBRARY line GNU's linker does not take.)
{ echo EXPORTS; tr -d '\r' < vorbis/win32/vorbisfile.def | grep '^ov_'; } > vorbisfile.def
# shellcheck disable=SC2086
"$CC" -O2 -shared -static-libgcc -s -o "$dir/bin/vorbisfile.dll" -Iogg/include -Ivorbis/include -Ivorbis/lib \
    $sources vorbisfile.def
cp ogg/COPYING "$dir/OGG-COPYING.txt"
cp vorbis/COPYING "$dir/VORBIS-COPYING.txt"
ls -l "$dir/bin"

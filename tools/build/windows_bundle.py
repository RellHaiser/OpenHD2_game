"""Gathers the DLLs LS3DF loads at run time, with their licences, for a Windows package (package.py --bundle DIR):
SDL3.dll and soft_oal.dll from SDL's and OpenAL Soft's own Windows releases, at engine_headers.sh's versions, the FFmpeg
DLLs ffmpeg_windows.sh built and, for x64, the vorbisfile.dll vorbis_win64.sh built (x86 uses the game's own).

It needs the network: for SDL3 and OpenAL Soft themselves, and for the source releases of all three, whose licences it takes.

Usage: python tools/build/windows_bundle.py [--arch x86|x64] --ffmpeg DIR [--vorbis DIR] OUT

    OUT gets SDL3.dll, soft_oal.dll, FFmpeg's five DLLs and x64's vorbisfile.dll, and licenses/ with each one's licence,
    those of the code built into SDL3, OpenAL Soft and FFmpeg (third_party.py), and FFMPEG-BUILD.txt: the source and options
    FFmpeg's DLLs were built from.
"""
import argparse
import glob
import io
import os
import re
import shutil
import sys
import zipfile

from third_party import fetch, source_url, tag, write_licenses

FFMPEG_DLLS = ["avutil-59.dll", "avcodec-61.dll", "avformat-61.dll", "swscale-8.dll", "swresample-5.dll"]


def member(zf, path_re):
    """The one file of `zf` whose path matches `path_re` (case ignored)."""
    names = [n for n in zf.namelist() if re.search(path_re, n, re.I)]
    if len(names) != 1:
        sys.exit("windows_bundle: %r matches %s in the archive" % (path_re, names or "nothing"))
    return zf.read(names[0])


def write(path, data):
    with open(path, "wb") as fh:
        fh.write(data)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--arch", choices=["x86", "x64"], default="x86")
    ap.add_argument("--ffmpeg", required=True, help="ffmpeg_windows.sh's output folder")
    ap.add_argument("--vorbis", help="vorbis_win64.sh's output folder (x64 only)")
    ap.add_argument("out")
    args = ap.parse_args()
    if (args.arch == "x64") != bool(args.vorbis):
        ap.error("--vorbis goes with --arch x64")
    licenses = os.path.join(args.out, "licenses")
    os.makedirs(licenses, exist_ok=True)

    sdl_tag = tag("SDL3_TAG")
    sdl = sdl_tag[len("release-"):] if sdl_tag.startswith("release-") else sdl_tag
    zf = zipfile.ZipFile(io.BytesIO(fetch(
        "https://github.com/libsdl-org/SDL/releases/download/%s/SDL3-%s-win32-%s.zip" % (sdl_tag, sdl, args.arch))))
    write(os.path.join(args.out, "SDL3.dll"), member(zf, r"(^|/)SDL3\.dll$"))
    write_licenses("SDL3", fetch(source_url("SDL3")), licenses)

    oal = tag("OPENAL_TAG")
    zf = zipfile.ZipFile(io.BytesIO(fetch(
        "https://github.com/kcat/openal-soft/releases/download/%s/openal-soft-%s-bin.zip" % (oal, oal))))
    write(os.path.join(args.out, "soft_oal.dll"), 
          member(zf, r"(^|/)bin/%s/soft_oal\.dll$" % {"x86": "Win32", "x64": "Win64"}[args.arch]))
    write_licenses("OpenAL-Soft", fetch(source_url("OpenAL-Soft")), licenses)

    for name in FFMPEG_DLLS:
        shutil.copy2(os.path.join(args.ffmpeg, "bin", name), args.out)
    write_licenses("FFmpeg", fetch(source_url("FFmpeg")), licenses)
    shutil.copy2(os.path.join(args.ffmpeg, "FFMPEG-BUILD.txt"), os.path.join(licenses, "FFMPEG-BUILD.txt"))

    if args.vorbis:
        shutil.copy2(os.path.join(args.vorbis, "bin", "vorbisfile.dll"), args.out)
        for name in ("OGG-COPYING.txt", "VORBIS-COPYING.txt"):
            shutil.copy2(os.path.join(args.vorbis, name), licenses)

    for f in sorted(glob.glob(os.path.join(args.out, "*.dll")) + glob.glob(os.path.join(licenses, "*"))):
        print("  %s (%d bytes)" % (os.path.relpath(f, args.out), os.path.getsize(f)))
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""The licences of the third-party code in OpenHD2's packages, and the sources the LGPL asks for.

Usage: python tools/build/third_party.py licenses SDL3|OpenAL-Soft|FFmpeg TARBALL DIR
       python tools/build/third_party.py sources OUT.tar.gz
       python tools/build/third_party.py functions

    licenses    DIR gets the licence texts of that library's source release: its own, and those of the code it has built in.
    sources     An archive with the sources of the LGPL libraries the packages bring along (FFmpeg and OpenAL Soft, at
                engine_headers.sh's versions) and what builds them. It is published beside the packages.
    functions   The functions the packages' one FFmpeg library exports (ffmpeg.sh): those the engine calls, by its own list,
                and avutil_license.

package.py asks needed() which licence files a package must have, and stops when one is missing or when it finds a library
that is not in LICENSES below. A new library also goes into THIRD-PARTY-NOTICES.md.
"""
import argparse
import http.client
import io
import os
import re
import sys
import tarfile
import time
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
NOTICES = os.path.join(ROOT, "THIRD-PARTY-NOTICES.md")
KEPT = os.path.join(ROOT, "licenses")       # the licences of code that is in this repository, and of MinGW-w64's runtime

# A file's name (lib and .dll, .so.1 or .dylib left out) and the licence files its package needs, on Windows also the third
# column's: what MinGW-w64 links into the DLLs made with it. Every file of a package is one of these or in OWN.
OWN = r"ls3drf"
LICENSES = [
    (r"OpenHD2(DS)?|hd2mod", ["tomlplusplus.txt"], []),
    (r"rw_data", ["LZ4.txt"], []),
    (r"ls3df", ["FidelityFX-CAS.txt"], []),            # (and IN_LS3DF, but for the 32-bit Windows one)
    (r"SDL3", ["SDL3-LICENSE.txt", "SDL3-BUNDLED.txt"], []),
    (r"soft_oal|openal", ["OpenAL-Soft-COPYING.txt", "OpenAL-Soft-BUNDLED.txt"], ["MinGW-w64-runtime.txt"]),
    (r"openhd2_ffmpeg|avutil|avcodec|avformat|avfilter|avdevice|swscale|swresample", ["FFmpeg-COPYING.LGPLv2.1.txt", "FFmpeg-BUNDLED.txt",
                                                                             "FFMPEG-BUILD.txt"], ["MinGW-w64-runtime.txt"]),
]
# What static_libs.py's libraries, linked into LS3DF, need. No file of the package shows that they are there.
IN_LS3DF = ["SDL3-LICENSE.txt", "SDL3-BUNDLED.txt", "OGG-COPYING.txt", "VORBIS-COPYING.txt"]

# What a source release has: its own licence, then the notices of the code built into it, in one file. A notice is a whole
# file, an XML protocol's <copyright> (XML), or the first comment with a copyright in it (COMMENT); another text here: the
# first comment with that in it.
WHOLE, COMMENT, XML = "whole", "copyright", "xml"
RELEASES = {
    "SDL3": ("SDL3-LICENSE.txt", "LICENSE.txt", "SDL3-BUNDLED.txt", [
        ("yuv2rgb", r"src/video/yuv2rgb/LICENSE", WHOLE),
        ("HIDAPI (used under its original licence)", r"src/hidapi/LICENSE-orig\.txt", WHOLE),
        ("fdlibm", r"src/libm/e_exp\.c", COMMENT),
        ("X.Org's keysym conversion (not on Windows)", r"src/events/imKStoUCS\.c", COMMENT),
        ("The XSETTINGS client (not on Windows)", r"src/video/x11/xsettings-client\.c", COMMENT),
        ("The EDID parser (not on Windows)", r"src/video/x11/edid-parse\.c", COMMENT),
        ("Wayland's protocols (not on Windows)", r"wayland-protocols/[^/]+\.xml", XML)]),
    "OpenAL-Soft": ("OpenAL-Soft-COPYING.txt", "COPYING", "OpenAL-Soft-BUNDLED.txt", [
        ("Ambisonics code", r"BSD-3Clause", WHOLE),
        ("PFFFT", r"LICENSE-pffft", WHOLE),
        ("{fmt}", r"fmt-[^/]+/LICENSE", WHOLE),
        ("ghc::filesystem", r"common/ghc_filesystem\.h", COMMENT),
        ("Bauer stereophonic-to-binaural DSP (bs2b)", r"core/bs2b\.cpp", COMMENT)]),
    # (The files the packages' configure options compile that are not, or not only, under the LGPL.)
    "FFmpeg": ("FFmpeg-COPYING.LGPLv2.1.txt", "COPYING.LGPLv2.1", "FFmpeg-BUNDLED.txt", [
        ("The Independent JPEG Group's DCTs, changed by FFmpeg", r"libavcodec/(jfdctfst|jrevdct)\.c", COMMENT),
        ("The floating point AAN DCT", r"libavcodec/faandct\.c", COMMENT),
        ("libjpeg-turbo's DCT (arm64)", r"libavcodec/aarch64/fdctdsp_neon\.S", COMMENT),
        ("x264's assembler macros (x64, not on Windows)", r"libavutil/x86/x86inc\.asm", COMMENT),
        ("musl's sscanf", r"libavutil/avsscanf\.c", COMMENT),
        ("UUIDs, from e2fsprogs", r"libavutil/uuid\.c", "Theodore Ts'o"),
        ("MIPS' fixed point functions", r"libavutil/fixed_dsp\.c", COMMENT),
        ("zlib's Adler-32", r"libavutil/adler32\.c", COMMENT)]),
}
SOURCES_README = """\
The sources of the LGPL libraries in OpenHD2's packages:

  %s   FFmpeg %s (LGPL 2.1 or later): the Windows, Linux and macOS packages
  %s   OpenAL Soft %s (LGPL 2 or later): the Windows and macOS packages

Both are unmodified. OpenHD2 loads the libraries at run time from beside its executable, so a changed build with the same
file names takes their place.

FFmpeg is built by ffmpeg.sh. For the 64-bit packages it links FFmpeg's libraries into one, openhd2_ffmpeg, with the
functions of ffmpeg_functions.txt. To build a changed one, unpack FFmpeg's source, change it, and run for example

  FFMPEG_SOURCE=<its folder> sh ffmpeg.sh linux <folder for the library>

(the script's first lines say what it needs). The five libraries of a standard FFmpeg 7 work too: put them beside the
executable, and delete openhd2_ffmpeg.

OpenAL Soft for macOS is built by macos_bundle.sh. The versions are in engine_headers.sh. soft_oal.dll is the one in OpenAL
Soft's own release of that version:
https://github.com/kcat/openal-soft/releases/tag/%s
"""


def heading(name):
    """What stands before the licence text `name` in a package's THIRD-PARTY-NOTICES.txt."""
    return "\n%s\n%s\n%s\n\n" % ("#" * 78, name, "#" * 78)


def tag(name):
    """A version engine_headers.sh pins (SDL3_TAG, OPENAL_TAG, FFMPEG_TAG ...): one place for all of them."""
    with open(os.path.join(HERE, "engine_headers.sh"), encoding="utf-8") as fh:
        m = re.search(r"^%s=(\S+)" % name, fh.read(), re.M)
    if not m:
        sys.exit("third_party: no %s in engine_headers.sh" % name)
    return m.group(1)


def fetch(url):
    """A download; again, up to five times, when it fails (GitHub's 502s, a name not found)."""
    for left in range(4, -1, -1):
        print("fetch", url)
        try:
            with urllib.request.urlopen(url, timeout=120) as r:
                return r.read()
        except (OSError, http.client.HTTPException) as e:
            if not left or isinstance(e, urllib.error.HTTPError) and e.code in (403, 404):
                raise
            print("  %s: again in 5 s" % e)
            time.sleep(5)


def needed(names, windows, x86=False):
    """The licence files a package with the files `names` needs. Stops at a file whose licence is not known."""
    result = set()
    for name in names:
        stem = re.sub(r"\.(exe|pdb|dll|dylib|so(\.\d+)*)$", "", name, flags=re.I)
        stem = re.sub(r"^lib|[-.]\d+(\.\d+)*$", "", stem)
        if re.fullmatch(OWN, stem, re.I):
            continue
        known = [row for row in LICENSES if re.fullmatch(row[0], stem, re.I)]
        if not known:
            sys.exit("third_party: whose is %s? Add it to LICENSES in tools/build/third_party.py and to "
                     "THIRD-PARTY-NOTICES.md" % name)
        result.update(known[0][1] + (known[0][2] if windows else []))
        if stem.lower() == "ls3df":     # (the 32-bit Windows build's video backend alone has the base classes)
            result.update(["DirectShow-BaseClasses.txt"] if windows and x86 else IN_LS3DF)
    return sorted(result)


def notice(text, how):
    """The copyright notice in `text` (RELEASES)."""
    if how == WHOLE:
        return text.strip("\n")
    if how == XML:
        found = re.search(r"<copyright>(.*?)</copyright>", text, re.S)
        lines = found.group(1).strip("\n").split("\n") if found else []
    else:
        comments = re.findall(r"/\*.*?\*/|(?:^[ \t]*//[^\n]*\n)+|(?:^[ \t]*;[^\n]*\n)+", text, re.S | re.M)
        found = next((c for c in comments if re.search(re.escape(how), c, re.I)), "")
        lines = [re.sub(r"^\s*(/\*+|//|\*/|\*|;\*+)?", "", line) for line in found.replace("*/", "").split("\n")]
    return "\n".join(line.strip() for line in lines).strip("\n")


def write_licenses(library, tarball, folder):
    """Writes the licence files of `library` (RELEASES) from its source release, `tarball` (bytes), into `folder`."""
    own, own_path, bundled, parts = RELEASES[library]
    texts = {}
    with tarfile.open(fileobj=io.BytesIO(tarball), mode="r:gz") as tar:
        for member in tar:
            path = member.name.partition("/")[2]        # (without the release's top folder)
            if member.isfile() and (path == own_path or any(re.fullmatch(p, path) for _, p, _ in parts)):
                texts[path] = tar.extractfile(member).read().decode("utf-8").replace("\r\n", "\n")
    if own_path not in texts:
        sys.exit("third_party: no %s in %s's sources" % (own_path, library))
    out = ["%s has this code built in, under the licences below." % library]
    for title, pattern, how in parts:
        notices = []                                    # (each text once)
        for path in sorted(texts):
            if re.fullmatch(pattern, path):
                text = notice(texts[path], how)
                if text and text not in notices:
                    notices.append(text)
        if not notices:
            sys.exit("third_party: no licence of %s (%s) in %s's sources" % (title, pattern, library))
        out.append("%s\n%s\n%s\n\n%s" % ("=" * 78, title, "=" * 78, ("\n\n%s\n\n" % ("-" * 78)).join(notices)))
    os.makedirs(folder, exist_ok=True)
    for name, text in ((own, texts[own_path]), (bundled, "\n\n".join(out) + "\n")):
        with open(os.path.join(folder, name), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)


def source_url(library):
    return {"SDL3": "https://github.com/libsdl-org/SDL/archive/refs/tags/%s.tar.gz" % tag("SDL3_TAG"),
            "OpenAL-Soft": "https://github.com/kcat/openal-soft/archive/refs/tags/%s.tar.gz" % tag("OPENAL_TAG"),
            "FFmpeg": "https://github.com/FFmpeg/FFmpeg/archive/refs/tags/%s.tar.gz" % tag("FFMPEG_TAG")}[library]


def ffmpeg_functions():
    """What the packages' one FFmpeg library exports: the engine's list, LS3D_FF_FUNCTIONS, and avutil_license."""
    with open(os.path.join(ROOT, "ls3df", "src", "video", "ffmpeg", "video_ffmpeg.cpp"), encoding="utf-8") as fh:
        names = re.findall(r"^ +X\(\d, (\w+)\)", fh.read(), re.M)
    if len(names) < 20:
        sys.exit("third_party: LS3D_FF_FUNCTIONS not found in video_ffmpeg.cpp")
    return names + ["avutil_license"]


def write_sources(out):
    """The archive of the LGPL libraries' sources."""
    ffmpeg, openal = tag("FFMPEG_TAG"), tag("OPENAL_TAG")
    names = ("ffmpeg-%s.tar.gz" % ffmpeg, "openal-soft-%s.tar.gz" % openal)
    readme = SOURCES_README % (names[0], ffmpeg, names[1], openal, openal)
    files = [("README.txt", readme.encode()), (names[0], fetch(source_url("FFmpeg"))),
             (names[1], fetch(source_url("OpenAL-Soft")))]
    for script in ("engine_headers.sh", "ffmpeg.sh", "macos_bundle.sh", "third_party.py"):
        with open(os.path.join(HERE, script), "rb") as fh:
            files.append((script, fh.read()))
    files.append(("ffmpeg_functions.txt", ("\n".join(ffmpeg_functions()) + "\n").encode()))
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    top = re.sub(r"\.tar\.gz$", "", os.path.basename(out))
    with tarfile.open(out, "w:gz") as tar:
        for name, data in files:
            info = tarfile.TarInfo("%s/%s" % (top, name))
            info.size = len(data)
            tar.addfile(info, io.BytesIO(data))
            print("  %s (%d bytes)" % (name, len(data)))
    print("sources:", out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = ap.add_subparsers(dest="command", required=True)
    licenses = commands.add_parser("licenses")
    licenses.add_argument("library", choices=sorted(RELEASES))
    licenses.add_argument("tarball")
    licenses.add_argument("folder")
    commands.add_parser("sources").add_argument("out")
    commands.add_parser("functions")
    args = ap.parse_args()
    if args.command == "sources":
        write_sources(args.out)
    elif args.command == "functions":
        sys.stdout.write("\n".join(ffmpeg_functions()) + "\n")
    else:
        with open(args.tarball, "rb") as fh:
            write_licenses(args.library, fh.read(), args.folder)
    return 0


if __name__ == "__main__":
    sys.exit(main())

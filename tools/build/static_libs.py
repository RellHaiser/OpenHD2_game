"""Builds the libraries that the 64-bit packages have inside LS3DF: SDL3, and libogg and libvorbis for the music. Static
libraries, from their source releases at engine_headers.sh's versions, with the compiler that builds LS3DF.

Usage: python tools/build/static_libs.py [--arch arm64|x64] OUT
       cmake --preset <preset> -DSTATIC_LIBS_DIR=OUT

    OUT         gets them as CMake packages, and OUT/licenses their licences and those of the code built into SDL3. Give it
                as a full path to CMake: package.py takes the licences from the folder the build used.
    --arch      macOS only: the Mac to build for, on either Mac (the default is this one's)

Needs cmake, ninja and the network, and on Windows Visual Studio's x64 Native Tools prompt with clang-cl. SDL3 leaves out
what it finds no headers for. On Linux it needs the development packages of X11 and Wayland that build.yml installs, and
this stops without them: the package would run on one kind of desktop only.

A build without STATIC_LIBS_DIR loads SDL3 when it runs and links the system's libvorbisfile, as developers' builds and the
32-bit Windows ones do. LGPL libraries (FFmpeg, OpenAL Soft) must never be added here: THIRD-PARTY-NOTICES.md.
"""
import argparse
import glob
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

from third_party import fetch, source_url, tag, write_licenses

XIPH = "https://github.com/xiph/%s/archive/refs/tags/%s.tar.gz"
# What SDL3 must have found on Linux (its SDL_build_config.h).
LINUX_SDL = ["SDL_VIDEO_DRIVER_X11", "SDL_VIDEO_DRIVER_WAYLAND", "SDL_VIDEO_OPENGL_EGL", "SDL_VIDEO_VULKAN"]


def run(command, log):
    """Runs a command, whose output is shown only when it fails."""
    with open(log, "w", errors="replace") as fh:
        code = subprocess.run(command, stdout=fh, stderr=subprocess.STDOUT).returncode
    if code:
        with open(log, errors="replace") as fh:
            print("".join(fh.readlines()[-60:]))
        sys.exit("static_libs: failed (%d): %s" % (code, " ".join(command)))


def build(name, tarball, work, out, options):
    """Builds and installs a library's source release into `out`. Its source and build folders."""
    print("build", name)
    source, folder = os.path.join(work, name), os.path.join(work, "build-" + name)
    with tarfile.open(fileobj=io.BytesIO(tarball), mode="r:gz") as tar:
        tar.extractall(source, filter="tar")
    source = os.path.join(source, os.listdir(source)[0])
    run(["cmake", "-G", "Ninja", "-S", source, "-B", folder, "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_INSTALL_PREFIX=" + out,
         "-DCMAKE_PREFIX_PATH=" + out, "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"] + options, folder + "-configure.log")
    run(["cmake", "--build", folder], folder + "-build.log")
    run(["cmake", "--install", folder], folder + "-install.log")
    return source, folder


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--arch", choices=["arm64", "x64"])
    ap.add_argument("out", metavar="OUT")
    args = ap.parse_args()
    out = os.path.abspath(args.out)
    licenses = os.path.join(out, "licenses")
    os.makedirs(licenses, exist_ok=True)
    compiler = "clang-cl" if os.name == "nt" else "clang"
    options = ["-DCMAKE_C_COMPILER=" + compiler, "-DCMAKE_CXX_COMPILER=" + compiler + ("" if os.name == "nt" else "++")]
    if os.name == "nt":
        if os.environ.get("VSCMD_ARG_TGT_ARCH") != "x64":
            sys.exit("static_libs: start it from Visual Studio's x64 Native Tools prompt")
        # (The C runtime inside, as in LS3DF.)
        options += ["-DCMAKE_POLICY_DEFAULT_CMP0091=NEW", "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded"]
    if sys.platform == "darwin":
        # (CMakePresets.json's oldest macOS.)
        options.append("-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0")
        if args.arch:
            options.append("-DCMAKE_OSX_ARCHITECTURES=" + {"arm64": "arm64", "x64": "x86_64"}[args.arch])
    elif args.arch:
        ap.error("--arch is for macOS")

    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as work:
        sdl = fetch(source_url("SDL3"))
        _, folder = build("sdl3", sdl, work, out, options + ["-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_TEST_LIBRARY=OFF",
                                                            "-DSDL_TESTS=OFF", "-DSDL_EXAMPLES=OFF"] +
                          (["-DSDL_HIDAPI_LIBUSB=OFF"] if sys.platform == "darwin" else []))
        write_licenses("SDL3", sdl, licenses)
        if sys.platform.startswith("linux"):
            config = glob.glob(os.path.join(folder, "**", "SDL_build_config.h"), recursive=True)
            with open(config[0], encoding="utf-8") as fh:
                have = re.findall(r"^#define (\w+) 1", fh.read(), re.M)
            missing = [name for name in LINUX_SDL if name not in have]
            if missing:
                sys.exit("static_libs: SDL3 was built without %s: install the development packages that build.yml lists" %
                         ", ".join(missing))
        # (Vorbis' CMake file asks for a CMake so old that new ones refuse it.)
        for name in ("ogg", "vorbis"):
            source, _ = build(name, fetch(XIPH % (name, tag(name.upper() + "_TAG"))), work, out, options + [
                "-DBUILD_SHARED_LIBS=OFF", "-DBUILD_TESTING=OFF", "-DINSTALL_DOCS=OFF", "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"])
            shutil.copy2(os.path.join(source, "COPYING"), os.path.join(licenses, name.upper() + "-COPYING.txt"))
    for f in sorted(glob.glob(os.path.join(out, "lib*", "*.lib")) + glob.glob(os.path.join(out, "lib*", "*.a")) +
                    glob.glob(os.path.join(licenses, "*.txt"))):
        print("  %s (%d bytes)" % (os.path.relpath(f, out), os.path.getsize(f)))
    return 0


if __name__ == "__main__":
    sys.exit(main())

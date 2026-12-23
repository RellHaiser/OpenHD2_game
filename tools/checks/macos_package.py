"""Tries a macOS package (tools/build/package.py) without the game's data: every library in it loads, and the server and
the game start as far as they can without data, the game with OpenGL and with Metal. An x64 package runs on Apple silicon
through Rosetta.

Usage: python tools/checks/macos_package.py FOLDER [--seconds N]

    FOLDER      the package's folder: build/macos-arm64/package/OpenHD2-macos-arm64
    --seconds   how long the server and the game may run (default 20): an error box waits for a click, so one that is
                still there after that is stopped, and is no failure

Exit 1 when a library does not load, when the server or the game dies by a signal or leaves a crash report, or when a
shader or a pipeline for Metal is refused. A Mac whose GPU SDL_GPU does not take (a virtual one) leaves Metal out. What
they print and their logs are shown: without data they are expected to stop with an error.
"""
import argparse
import glob
import os
import shutil
import signal
import subprocess
import sys
import tempfile

# The settings of the game's start with Metal: every option that has shaders or pipelines of its own.
METAL = """[Render]
SDLGPU=1
MSAA=4
AmbientOcclusion=1
SunShadows=1
WaterReflections=1
RenderScale=80
Sharpening=50
Bloom=1
"""

PROBE = """
#include <dlfcn.h>
#include <stdio.h>
int main(int argc, char **argv)
{
    int failed = 0;
    for (int i = 1; i < argc; ++i) {
        void *library = dlopen(argv[i], RTLD_NOW | RTLD_LOCAL);
        printf("  %s: %s\\n", argv[i], library ? "loads" : dlerror());
        fflush(stdout);
        failed += !library;
    }
    return failed != 0;
}
"""


def load_libraries(folder, arch, work):
    """Each library of the package, loaded by a program of the package's architecture. The number that do not load."""
    source, probe = os.path.join(work, "probe.c"), os.path.join(work, "probe")
    with open(source, "w") as fh:
        fh.write(PROBE)
    subprocess.run(["clang", "-arch", arch, "-Wl,-rpath," + folder, "-o", probe, source], check=True)
    failed = 0
    for library in sorted(glob.glob(os.path.join(folder, "*.dylib"))):
        # (One process each: a crash in one library's start-up does not hide the others.)
        r = subprocess.run([probe, library], capture_output=True, text=True, timeout=120)
        print(r.stdout + r.stderr, end="")
        if r.returncode:
            failed += 1
            print("  %s: FAILED (exit %d)" % (os.path.basename(library), r.returncode))
    return failed


def start(folder, command, seconds, work, name=None, ini=None):
    """Starts `command` in a copy of the package (named `name`), with the engine's settings `ini`. Whether it did not
    crash, and its logs."""
    name = name or command[0]
    copy = os.path.join(work, name)
    shutil.copytree(folder, copy)
    if ini:
        with open(os.path.join(copy, "LS3DF.ini"), "w") as fh:
            fh.write(ini)
    print("%s, for up to %d s:" % (name if ini else " ".join(command), seconds))
    logs = ""
    with open(os.path.join(work, name + ".out"), "w+", errors="replace") as out:
        p = subprocess.Popen([os.path.join(copy, command[0])] + command[1:], cwd=copy, stdin=subprocess.DEVNULL,
                             stdout=out, stderr=subprocess.STDOUT)
        try:
            code = p.wait(seconds)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            code = None
        out.seek(0)
        text = out.read()
    print("".join("  | %s\n" % line for line in text.splitlines()[-40:]), end="")
    for log in sorted(glob.glob(os.path.join(copy, "*.txt")) + glob.glob(os.path.join(copy, "*.RPT"))):
        if os.path.exists(os.path.join(folder, os.path.basename(log))):
            continue
        print("  %s:" % os.path.basename(log))
        with open(log, errors="replace") as fh:
            written = fh.read()
        logs += written
        print("".join("  | %s\n" % line for line in written.splitlines()[-60:]), end="")
    report = glob.glob(os.path.join(copy, "*.RPT"))
    if code is None:
        print("  still running after %d s: stopped" % seconds)
    elif code < 0:
        print("  FAILED: ended by %s" % signal.Signals(-code).name)
    else:
        print("  ended with %d" % code)
    if report:
        print("  FAILED: it left a crash report")
    return (code is None or code >= 0) and not report, logs


def start_metal(folder, seconds, work):
    """The game with SDL_GPU on Metal, as far as it gets without data: the device, the shaders and the targets."""
    ok, logs = start(folder, ["OpenHD2", "-window"], seconds, work, "OpenHD2 with Metal", METAL)
    refused = [line for line in logs.splitlines() if "do not load" in line or "cannot be made" in line]
    if refused:
        print("  FAILED: %s" % refused[0])
        return False
    # (The texture formats are listed once the device has its targets, after the line that names the driver.)
    if "drawing with SDL_GPU on metal" in logs and "Using texture formats:" in logs:
        print("  Metal: the device, the shaders and the targets are made")
    elif "no GPU device (Device does not meet the hardware requirements" in logs:
        # (GitHub's virtual GPUs. Any other reason, as a build without the shaders for Metal, is a fault.)
        print("  Metal: NOT CHECKED, SDL_GPU does not take this Mac's GPU")
        if os.environ.get("GITHUB_ACTIONS"):
            print("::warning::Metal not checked: SDL_GPU does not take this runner's GPU")
    else:
        print("  FAILED: the game did not get as far as Metal")
        return False
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("folder", metavar="FOLDER")
    ap.add_argument("--seconds", type=int, default=20)
    args = ap.parse_args()
    if sys.platform != "darwin":
        sys.exit("macos_package: runs on macOS")
    folder = os.path.abspath(args.folder)
    arch = subprocess.run(["lipo", "-archs", os.path.join(folder, "OpenHD2")], capture_output=True, text=True,
                          check=True).stdout.strip()
    with tempfile.TemporaryDirectory() as work:
        print("The libraries (%s):" % arch)
        failed = load_libraries(folder, arch, work)
        for command in (["OpenHD2DS"], ["OpenHD2", "-window"]):
            failed += not start(folder, command, args.seconds, work)[0]
        failed += not start_metal(folder, args.seconds, work)
    print("macos_package: %s" % ("%d failed" % failed if failed else "passed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

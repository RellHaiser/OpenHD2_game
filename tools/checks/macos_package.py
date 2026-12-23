"""Tries a macOS package (tools/build/package.py) without the game's data: every library in it loads, and the server and
the game start as far as they can without data. An x64 package runs on Apple silicon through Rosetta.

Usage: python tools/checks/macos_package.py FOLDER [--seconds N]

    FOLDER      the package's folder: build/macos-arm64/package/OpenHD2-macos-arm64
    --seconds   how long the server and the game may run (default 20): an error box waits for a click, so one that is
                still there after that is stopped, and is no failure

Exit 1 when a library does not load, or when the server or the game dies by a signal or leaves a crash report. What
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


def start(folder, command, seconds, work):
    """Starts `command` in a copy of the package. True when it does not crash."""
    copy = os.path.join(work, command[0])
    shutil.copytree(folder, copy)
    print("%s, for up to %d s:" % (" ".join(command), seconds))
    with open(os.path.join(work, command[0] + ".out"), "w+", errors="replace") as out:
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
            print("".join("  | %s\n" % line for line in fh.read().splitlines()[-60:]), end="")
    report = glob.glob(os.path.join(copy, "*.RPT"))
    if code is None:
        print("  still running after %d s: stopped" % seconds)
    elif code < 0:
        print("  FAILED: ended by %s" % signal.Signals(-code).name)
    else:
        print("  ended with %d" % code)
    if report:
        print("  FAILED: it left a crash report")
    return (code is None or code >= 0) and not report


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
            failed += not start(folder, command, args.seconds, work)
    print("macos_package: %s" % ("%d failed" % failed if failed else "passed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

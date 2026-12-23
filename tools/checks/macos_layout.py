"""The classes of the engines and of the game's mirror of them (src/ls3d) on arm64 macOS against x86_64 macOS.

The mirror reads some engine fields by offset. engine_layout.py checks those offsets for MSVC's x64 ABI and for x86_64's
Itanium one. Apple's arm64 ABI is a third: it lets a subclass use the tail padding of other base classes (C++11's plain
data types keep theirs, not C++98's). Clang's layouts of the same headers for both architectures must have every member
at the same offset and every class the same size. (How much of a class is tail padding may differ: where a subclass
uses it, the subclass' members differ. So may the inside of the C++ library's classes, as std::string's does.)

Usage: python3 tools/checks/macos_layout.py BUILD      (a macOS build folder, for its compile_commands.json)
"""
import difflib
import glob
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
# A source file whose flags to use, and the headers whose classes to compare.
PARTS = [("ls3df/src/i3d/driver_core.cpp", ["ls3df/src/i3d/*.h", "ls3df/src/igraph/*.h"]),
         ("ls3drf/src/i3d/driver_core.cpp", ["ls3drf/src/i3d/*.h", "ls3drf/src/igraph/*.h"]),
         ("src/game/app.cpp", ["src/ls3d/*.h"]),
         ("src/game/app.cpp", ["src/game/*.h"])]


def members(lines):
    """A layout's members with their offsets, its size and alignment; nothing of what is inside the library's classes."""
    kept, inside = [], None
    for line in lines:
        text = line.split("|", 1)[1]
        depth = len(text) - len(text.lstrip())
        if inside is not None and depth > inside and "sizeof=" not in text and "nvsize=" not in text:
            continue
        inside = depth if re.match(r"\s*((class|struct|union) )?std::", text) else None
        text = re.sub(r"\b(dsize|nvsize)=\d+, ", "", text)
        kept.append(line.split("|", 1)[0] + "|" + text)
    return kept


def layouts(flags, arch, probe):
    """{class: its layout's lines} of the probe, as Clang lays it out for `arch`."""
    r = subprocess.run(flags + ["-arch", arch, "-w", "-fsyntax-only", "-Xclang", "-fdump-record-layouts-complete", probe],
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit("macos_layout: the probe does not compile for %s:\n%s" % (arch, r.stderr[-3000:]))
    found = {}
    for block in r.stdout.split("*** Dumping AST Record Layout")[1:]:
        lines = [line.rstrip() for line in block.strip("\n").splitlines() if "|" in line]
        if lines:
            found[re.sub(r"^.*?\|\s*", "", lines[0])] = lines
    return found


def main():
    if len(sys.argv) != 2 or sys.platform != "darwin":
        sys.exit(__doc__)
    commands = {os.path.relpath(os.path.join(c["directory"], c["file"]), ROOT): c
                for c in json.load(open(os.path.join(sys.argv[1], "compile_commands.json")))}
    different = 0
    for source, patterns in PARTS:
        command = shlex.split(commands[source]["command"])
        flags, skip = [], False
        for word in command:
            if skip:
                skip = False
            elif word in ("-o", "-c", "-arch"):
                skip = True
            else:
                flags.append(word)
        # (A *_internal.h is for one source file's parts: they do not go together.)
        headers = sorted(h for p in patterns for h in glob.glob(os.path.join(ROOT, p)) if not h.endswith("_internal.h"))
        with tempfile.TemporaryDirectory() as work:
            probe = os.path.join(work, "probe.cpp")
            with open(probe, "w") as fh:
                # (The source's own first: the headers rely on what it includes.)
                fh.write('#include "%s"\n' % os.path.join(ROOT, source))
                fh.write("".join('#include "%s"\n' % h for h in headers))
            arm64, x64 = (layouts(flags, arch, probe) for arch in ("arm64", "x86_64"))
        # (The compiler's library and the system's have classes of their own for each processor.)
        ours = [c for c in arm64 if c in x64 and not re.match(r"(class|struct|union) (std::|__|_)", c)
                and "std::" not in c and "/usr/include/" not in c]
        print("%s, %s: %d classes" % (source, " ".join(patterns), len(ours)))
        for name in ours:
            ours_x64, ours_arm64 = members(x64[name]), members(arm64[name])
            if ours_arm64 != ours_x64:
                different += 1
                print("  DIFFERENT: %s" % name)
                for line in list(difflib.unified_diff(ours_x64, ours_arm64, "x86_64", "arm64", n=1, lineterm=""))[:60]:
                    print("    " + line)
    print("macos_layout: %d classes differ" % different)
    return 1 if different else 0


if __name__ == "__main__":
    sys.exit(main())

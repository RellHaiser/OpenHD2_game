"""The classes of the engines and of the game's mirror of them (src/ls3d) on arm64 macOS against x86_64 macOS.

The mirror reads some engine fields by offset. engine_layout.py checks those offsets for MSVC's x64 ABI and for x86_64's
Itanium one. Apple's arm64 ABI is a third: it lets a subclass use the tail padding of other base classes (C++11's plain
data types keep theirs, not C++98's). Clang's layouts of the same headers for both architectures must have every member
at the same offset and every class the same size. (How much of a class is tail padding may differ: where a subclass
uses it, the subclass' members differ. So may the inside of the C++ library's classes, as std::string's does.)
A class that only one of the architectures has is a difference too. Classes the headers define and Clang laid out for
neither (templates nothing uses, #if) are listed, and too many of them are a failure.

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
CODE = ("ls3df", "ls3drf", "rw_data", "src")
CLASS = r"(?:class|struct|union)\s+(?:alignas\([^)]*\)\s*)?(?:[A-Z][A-Z0-9_]*_API\s+)?(\w+)"


def read(path):
    with open(path, encoding="utf-8", errors="replace") as fh:
        return fh.read()


def declared():
    """The names of the classes the repository's code declares (and of "typedef struct {..} NAME")."""
    names = set()
    for folder in CODE:
        for path in glob.glob(os.path.join(ROOT, folder, "**", "*"), recursive=True):
            if path.endswith((".h", ".cpp", ".inc")):
                text = read(path)
                names.update(re.findall(r"\b" + CLASS, text) + re.findall(r"^\}\s*(\w+)\s*;", text, re.M))
    return names


def is_ours(name, names):
    """Whether a layout's class is the repository's, not a library's or the system's (each processor has its own)."""
    name = re.sub(r"^(class|struct|union) ", "", name)
    if name.startswith(("std::", "__")):
        return False
    if "(unnamed" in name or "(anonymous" in name:      # (at PATH:LINE:COLUMN; an anonymous namespace has none)
        path = re.search(r" at (.*?):\d+:\d+\)", name)
        if path:
            return os.path.abspath(path.group(1)).startswith(ROOT + os.sep)
    while re.search(r"<[^<>]*>", name):                 # (its own name, without what a template is made with)
        name = re.sub(r"<[^<>]*>", "", name)
    return name.split("::")[-1].strip() in names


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


def compare(arm64, x64, names):
    """Prints the repository's classes that differ. How many do, and how many there are."""
    different, ours = 0, sorted(c for c in arm64.keys() | x64.keys() if is_ours(c, names))
    for name in ours:
        if name not in arm64 or name not in x64:
            different += 1
            print("  ONLY ON %s: %s" % ("x86_64" if name in x64 else "arm64", name))
            continue
        lines = list(difflib.unified_diff(members(x64[name]), members(arm64[name]), "x86_64", "arm64", n=1, lineterm=""))
        if lines:
            different += 1
            print("  DIFFERENT: %s\n%s" % (name, "\n".join("    " + line for line in lines[:60])))
    return different, len(ours)


def main():
    if len(sys.argv) != 2 or sys.platform != "darwin":
        sys.exit(__doc__)
    commands = {os.path.relpath(os.path.join(c["directory"], c["file"]), ROOT): c
                for c in json.load(open(os.path.join(sys.argv[1], "compile_commands.json")))}
    different, names = 0, declared()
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
        found, compared = compare(arm64, x64, names)
        different += found
        defined = {n for h in headers for n in re.findall(r"^%s[^;{()]*\{" % CLASS, read(h), re.M)}
        absent = sorted(n for n in defined if not any(re.search(r"\b%s\b" % n, name) for name in arm64))
        print("%s: %d classes compared; %d of the %d these headers define have no layout%s" % (
            " ".join(patterns), compared, len(absent), len(defined), ": " + " ".join(absent) if absent else ""))
        if len(absent) * 10 > len(defined):
            sys.exit("macos_layout: too many without a layout: the comparison is not worth much")
    print("macos_layout: %d classes differ" % different)
    return 1 if different else 0


if __name__ == "__main__":
    sys.exit(main())

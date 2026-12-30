"""Checks a package that tools/build/package.py made, as a player gets it: the archive's files, the licences in its notices,
and that its programs and libraries find what they need. Needs no game data and does not start the game. CI runs it.

Usage: python tools/checks/check_package.py ARCHIVE...

    ARCHIVE     OpenHD2-<system>-<arch>.7z, .zip or .tar.gz, or a release's, with its version in the name

Without FFmpeg the game has no videos and without OpenAL Soft no sound, and it only says so in its log: so a package that
lost one, or has one under another name or without a function that the engine calls, has to be found here.

- The files: exactly those in SYSTEMS below, and the data tables, with no folder around them. A file that is added or taken
  away is changed there too.
- The data: the game, the server and hd2mod have every file of data/tables and data/texts built in, and the tables beside them are
  the same. (So check a package with the sources it was made of.)
- The licences: THIRD-PARTY-NOTICES.txt has every text that third_party.py wants for these files.
- The libraries: the engine's source looks for them by these names, and they have the functions it takes from them.
- SDL3 and Vorbis are inside LS3DF, but for 32-bit Windows: no file links them, LS3DF does not hand them on to other
  libraries, and its SDL3 starts (with SDL's video driver for tests: no display is needed).
- FFmpeg says itself that it was built under the LGPL 2.1, not the GPL (for 32-bit Windows this is not asked).
- What they link: Windows' programs and DLLs import only the package's DLLs and Windows' own, by name. On Linux and FreeBSD
  ldd finds everything, and each library loads. On Windows x64 each loads too. (macOS: macos_package.py loads them.)

It runs on the package's own system; the 32-bit Windows DLLs are not loaded. Exit 1 when something is wrong.
"""
import argparse
import ctypes
import glob
import os
import re
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools", "build"))
import package       # noqa: E402
import third_party   # noqa: E402

# A package's own files besides the notices and the tables, and the libraries of others: by what the engine takes from them.
# (The names of 32-bit Windows' five have FFmpeg's versions, as in video_ffmpeg.cpp and ffmpeg.sh.)
FFMPEG_X86 = ["avutil-59.dll", "avcodec-61.dll", "avformat-61.dll", "swscale-8.dll", "swresample-5.dll"]
SYSTEMS = {
    "windows-x64": (package.WINDOWS_FILES, {"OpenAL": ["soft_oal.dll"], "FFmpeg": ["openhd2_ffmpeg.dll"]}),
    "windows-x64-symbols": (package.WINDOWS_PDBS, {}),
    "windows-x86": (package.WINDOWS_FILES + package.WINDOWS_PDBS,
                    {"SDL3": ["SDL3.dll"], "OpenAL": ["soft_oal.dll"], "FFmpeg": FFMPEG_X86}),
    "linux": (["OpenHD2", "OpenHD2DS", "hd2mod", "libls3df.so", "libls3drf.so", "librw_data.so", "README-port.txt"],
              {"FFmpeg": ["libopenhd2_ffmpeg.so"]}),
    "macos": (["OpenHD2", "OpenHD2DS", "hd2mod", "libls3df.dylib", "libls3drf.dylib", "librw_data.dylib", "README-port.txt"],
              {"OpenAL": ["libopenal.1.dylib"], "FFmpeg": ["libopenhd2_ffmpeg.dylib"]}),
    "server-freebsd": (["OpenHD2DS", "hd2mod", "libls3drf.so", "librw_data.so", "README-port.txt"], {}),
}
# Where the engine names each library and its functions: the file with the names, the file with the lists, the lists. (Also
# the functions it can do without: a package's SDL3 is our own choice of version, and has them.)
SOURCES = {
    "SDL3": ("platform/sdl3/sdl3_api.cpp", "platform/sdl3/sdl3_api.h",
             ["LS3D_SDL_FUNCTIONS", "LS3D_SDL_GPU_FUNCTIONS", "LS3D_SDL_OPTIONAL_FUNCTIONS"]),
    "OpenAL": ("audio/openal/audio_openal.cpp", "audio/openal/audio_openal.cpp", ["LS3D_AL_EXPORTS"]),
    "FFmpeg": ("video/ffmpeg/video_ffmpeg.cpp", "video/ffmpeg/video_ffmpeg.cpp", ["LS3D_FF_FUNCTIONS"]),
}
# Windows' own DLLs that the programs and libraries may import; for x86 also DirectX' and the original game's.
WINDOWS_DLLS = set("advapi32 avrt bcrypt gdi32 imm32 kernel32 msvcrt ole32 oleaut32 setupapi shell32 user32 version winhttp "
                   "winmm wsock32".split())
X86_DLLS = set("d3d8 dinput8 dsound binkw32 vorbisfile".split())
LOAD = """
import ctypes, os, sys
path = sys.argv[1]
if os.name == "nt":
    os.add_dll_directory(os.path.dirname(path))
library = (ctypes.WinDLL if os.name == "nt" else ctypes.CDLL)(path)
missing = [name for name in sys.argv[2:] if not hasattr(library, name)]
sys.stdout.write("without " + ", ".join(missing) if missing else "")
sys.stdout.flush()
os._exit(1 if missing else 0)
"""

# LS3DF_DisplayModes starts SDL, and gives the size of the screen: of the test driver's one here.
START = """
import ctypes, os, sys
os.environ["SDL_VIDEO_DRIVER"] = "dummy"
path = sys.argv[1]
if os.name == "nt":
    os.add_dll_directory(os.path.dirname(path))
library = (ctypes.WinDLL if os.name == "nt" else ctypes.CDLL)(path)
exported = [name for name in ("SDL_Init", "ov_read", "vorbis_synthesis", "ogg_sync_init") if hasattr(library, name)]
size = (ctypes.c_int * 2)()
screens = library.LS3DF_DisplayModes(size, 1)
if exported:
    sys.stdout.write("it exports " + ", ".join(exported))
elif screens != 1 or size[0] <= 0:
    sys.stdout.write("SDL does not start")
sys.stdout.flush()
os._exit(0)
"""
LICENCE = """
import ctypes, sys
license = ctypes.CDLL(sys.argv[1]).avutil_license
license.restype = ctypes.c_char_p
print(license().decode())
"""
STATIC = re.compile(r"^(lib)?(SDL3|ogg|vorbis\w*)\b", re.I)

failed = 0


def check(what, problems):
    """Prints whether something is right: `problems` is what is not."""
    global failed
    print("  %s %s%s" % ("FAILED" if problems else "ok    ", what, ": " + ", ".join(problems) if problems else ""))
    failed += bool(problems)


def extract(archive, folder):
    """Extracts a package into `folder`."""
    if archive.endswith(".tar.gz"):
        with tarfile.open(archive) as tar:
            tar.extractall(folder, filter="tar")
    elif archive.endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(folder)
    else:
        subprocess.run(["7z", "x", "-y", "-o" + folder, archive], check=True, stdout=subprocess.DEVNULL)


def check_data(folder, programs):
    """The files of data/ are in the package: built into its programs byte for byte, and the tables in Tables/OpenHD2."""
    def read(path):
        with open(path, "rb") as fh:
            return fh.read()

    def lines(data):        # (A checkout on Windows can have other line ends.)
        return data.replace(b"\r\n", b"\n")
    tables, texts = (sorted(glob.glob(os.path.join(ROOT, "data", *p))) for p in (("tables", "*.toml"), ("texts", "*.txt")))
    data = {path: lines(read(path)) for path in tables + texts}
    if not tables or not texts:
        sys.exit("check_package: no tables or no texts in data/")
    for name in programs:
        program = read(os.path.join(folder, name))
        check("%s: the %d files of data/ built in" % (name, len(data)),
              [os.path.basename(path) for path, text in data.items()
               if text not in program and text.replace(b"\n", b"\r\n") not in program])
    check("Tables/OpenHD2: the same tables", [os.path.basename(path) for path in tables if lines(read(
        os.path.join(folder, "Tables", "OpenHD2", os.path.basename(path)))) != data[path]])


def pe_names(path):
    """The DLLs a Windows executable or DLL imports, and the names it exports."""
    with open(path, "rb") as fh:
        data = fh.read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    sections, optional = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    directories = pe + 24 + (112 if struct.unpack_from("<H", data, pe + 24)[0] == 0x20B else 96)
    table = [struct.unpack_from("<4I", data, pe + 24 + optional + 40 * i + 8) for i in range(sections)]

    def at(rva):
        return next(rva - start + raw for size, start, raw_size, raw in table if start <= rva < start + max(size, raw_size))

    def text(rva):
        return data[at(rva):data.index(b"\0", at(rva))].decode("ascii")
    exports, imports = struct.unpack_from("<I", data, directories)[0], struct.unpack_from("<I", data, directories + 8)[0]
    imported, exported = [], []
    while imports:
        name = struct.unpack_from("<I", data, at(imports) + 12)[0]
        if not name:
            break
        imported.append(text(name))
        imports += 20
    if exports:
        count, names = struct.unpack_from("<I", data, at(exports) + 24)[0], struct.unpack_from("<I", data, at(exports) + 32)[0]
        exported = [text(struct.unpack_from("<I", data, at(names) + 4 * i)[0]) for i in range(count)]
    return imported, exported


def functions(library):
    """The functions the engine takes from a library, by its lists (SOURCES)."""
    _, header, lists = SOURCES[library]
    with open(os.path.join(ROOT, "ls3df", "src", *header.split("/")), encoding="utf-8") as fh:
        text = fh.read()
    found = []
    for name in lists:
        body = re.search(r"#define %s\(X\)((?:[^\n]*\\\n)*[^\n]*)" % name, text)
        names = re.findall(r"\bX\((?:\w+, )?(\w+)\)", body.group(1)) if body else []
        if not names:
            sys.exit("check_package: no list %s in %s" % (name, header))
        found += names
    return found


def check_names(library, files):
    """The engine looks for the library by these names."""
    with open(os.path.join(ROOT, "ls3df", "src", *SOURCES[library][0].split("/")), encoding="utf-8") as fh:
        text = fh.read()
    check("%s: the engine loads it by its name" % library, [f for f in files if '"%s"' % f not in text])


def check_notices(folder, files, windows, x86):
    with open(os.path.join(folder, "THIRD-PARTY-NOTICES.txt"), encoding="utf-8") as fh:
        text = fh.read()
    names = third_party.needed(files, windows, x86)
    # (With a text under the heading: the shortest, FFMPEG-BUILD.txt, has about 400 characters.)
    texts = {name: text.partition(third_party.heading(name))[2].partition("#" * 78)[0].strip() for name in names}
    check("the %d licence texts" % len(names), [name for name in names if len(texts[name]) < 200])


def check_windows(folder, binaries, wanted, x86):
    present = {name.lower() for name in os.listdir(folder)}
    allowed = {name + ".dll" for name in WINDOWS_DLLS | (X86_DLLS if x86 else set())}
    exported = {}
    for name in binaries:
        try:
            imported, exported[name] = pe_names(os.path.join(folder, name))
        except (struct.error, StopIteration, ValueError):
            exported[name] = []
            check("%s: its imports" % name, ["the file is damaged"])
            continue
        check("%s: its %d imports" % (name, len(imported)), [i for i in imported if i.lower() not in present | allowed or
                                                             not x86 and STATIC.match(i)])
    for library, files in wanted.items():
        if library in SOURCES:
            have = {name for f in files for name in exported[f]}
            check("%s: the %d functions the engine takes" % (library, len(functions(library))),
                  [name for name in functions(library) if name not in have])


def environment(folder):
    """The environment of a process that loads the package's libraries: they find each other, as by the executables' $ORIGIN."""
    return dict(os.environ) if os.name == "nt" else dict(os.environ, LD_LIBRARY_PATH=folder)


def check_loading(folder, libraries):
    """Each library loaded by a process of its own."""
    for name in libraries:
        r = subprocess.run([sys.executable, "-c", LOAD, os.path.join(folder, name)], capture_output=True, text=True, timeout=120,
                           env=environment(folder), cwd=folder)
        check("%s loads" % name, [(r.stdout + r.stderr).strip().splitlines()[-1] if r.stdout + r.stderr else
                                  "exit %d" % r.returncode] if r.returncode else [])


def check_functions(folder, wanted):
    """The libraries the engine loads itself have its functions (Windows' by their export tables: check_windows), and
    FFmpeg its licence."""
    for library, files in wanted.items():
        if library in SOURCES and os.name != "nt":
            missing = set(functions(library))
            for name in files:
                r = subprocess.run([sys.executable, "-c", LOAD, os.path.join(folder, name)] + sorted(missing),
                                   capture_output=True, text=True, timeout=120, env=environment(folder), cwd=folder)
                if r.returncode in (0, 1) and not r.stderr:
                    missing = set(r.stdout.removeprefix("without ").split(", ")) - {""}
            check("%s: the %d functions the engine takes" % (library, len(functions(library))), sorted(missing))
    for name in wanted.get("FFmpeg", []):
        r = subprocess.run([sys.executable, "-c", LICENCE, os.path.join(folder, name)], capture_output=True, text=True,
                           timeout=120, env=environment(folder), cwd=folder)
        license = (r.stdout + r.stderr).strip()     # (its configure's words, at the version we pin)
        check("%s is under the LGPL 2.1" % name, [] if license == "LGPL version 2.1 or later" else [license[-200:] or "?"])


def check_package(archive, work):
    match = re.fullmatch(r"OpenHD2-(?:v[\w.]+-(?:1\.12-)?)?((?:server-)?[a-z]+)-(x86|x64|arm64)(-symbols)?\.(7z|zip|tar\.gz)",
                         os.path.basename(archive))
    system = match and (match.group(1) + ("-" + match.group(2) if match.group(1) == "windows" else "") + (match.group(3) or ""))
    if system not in SYSTEMS:
        sys.exit("check_package: %s is not a package's name" % archive)
    own, wanted = SYSTEMS[system]
    print("%s:" % os.path.basename(archive))
    folder = work
    extract(archive, folder)
    libraries = [name for files in wanted.values() for name in files]
    expected = own + libraries
    if not system.endswith("-symbols"):
        tables = sorted(os.listdir(os.path.join(ROOT, "data", "tables")))
        expected = expected + ["THIRD-PARTY-NOTICES.txt"] + ["Tables/OpenHD2/" + name for name in tables if name.endswith(".toml")]
    present = [os.path.relpath(os.path.join(d, name), folder).replace(os.sep, "/") for d, _, names in os.walk(folder)
               for name in names]
    check("its %d files" % len(present), ["without " + f for f in sorted(set(expected) - set(present))] +
          ["has " + f for f in sorted(set(present) - set(expected))])
    if system.endswith("-symbols"):
        return
    windows, x86 = system.startswith("windows"), system == "windows-x86"
    binaries = [name for name in own + libraries if name != "README-port.txt" and not name.endswith(".pdb") and name in present]
    if "THIRD-PARTY-NOTICES.txt" in present:
        check_notices(folder, binaries, windows, x86)
    for library, files in wanted.items():
        if library in SOURCES:
            check_names(library, files)
    if any(name not in present for name in expected):
        return
    check_data(folder, [name for name in own if name.partition(".")[0] in ("OpenHD2", "OpenHD2DS", "hd2mod") and not name.endswith(".pdb")])
    if windows:
        check_windows(folder, binaries, wanted, x86)
    elif system != "macos":
        for name in binaries:
            if "." not in name:
                r = subprocess.run(["ldd", os.path.join(folder, name)], capture_output=True, text=True)
                check("%s finds its libraries" % name, [line.strip() for line in r.stdout.splitlines()
                                                        if "not found" in line or STATIC.match(line.strip())] or
                      ([r.stderr.strip()] if r.returncode else []))
    here = {"nt": "windows"}.get(os.name) or sys.platform.rstrip("0123456789")
    bits = ctypes.sizeof(ctypes.c_void_p) * 8
    if not x86 and (here in system or here == "darwin" and system == "macos" and
                    match.group(2) == {"x86_64": "x64"}.get(os.uname().machine, os.uname().machine)):
        check_functions(folder, wanted)
    if here in system and bits == 64 and not x86:
        check_loading(folder, [name for name in binaries if re.search(r"\.(dll|so)(\.\d+)?$", name)])
        engine = next((name for name in binaries if re.fullmatch(r"(lib)?ls3df\.\w+", name, re.I)), None)
        if engine:
            r = subprocess.run([sys.executable, "-c", START, os.path.join(folder, engine)], capture_output=True, text=True,
                               timeout=120, cwd=folder, env=environment(folder))
            check("%s: SDL3 inside it starts" % engine, [(r.stdout + r.stderr).strip().splitlines()[-1]]
                  if (r.stdout + r.stderr).strip() else ["exit %d" % r.returncode] if r.returncode else [])
    else:
        print("  (its libraries are not loaded here)")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("archives", metavar="ARCHIVE", nargs="+")
    for archive in ap.parse_args().archives:
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as work:
            check_package(os.path.abspath(archive), work)
    print("check_package: %s" % ("%d failed" % failed if failed else "passed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

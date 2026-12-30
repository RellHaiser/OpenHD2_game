"""Runs one of rw_data's tests, on the files it needs (ctest calls this; CMakeLists.txt builds the tests).

Usage: python run_test.py TEST_EXECUTABLE [DLL]

    test_ci_path  the case-insensitive path layer.
    test_dta      the library on an archive packed by tools/dta_pack.py, writing a log. The log must equal
                  test_dta.expected, which the original rw_data.dll wrote. On 32-bit Windows the test also runs the
                  original DLL when RW_DATA_ORIGINAL names it or a rw_data.dll is on PATH, and compares the logs.
    test_mods     the port's Mods folder and LZ4 blocks.

(test_dta_pack.py, the packer's own tests, runs by itself.)

DLL is the library to test on Windows; elsewhere the tests are linked with it. The files are made in the folder the
test is run in, beside the executable.
"""
import difflib
import os
import random
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DTA_PACK = os.path.join(os.path.dirname(HERE), "tools", "dta_pack.py")
TEST_KEY = "12345678:9ABCDEF0"          # test_dta.cpp's KEY_LOW, KEY_HIGH
EXPECTED_LOG = os.path.join(HERE, "test_dta.expected")


def make_fixture(work):
    """test_dta's folder: pack/ packed into Test.dta, the same files under disk/, and an empty Out/."""
    fixture = os.path.join(work, "fixture")
    shutil.rmtree(fixture, ignore_errors=True)
    rnd = random.Random(1)
    files = {
        "Tables/Items.txt": b"".join(b"item %d, weight %d\r\n" % (i, rnd.randrange(1000)) for i in range(800)),
        # LZSS-friendly runs, over several 32 KB blocks, with a short last block.
        "Data/Big.bin": bytes((i // 7 + (i >> 11) * 13) & 0xFF for i in range(5 * 0x8000 + 1234)),
        "Data/Noise.bin": bytes(rnd.randrange(256) for _ in range(70001)),   # stored blocks
        "Data/Empty.bin": b"",
    }
    for top in ("pack", "disk"):
        for name, data in files.items():
            path = os.path.join(fixture, top, *name.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(data)
            os.utime(path, (1064966400, 1064966400))   # (fixed times: they are in the archive and the FQL file)
    os.makedirs(os.path.join(fixture, "Out"))
    r = subprocess.run([sys.executable, DTA_PACK, os.path.join(fixture, "pack"),
                        os.path.join(fixture, "Test.dta"), "--key", TEST_KEY, "--workers", "1"],
                       capture_output=True, text=True, errors="replace")
    if r.returncode != 0:
        sys.exit("dta_pack.py failed:\n" + r.stdout + r.stderr)
    return fixture


def mods_pattern(k):
    """lz4.bin / lz4hc.bin of the mods fixture (test_mods.cpp's Pattern)."""
    size = 3 * 0x8000 + 777
    return bytes((i // 7 + (i >> 11) * k + (i // 251 if i % 251 == 0 else 0)) & 0xFF for i in range(size))


def make_mods_fixture(work):
    """test_mods' folder: the game's Game.dta, a loose file and a Mods folder (see test_mods.cpp)."""
    fixture = os.path.join(work, "mods_fixture")
    shutil.rmtree(fixture, ignore_errors=True)
    loose = "Loose/loose.txt"
    listed = "Packs/%s/campaign.xml"   # (longer than the 16 characters an archive's table has)

    def pack(archive, key, files, *options):
        src = os.path.join(fixture, "src", os.path.splitext(os.path.basename(archive))[0])
        for name, data in files.items():
            path = os.path.join(src, *name.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(data)
        os.makedirs(os.path.dirname(archive), exist_ok=True)
        r = subprocess.run([sys.executable, DTA_PACK, src, archive, "--key", key,
                            "--workers", "1", *options], capture_output=True, text=True, errors="replace")
        if r.returncode != 0:
            sys.exit("dta_pack.py failed:\n" + r.stdout + r.stderr)

    mods = os.path.join(fixture, "Mods")
    pack(os.path.join(fixture, "Game.dta"), TEST_KEY, {"readme.txt": b"game", "game_only.txt": b"game only", loose: b"game",
                                                         listed % "Game": b"g"})
    pack(os.path.join(mods, "a_mod.dta"), "blank", {"readme.txt": b"mod a", "a.txt": b"a", "lz4.bin": mods_pattern(13),
                                             listed % "One": b"1", "Other/One/campaign.xml": b"o"},
         "--compression", "lz4")
    pack(os.path.join(mods, "B_Mod.DTA"), "blank", {"readme.txt": b"mod b", "b.txt": b"b", loose: b"mod b",
                                                    "lz4hc.bin": mods_pattern(29), "PACKS/one/Campaign.XML": b"2",
                                                    "PACKS/Two/campaign.xml": b"2"}, "--compression", "lz4hc")
    pack(os.path.join(mods, "Keyed.dta"), TEST_KEY, {"keyed.txt": b"k", listed % "Keyed": b"k"})
    pack(os.path.join(mods, "Off.dta"), "blank", {"off.txt": b"off", listed % "Off": b"o"})
    with open(os.path.join(mods, "NotAnArchive.dta"), "wb") as f:
        f.write(b"nope")
    # Mods that are folders, beside archives.
    folders = os.path.join(fixture, "FolderMods")
    pack(os.path.join(folders, "Arch.dta"), "blank", {"readme.txt": b"arch", "arch.txt": b"arch", "mod.toml": b"name = 'Arch'"})
    pack(os.path.join(folders, "MyMod.dta"), "blank", {"readme.txt": b"packed", "packed_only.txt": b"packed"})
    for name, data in {
            "MyMod/readme.txt": b"folder", "MyMod/Models/Deep/Big.bin": mods_pattern(13), "MyMod/Models/empty.txt": b"",
            "MyMod/" + loose: b"folder", "MyMod/.git/config": b"no", "MyMod/" + listed % "One": b"1",
            "OnlyToml/mod.toml": b"", "OnlyToml/top.txt": b"top", "ZMod/Tables/readme.txt": b"z", "ZMod/readme.txt": b"z",
            "Notes/notes.txt": b"no", "Away/Old.dta": b"no", ".hidden/Tables/hidden.txt": b"no"}.items():
        path = os.path.join(folders, *name.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(data)
    os.makedirs(os.path.join(fixture, "Loose"))
    with open(os.path.join(fixture, *loose.split("/")), "wb") as f:
        f.write(b"disk")
    return fixture


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
    return r.returncode, r.stdout + r.stderr


def compare_logs(name, got, expected):
    diff = list(difflib.unified_diff(expected.splitlines(), got.splitlines(), "expected", name, lineterm="", n=1))
    for l in diff[:60]:
        print("  " + l)
    return not diff


def is_x86(path):
    """Whether a Windows executable or DLL is a 32-bit x86 one."""
    with open(path, "rb") as f:
        header = f.read(4096)
    return struct.unpack_from("<H", header, struct.unpack_from("<I", header, 0x3C)[0] + 4)[0] == 0x14C


def find_original(port):
    path = os.environ.get("RW_DATA_ORIGINAL")
    if path:
        return path if os.path.isfile(path) else None
    for d in os.environ.get("PATH", "").split(os.pathsep):
        cand = os.path.join(d, "rw_data.dll")
        if d and os.path.isfile(cand) and not os.path.samefile(cand, port):
            return cand
    return None


def test_dta(exe, dll, work):
    rc, log = run([exe, make_fixture(work), *dll])
    print(log if rc else "test_dta: passed")
    ok = compare_logs("port", log, open(EXPECTED_LOG).read())
    print("test_dta: the log %s test_dta.expected" % ("equals" if ok else "DIFFERS from"))
    if dll and is_x86(dll[0]):              # (the original is a 32-bit DLL)
        original = find_original(dll[0])
        if not original:
            print("test_dta: the original rw_data.dll not found (RW_DATA_ORIGINAL or PATH): not compared with it")
        else:
            original_rc, original_log = run([exe, make_fixture(work), original])
            same = compare_logs("port", log, original_log)
            print("test_dta: the port's log %s that of the original, %s" % ("equals" if same else "DIFFERS from", original))
            ok &= same and original_rc == 0
    return ok and rc == 0


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    exe, dll = os.path.abspath(sys.argv[1]), [os.path.abspath(p) for p in sys.argv[2:]]
    name, work = os.path.splitext(os.path.basename(exe))[0], os.path.dirname(exe)
    if name == "test_dta":
        return 0 if test_dta(exe, dll, work) else 1
    rc, text = run([exe, make_mods_fixture(work), *dll] if name == "test_mods" else [exe])
    print(text.strip() or "%s: %s" % (name, "FAILED" if rc else "passed"))
    return rc


if __name__ == "__main__":
    sys.exit(main())

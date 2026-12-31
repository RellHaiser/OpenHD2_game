"""hd2mod (tools/hd2mod) on a game's folder made up here: a mod made, converted, checked, its values shown, and packed. ctest runs it.

Usage: python tools/tests/test_hd2mod.py HD2MOD FOLDER

The archives are read here again, by the format alone (rw_data/docs/rw_data_functions.md), and by rw_data as mods.
"""
import os
import random
import shutil
import struct
import subprocess
import sys
import tomllib

HD2MOD, WORK = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
GAME = os.path.join(WORK, "Gáme" if os.name == "nt" else "Game")
MODS = os.path.join(GAME, "Mods")
DTA_PACK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "rw_data", "tools", "dta_pack.py")
failed = 0


def check(what, right, shown=""):
    global failed
    print("%s %s" % ("ok    " if right else "FAILED", what))
    if not right:
        print("       " + str(shown).replace("\n", "\n       "))
        failed += 1


def run(*words, code=0, folder=GAME):
    """What hd2mod says; it has to end with this code."""
    environment = {name: value for name, value in os.environ.items() if not name.startswith("RW_DATA_")}
    r = subprocess.run([HD2MOD, *words], capture_output=True, cwd=folder, env=environment, timeout=60)
    said = (r.stdout + r.stderr).decode("utf-8", "replace").replace("\r\n", "\n")
    if r.returncode != code:
        check("hd2mod %s: exit %d" % (" ".join(words), code), False, "exit %d\n%s" % (r.returncode, said))
    return said


def write(name, data, folder=GAME):
    path = os.path.join(folder, *name.split("/"))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as fh:
        fh.write(data if isinstance(data, bytes) else data.encode("utf-8"))
    return path


def table(name):
    with open(os.path.join(MODS, *name.split("/")), "rb") as fh:
        return tomllib.load(fh)


# --- the original's tables ----------------------------------------------------------------------------------------------

def chunk(number, content):
    return struct.pack("<HI", number, len(content) + 6) + content


def sounds(*groups):
    """An IngameSounds.def: groups of the third chapter, each a name and its files with their volumes."""
    chapter = b"".join(chunk(0x4B0, chunk(0x4BA, name.encode() + b"\0") + b"".join(
        chunk(0x514, chunk(0x578, file.encode() + b"\0") + chunk(0x5AA, struct.pack("<f", volume))) for file, volume in files))
        for name, files in groups)
    return chunk(1000, chunk(0x44C, b"") * 2 + chunk(0x44C, chapter) + chunk(0x44C, b"") * 11)


def maps(*names):
    return "<MAP_LIST>\n<GAMESTYLE type=\"deathmatch\">\n" + "".join(
        '<MAP name="%s" dir="%s_mp"><ALLOWEDITEMS version="0.1"><ITEM item_id="1" item_num="1" ammo_num="10"/></ALLOWEDITEMS></MAP>\n'
        % (name, name) for name in names) + "</GAMESTYLE>\n</MAP_LIST>\n"


# --- an archive, by its format ------------------------------------------------------------------------------------------

def checksum(data, value=0xFF):
    for byte in data:
        value = ((value + byte) & 0xFFFF) ^ (byte ^ 0xFF)
    return value


def unpack_block(data):
    out, at, flags, left = bytearray(), 0, 0, 0
    while at < len(data):
        if not left:
            flags, left = struct.unpack_from(">H", data, at)[0], 16
            at += 2
            if at >= len(data):
                break
        flag, flags, left = flags & 0x8000, flags << 1 & 0xFFFF, left - 1
        if not flag:
            out.append(data[at])
            at += 1
            continue
        code = struct.unpack_from(">H", data, at)[0]
        if code >> 4:
            for _ in range((code & 15) + 3):
                out.append(out[-(code >> 4)])
            at += 2
        else:
            out += data[at + 3:at + 4] * (((code & 15) << 8 | data[at + 2]) + 16)
            at += 4
    return bytes(out)


def read_archive(path):
    """The files of an ISD1 archive without a key; every checksum and place in it is checked."""
    with open(path, "rb") as fh:
        data = fh.read()
    magic, count, table_at, table_size, table_sum, header_sum = struct.unpack_from("<4s5I", data)
    assert magic == b"ISD1" and table_size == count * 0x1C and table_at + table_size == len(data)
    assert table_sum == checksum(data[table_at:]) and header_sum == checksum(data[:20] + bytes(4))
    files, order = {}, []
    for i in range(count):
        hashed, header_at, data_at, short = struct.unpack_from("<3I16s", data, table_at + i * 0x1C)
        header = data[header_at:header_at + 0x20]
        stored, attributes, _, size, blocks, summed, length, tables_sum = struct.unpack("<IIQIIIHH", header)
        assert summed == checksum(header[:0x18] + bytes(4) + header[0x1C:]) and length & 0x8000 and attributes == 0x20
        length &= 0x7FFF
        at = header_at + 0x20
        name, sizes, types = data[at:at + length], data[at + length:at + length + 4 * blocks], data[at + length + 4 * blocks:data_at]
        assert len(types) == blocks and tables_sum == checksum(types, checksum(sizes, checksum(name)))
        upper = name.upper()
        assert hashed == length << 16 | sum(upper) & 0xFFFF and short.rstrip(b"\0") == upper[-16:]
        content, at = b"", data_at
        for entry, kind in zip(struct.unpack("<%dI" % blocks, sizes), types):
            block = data[at:at + (entry & 0xFFFF)]
            assert entry >> 16 == checksum(block)
            content += unpack_block(block) if kind else block
            at += len(block)
        assert at == header_at + stored and len(content) == size
        files[name.decode("latin-1")] = content
        order.append((hashed, upper))
    assert order == sorted(order)
    return files


# --- the tests -----------------------------------------------------------------------------------------------------------

def test_new():
    said = run("new", "MyMod", "--name", 'My "mod"')
    made = table("MyMod/mod.toml")
    check("new: the folder and its mod.toml", made == {"id": "mymod", "name": 'My "mod"', "version": "1.0"} and
          os.path.isdir(os.path.join(MODS, "MyMod", "Tables", "OpenHD2")) and "mymod:my_rifle" in said, said)
    check("new: not over one that is there", "is there already" in run("new", "MyMod", code=2))
    check("new: a wrong id", "small letters" in run("new", "Other", "--id", "My Mod", code=2) and not os.path.exists(os.path.join(MODS, "Other")))


def test_convert():
    write("Mods/Big/Tables/ingamesounds.DEF", sounds(("shot", [("a.wav", 0.5)]), ("new", [("c.wav", 1.0), ("d.wav", 1.0)])))
    write("Mods/Big/mpmaplist.txt", maps("Alpha", "Gamma"))
    said = run("convert", "Big")
    small = table("Big/Tables/OpenHD2/sounds.toml")["weapon_shooting"]
    with open(os.path.join(MODS, "Big", "Tables", "OpenHD2", "sounds.toml"), encoding="utf-8") as fh:
        text = fh.read()
    check("convert: what is different in the sounds", set(small) == {"0", "1"} and "volume = 0.5" in text and "c.wav" in text and
          small["1"]["name"] == "new" and "name" not in small["0"], text)
    listed = table("Big/Tables/OpenHD2/maps.toml")
    check("convert: and in the maps", "Gamma" in str(listed) and "Beta" in str(listed) and "Alpha" not in str(listed).replace("like': 'Alpha", ""), listed)
    check("convert: it says to take the whole ones out", "Take the whole tables out" in said, said)
    check("convert: nothing is written over", "--force" in run("convert", "Big", code=2))
    run("convert", "Big", "--force", "--table", "sounds")
    check("convert: compared with itself", "nothing is different" in run("convert", "Big", "--base", "Big", "--table", "maps", "--output", "out"))
    run("convert", "Mods/Big/mpmaplist.txt", "--all", "--output", "all.toml")
    with open(os.path.join(GAME, "all.toml"), "rb") as fh:
        check("convert: --all", "Alpha" in fh.read().decode())
    run("pack", "Big", "Big2.dta")
    run("convert", "Big2.dta", "--table", "sounds", "--output", "from_archive.toml")
    with open(os.path.join(GAME, "from_archive.toml"), "rb") as fh:
        check("convert: from an archive", tomllib.load(fh)["weapon_shooting"] == small)
    run("convert", "Others.dta", "--all", "--output", "game.toml")
    with open(os.path.join(GAME, "game.toml"), "rb") as fh:
        check("convert: from one of the game's archives", "a.wav" in fh.read().decode())
    check("convert: no table", "is not the name of a table" in run("convert", "Mods/MyMod/mod.toml", code=2))
    shutil.rmtree(os.path.join(MODS, "Big"))


def test_check():
    check("check: nothing wrong", "No problems" in run("check"))
    write("Mods/MyMod/Tables/OpenHD2/vehicles.toml", "[nonsense]\nx = 1\n")
    write("Mods/MyMod/Tables/OpenHD2/sounds.toml", "[weapon_shooting.0]\nname = \"loud\"\nvolumes = 2\n")
    write("Mods/MyMod/Tables/OpenHD2/texts/english.toml", "[texts]\n1 = \"one\"\n")
    write("Mods/MyMod/Tables/OpenHD2/item.toml", "")
    write("Mods/MyMod/MyMod/Tables/OpenHD2/items.toml", "")
    write("Mods/Other/Tables/OpenHD2/shots.toml", "oops\n")
    said = run("check", code=1)
    for what, words in (("a section that no table has", "vehicles.toml in MyMod, line 1"), ("a value that is none", "sounds.toml in MyMod, line 3"),
                        ("a file with another name", "OpenHD2\\item.toml in MyMod: the game has no table"),
                        ("a mod in a folder of its own", "right in the mod"), ("no TOML", "shots.toml in Other")):
        check("check: " + what, words in said, said)
    said = run("check", "Other", code=1)
    check("check: one mod", "1 problem with Other" in said and "MyMod," not in said.partition("problem")[2], said)
    check("check: no such mod", "there is no mod" in run("check", "Nobody", code=2))
    check("check: outside of the game", "the game was not found" in run("check", code=2, folder=WORK))
    for name in ("vehicles.toml", "sounds.toml", "item.toml"):
        os.remove(os.path.join(MODS, "MyMod", "Tables", "OpenHD2", name))
    shutil.rmtree(os.path.join(MODS, "MyMod", "MyMod"))
    shutil.rmtree(os.path.join(MODS, "Other"))
    said = run("check")
    check("check: all put right", "No problems" in said and "not checked" not in said, said)


def test_values():
    write("Mods/MyMod/Tables/OpenHD2/sounds.toml", "[weapon_shooting.0]\nchance = 40\n")
    write("Mods/Other/Tables/OpenHD2/sounds.toml", "[weapon_shooting.0]\nchance = 50\nvolume = 0.25\n")
    write("Mods/load_order.txt", "Other\nMyMod\n")
    said = run("values", "sounds")
    check("values: the higher mod's, and what it hides", 'weapon_shooting.0.chance = 50    (Other, line 2)\n      not 40    (MyMod, line 2)' in said, said)
    write("Mods/load_order.txt", "MyMod\nOther\n")
    said = run("values")
    check("values: in the other order", 'weapon_shooting.0.chance = 40    (MyMod, line 2)\n      not 50' in said and "volume = 0.25" in said and
          'texts.1 = "one"' in said, said)
    check("values: of one mod", "volume" not in run("values", "sounds", "--mod", "MyMod"))
    check("values: a part", "1 value\n" in run("values", "sounds.weapon_shooting.0.volume"))
    write("Mods/Other/Tables/OpenHD2/sounds.toml", "[restore.weapon_shooting.0]\nchance = true\nvolume = true\n")
    said = run("values", "sounds")
    check("values: restored", "weapon_shooting.0.chance = 40" in said, said)
    write("Mods/load_order.txt", "Other\nMyMod\n")
    said = run("values", "sounds")
    check("values: restored by the higher mod", 'weapon_shooting.0.chance is restored    (Other, line 2)\n      not 40    (MyMod, line 2)' in said and
          "volume" not in said and "1 value\n" in said, said)
    check("values: restored, of one mod", "is restored" in run("values", "--mod", "Other") and "is restored" in run("values", "--mod", "MyMod"))
    said = run("check", "Other")
    check("check: what restores nothing", "Other, line 3: restore.weapon_shooting.0.volume: no lower file changes this" in said and
          "restore.weapon_shooting.0.chance" not in said, said)
    write("Mods/Other/Tables/OpenHD2/sounds.toml", "[weapon_shooting.0]\nchance = 50\nvolume = 0.25\n")
    write("Mods/load_order.txt", "MyMod\nOther\n")
    check("values: no such table", "has no table nonsense" in run("values", "nonsense", code=2))
    write("Mods/MyMod/Tables/OpenHD2/texts/polish.toml", "[texts]\n1 = \"jeden\"\n")
    check("check: a language that is not there", "polish.toml in MyMod was not checked" in run("check"))
    write("Mods/profiles/one.txt", "Other\n")
    check("values: with a profile", 'chance = 40' not in run("values", "sounds", "--profile", "one"))


def test_pack():
    random.seed(7)
    contents = {
        "mod.toml": b"id = \"packed\"\n", "Models/empty.4ds": b"", "Models/One.4ds": b"x", "Models/zeros.4ds": bytes(100000),
        "Maps/noise.bmp": random.randbytes(70000), "Maps/words.txt": b"".join(random.choice((b"rifle ", b"pistol ", b"aaa", b"\n")) for _ in range(40000)),
        "Maps/runs.bin": b"".join(bytes([random.randrange(4)]) * random.choice((1, 2, 3, 15, 16, 17, 18, 19, 4110, 4111, 4112, 9000)) for _ in range(300)),
        "Maps/block.bin": random.randbytes(300) * 110 + bytes(0x8000 * 2 - 33000), "Tables/OpenHD2/shots.toml": b"",
    }
    for name, content in contents.items():
        write("Mods/Packed/" + name, content)
    write("Mods/Packed/.git/config", "no")
    for compression in ("lzss", "none"):
        said = run("pack", "Packed", "--compression", compression)
        try:
            files = read_archive(os.path.join(MODS, "Packed.dta"))
        except (AssertionError, IndexError, struct.error) as error:
            check("pack: %s: the archive" % compression, False, "line %d: %r" % (error.__traceback__.tb_next.tb_lineno, error))
            continue
        check("pack: %s: every file" % compression, files == {name.replace("/", "\\"): content for name, content in contents.items()}, sorted(files))
        check("pack: %s: its size" % compression, (os.path.getsize(os.path.join(MODS, "Packed.dta")) < 200000) == (compression == "lzss"), said)
    check("pack: no half archive is left", not os.path.exists(os.path.join(MODS, "Packed.dta.part")))
    check("pack: not over another name without --force", "--force" in run("pack", "Packed", "Mods/Packed.dta", code=2))
    check("pack: only .dta", ".dta" in run("pack", "Packed", "x.zip", code=2))
    run("pack", "MyMod")
    shutil.rmtree(os.path.join(MODS, "MyMod"))
    write("Mods/Big/Maps/long.bin", b"rifle pistol " * 20000 + bytes(50000))
    write("Mods/Big/mpmaplist.txt", maps(*("Map%d" % i for i in range(3000))))
    run("pack", "Big")
    run("convert", "Mods/Big/mpmaplist.txt", "--all", "--output", "loose.toml")
    run("convert", "Mods/Big.dta", "--all", "--output", "packed.toml")
    with open(os.path.join(GAME, "loose.toml"), "rb") as loose, open(os.path.join(GAME, "packed.toml"), "rb") as packed:
        check("pack: the game's library unpacks many blocks", loose.read().partition(b"\n")[2] == packed.read().partition(b"\n")[2])
    shutil.rmtree(os.path.join(MODS, "Big"))
    os.remove(os.path.join(MODS, "Big.dta"))
    said = run("values", "sounds")
    check("pack: the game's library reads it", 'chance = 40    (MyMod.dta, line 2)' in said, said)


def main():
    shutil.rmtree(GAME, ignore_errors=True)
    os.makedirs(MODS)
    # (An archive of the game's, with its key: the mods come with the first one.)
    write("Tables/IngameSounds.def", sounds(("shot", [("a.wav", 1.0)])), os.path.join(WORK, "others"))
    subprocess.run([sys.executable, DTA_PACK, os.path.join(WORK, "others"), os.path.join(GAME, "Others.dta"), "--key", "Others.dta",
                    "--compression", "lzss", "--workers", "1"], check=True, capture_output=True)
    write("Text/english/all_txt.txt", '1    "eins"\n')
    write("mpmaplist.txt", maps("Alpha", "Beta"))
    said = run()
    check("without anything: help", all("hd2mod " + name in said for name in ("new", "convert", "check", "values", "pack")))
    check("a wrong command", "there is no command" in run("pakc", code=2))
    check("a wrong option", "is not known" in run("pack", "--fast", code=2))
    test_new()
    test_convert()
    test_check()
    test_values()
    test_pack()
    print("%d failed" % failed)
    return failed != 0


if __name__ == "__main__":
    sys.exit(main())

"""Translate the soldiers' kits, GameData\\presets.def, into OpenHD2's loadouts.toml (docs/Data_Tables.md).

    python convert_loadouts.py presets.def loadouts.toml                    every kit
    python convert_loadouts.py presets.def loadouts.toml --base stock.def   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, read_fields, record_sections, save

# As loadout_presets.h's and loadout_table.cpp's.
SIZES = {0: 0x1B0, 1: 0x1B4}
SIZE, NAME_SIZE, BELT, PACK, FLAGS = 0x1B8, 0x20, (0x34, 14), (0xA8, 32), 0x1AC
LAST_ITEM, MOST = 32767, 100000
PLACES = [(key, "i", -1, LAST_ITEM, "-1") for key in ("head", "hands", "long_gun", "uniform", "backpack")]
REST = [("text", "i", -1, 900000000, "-1"), ("soldier", "i", 0, 999, "0")]
USES = {0x01: "campaign", 0x04: "listed", 0x02: "network", 0x10: "axis", 0x20: "allied", 0x40: "deathmatch"}


def read_items(data, place, where, problems):
    at, most = place
    count = struct.unpack_from("<i", data, at)[0]
    items = list(struct.iter_unpack("<2i", data[at + 4:at + 4 + 8 * min(max(count, 0), most)]))
    right = [item for item in items if 0 <= item[0] <= LAST_ITEM and 1 <= item[1] <= MOST]
    if len(right) != len(items) or count > most:
        problems.append(f"{where}: {[item for item in items if item not in right] or count} cannot be: left out")
    return json.dumps(right)


def read_preset(data, where, problems):
    name = data[:NAME_SIZE].split(b"\0")[0][:NAME_SIZE - 1].decode("ascii", "replace").replace("\ufffd", "?") or "?"
    flags = struct.unpack_from("<I", data, FLAGS)[0]
    if flags & ~sum(USES):
        problems.append(f"{where}: its flags, {flags:#x}, are not all known")
    values = {"name": json.dumps(name), "uses": json.dumps([use for bit, use in USES.items() if flags & bit])}
    values |= read_fields(data[NAME_SIZE:], PLACES, where, problems)
    values["belt"] = read_items(data, BELT, f"{where}.belt", problems)
    values["pack"] = read_items(data, PACK, f"{where}.pack", problems)
    return values | read_fields(data[FLAGS + 4:], REST, where, problems)


def read_table(path, problems):
    data = path.read_bytes()
    version, count = struct.unpack_from("<2i", data)
    size = SIZES.get(version, SIZE)
    if len(data) < 8 + size * count:
        raise SystemExit(f"{path}: not a table of kits")
    # (What an older version has not: no text, the first soldier.)
    rest = struct.pack("<2i", -1, 0)[size - SIZE:] if size < SIZE else b""
    return {number: read_preset(data[8 + number * size:8 + (number + 1) * size] + rest, f"presets.{number}", problems) for number in range(count)}


def main():
    args = arguments("presets.def", "loadouts", has_names=False, folder="GameData\\")
    problems = []
    presets = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else None
    sections = record_sections("presets", presets, base, problems)
    # (A name without a text is shown in the old one's place.)
    for (_, number), values in sections.items():
        if "name" in values:
            values["text"] = presets[int(number)]["text"]
    return save(args, "convert_loadouts.py", "kits", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

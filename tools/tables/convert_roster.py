"""Translate the soldiers to choose from, Tables\\HumanStore.def, into OpenHD2's roster.toml (docs/Data_Tables.md).

    python convert_roster.py HumanStore.def roster.toml                    every soldier
    python convert_roster.py HumanStore.def roster.toml --base stock.def   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, chunks, note_text, read_fields, record_sections, save

# As profile_roster.cpp's and roster_table.cpp's.
FIRST, LAST, NICK, FACE, STATS = 0x2396, 0x23A0, 0x23AA, 0x23F0, 0x26AD
RANK, MEDAL, EXPERIENCE, MISSIONS, CAMPAIGN_MISSIONS = 0x26DE, 0x26FC, 0x26F3, 0x26F4, 0x26F5
MANY = 1000000
NUMBERS = {RANK: ("rank", 7), EXPERIENCE: ("experience", MANY), MISSIONS: ("missions", MANY), CAMPAIGN_MISSIONS: ("campaign_missions", MANY)}
STAT_FIELDS = [
    ("text", "i", -1, 900000000, "-1"), ("health", "f", 0, 100000, "0.0"), ("strength", "f", 0, 1000, "0.0"), ("endurance", "f", 0, 100, "0.0"),
    ("morale", "f", 0, 100, "0.0"), ("shooting", "f", 0, 100, "0.0"), ("skill_5", "f", 0, 100, "0.0"), ("stealth", "f", 0, 100, "0.0"),
    ("first_aid", "f", 0, 100, "0.0"), ("lockpicking", "f", 0, 100, "0.0"),
]
MEDALS = 12


def read_soldier(data, where, encoding, problems):
    found = chunks(data, where, problems)
    parts = dict(found)
    values = {}
    for identity, key, without in ((FIRST, "first_name", b"First"), (LAST, "last_name", b"Last"), (NICK, "nickname", b""), (FACE, "face", b"x_f_001.bmp")):
        values[key] = note_text(parts.get(identity, without).split(b"\0")[0], encoding)
    for identity, (key, most) in NUMBERS.items():
        values |= read_fields(parts.get(identity, b""), [(key, "i", 0, most, "0")], where, problems)
    medals = [struct.unpack_from("<i", content)[0] for identity, content in found if identity == MEDAL and len(content) >= 4]
    values["medals"] = json.dumps([medal for medal in medals if 0 <= medal < MEDALS])
    if STATS not in parts:
        problems.append(f"{where}: its skills are missing, or in an older form that this does not read")
    return values | read_fields(parts.get(STATS, b""), STAT_FIELDS, where, problems)


def read_table(path, encoding, problems):
    root = chunks(path.read_bytes(), "the file", problems)
    if not root:
        raise SystemExit(f"{path}: not a table of soldiers")
    return {number: read_soldier(content, f"soldiers.{number}", encoding, problems)
            for number, (_, content) in enumerate(chunks(root[0][1], "the table", problems))}


def main():
    args = arguments("HumanStore.def", "roster")
    problems = []
    soldiers = read_table(args.table, args.encoding, problems)
    base = read_table(args.base, args.encoding, []) if args.base else None
    return save(args, "convert_roster.py", "soldiers", record_sections("soldiers", soldiers, base, problems), problems)


if __name__ == "__main__":
    sys.exit(main())

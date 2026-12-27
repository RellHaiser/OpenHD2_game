"""Translate the game's tables of animations, Tables\\anim.sav (soldiers) and Tables\\dog_anim.sav, into OpenHD2's
animations.toml (docs/Data_Tables.md).

    python convert_animations.py anim.sav animations.toml                     every slot that has an animation
    python convert_animations.py anim.sav animations.toml --base stock.sav    only what is different from another table
    python convert_animations.py dog_anim.sav animations.toml                 the same with a dogs' table; --base too

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import math
import re
import struct
import sys
from pathlib import Path

from tables_common import arguments, note_text, number_text, save

NAMES_FILE = Path(__file__).resolve().parents[2] / "src/game/human_anim_ids.inc"

STANCES = ("standing", "crouching", "lying")
PACES = ("slow", "walk", "run", "limping", "guard", "sprint")
CARRY_TABLES = ("hands", "smg", "sidearm", "rifle", "lmg", "launcher", None)    # (the game never reads the seventh)
SEAT_STANCES = (*STANCES, "unused")
STARTS = {3: "beginning", 5: "time_left", 9: "share"}   # by the flags of a slot
# The ids of the body's animations: those with three slots, and from FIRST_WAY on those with six more for each.
MOVEMENT_IDS, FIRST_WAY, WAYS = 166, 190, 16
CARRY_IDS, ACTIVITY_IDS, SEAT_WEAPONS, DOG_ANIMS = 91, 75, 3, 23
SHORTEST_FILE = 5                                       # the game takes shorter names for none
# Where a record has its values, as anim_table.cpp's: its size, the file's name, flags, blend time and weight.
MOVEMENT = (0x1C, 0x08, 0x00, 0x04, None)
CARRY = (0x20, 0x04, 0x00, 0x1C, 0x18)
SEAT_WEAPON = (0x14, 0x00, None, None, None)
NAME_SIZE = 0x14
DOG = (0x18, 0x00, None, 0x14, None)


def read_names():
    """The names of the lists in human_anim_ids.inc: {list: {number: name}}."""
    names = {}
    for name_list, name, number in re.findall(r"^ANIM_ID\((\w+), (\w+), (0x\w+)\)", NAMES_FILE.read_text(encoding="utf-8"), re.M):
        names.setdefault(name_list, {})[int(number, 16)] = name.lower()
    return names


def slots_of_soldiers(names):
    """The slots of anim.sav in their order: (the path of its section, the layout of its record)."""
    def name(name_list, number):
        return names[name_list].get(number, f"unknown_{number:02x}")

    slots = []
    for table in ("movement_1", "movement_2"):
        slots += [((table, name("HUMAN_ANIM", number), stance), MOVEMENT) for number in range(MOVEMENT_IDS) for stance in STANCES]
        slots += [((table, name("HUMAN_ANIM", number), stance, pace), MOVEMENT)
                  for number in range(FIRST_WAY, FIRST_WAY + WAYS) for stance in STANCES for pace in PACES]
    for table in CARRY_TABLES:
        slots += [(table and ("carry", table, name("CARRY_ANIM", number), stance), CARRY) for number in range(CARRY_IDS) for stance in STANCES]
    slots += [(("activities", name("ACTIVITY", number), stance), MOVEMENT) for number in range(ACTIVITY_IDS) for stance in STANCES]
    slots += [(("seat_weapons", str(weapon), stance), SEAT_WEAPON) for stance in SEAT_STANCES for weapon in range(SEAT_WEAPONS)]
    return slots


def slots_of_dogs(names):
    return [(("dogs", names["DOG_ANIM"].get(number, f"unknown_{number:02x}")), DOG) for number in range(DOG_ANIMS)]


def read_record(record, layout, where, problems):
    """The values of a slot as TOML, none for an empty one."""
    _, name, flags, blend, weight = layout
    file = record[name:name + NAME_SIZE].split(b"\0")[0]
    if len(file) < SHORTEST_FILE:
        if file:
            problems.append(f"{where}.file is shorter than {SHORTEST_FILE} characters, no name for the game: left out")
        return {}
    if len(file) == NAME_SIZE or not all(0x20 <= c < 0x7F for c in file):
        problems.append(f"{where}.file has more than {NAME_SIZE - 1} characters or other than plain ones: left out")
        return {}
    values = {"file": note_text(file, "ascii")}
    if flags is not None:
        start = STARTS.get(struct.unpack_from("<I", record, flags)[0])
        if start:
            values["start"] = f'"{start}"'
        else:
            problems.append(f"{where} has flags that are not known: left out")
    for key, offset in (("blend", blend), ("weight", weight)):
        if offset is None:
            continue
        data = record[offset:offset + 4]
        if layout is DOG:
            values[key] = str(struct.unpack("<i", data)[0])
        elif math.isfinite(struct.unpack("<f", data)[0]):
            values[key] = number_text(data)
        else:
            problems.append(f"{where}.{key} is not a number: left out")
    return values


def read_table(path, problems):
    """The sections: {path: {key: the value as TOML}}, with the empty slots' too."""
    data = path.read_bytes()
    names = read_names()
    slots = slots_of_dogs(names) if len(data) == DOG_ANIMS * DOG[0] else slots_of_soldiers(names)
    if len(data) != sum(layout[0] for _, layout in slots):
        raise SystemExit(f"{path}: {len(data)} bytes, neither an anim.sav nor a dog_anim.sav of the game's version 1.12")
    sections = {}
    at = 0
    for section, layout in slots:
        record = data[at:at + layout[0]]
        at += layout[0]
        if section:
            sections[section] = read_record(record, layout, ".".join(section), problems)
    return sections


def without_base(sections, base):
    """What is different from `base`; an animation that is not there any more has no file."""
    changes = {}
    for path, values in sections.items():
        old = base.get(path, {})
        if values:
            # (An animation in a slot that had none: with all of its values.)
            changes[path] = {key: text for key, text in values.items() if old.get(key) != text}
        elif old:
            changes[path] = {"file": '""'}
    return changes


def together(sections):
    """What both of the bodies' tables have, once."""
    merged = {}
    for path, values in sections.items():
        if path[0] == "movement_2" and values == sections[("movement_1", *path[1:])]:
            continue
        if path[0] == "movement_1" and values == sections[("movement_2", *path[1:])]:
            path = ("movement", *path[1:])
        if values:
            merged[path] = values
    return merged


def main():
    args = arguments("anim.sav", "animations", has_names=False)
    problems = []
    sections = read_table(args.table, problems)
    if args.base:
        base = read_table(args.base, [])
        if base.keys() != sections.keys():
            raise SystemExit("One is a table of soldiers and the other of dogs.")
        sections = without_base(sections, base)
    sections = together(sections)
    return save(args, "convert_animations.py", "slots", sections, problems, len(sections))


if __name__ == "__main__":
    sys.exit(main())

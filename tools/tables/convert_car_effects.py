"""Translate the vehicles' effects, Tables\\effects_car.def, into OpenHD2's car_effects.toml (docs/Data_Tables.md).

    python convert_car_effects.py effects_car.def car_effects.toml                    every effect
    python convert_car_effects.py effects_car.def car_effects.toml --base stock.def   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, read_fields, record_sections, save

# As car_effect_table.cpp's: S_CarEffectDef's fields after its two names.
SIZE, NAME_SIZE = 0xF0, 0x20
LONG, WIDE, TURNS, UNKNOWN = 3600000, 10000, 36000, 10000000
SPEED = "[0.0, 0.0, 0.0]"
FIELDS = {
    0x40: ("start_color", "3f", 0, 1, "[0.0, 0.0, 0.0]"),
    0x50: ("end_color", "3f", 0, 1, "[0.0, 0.0, 0.0]"),
    0x70: ("interval", "i", 0, LONG, "0"),
    0x74: ("interval_more", "i", 0, LONG, "0"),
    0x78: ("life", "i", 0, LONG, "0"),
    0x7c: ("life_more", "i", 0, LONG, "0"),
    0x80: ("growth_least", "f", -WIDE, WIDE, "0.0"),
    0x84: ("growth_most", "f", -WIDE, WIDE, "0.0"),
    0x88: ("position_spread", "f", -WIDE, WIDE, "0.0"),
    0x8c: ("direction_spread", "f", -WIDE, WIDE, "0.0"),
    0x90: ("turn_interval", "i", 0, LONG, "0"),
    0x94: ("turn_interval_more", "i", 0, LONG, "0"),
    0xa0: ("turn_spread", "f", -WIDE, WIDE, "0.0"),
    0xa4: ("fade_in", "f", -1, 1, "0.0"),
    0xa8: ("fade_out", "f", -1, 1, "0.0"),
    0xac: ("opacity", "f", 0, 1, "0.0"),
    0xb0: ("start_velocity", "3f", -WIDE, WIDE, SPEED),
    0xbc: ("end_velocity", "3f", -WIDE, WIDE, SPEED),
    0xc8: ("spin_least", "d", -TURNS, TURNS, "0.0"),
    0xcc: ("spin_most", "d", -TURNS, TURNS, "0.0"),
    0xd4: ("start_size", "f", -WIDE, WIDE, "0.0"),
    0x9c: ("unknown_9c", "i", 0, UNKNOWN, "0"),
    0xd0: ("unknown_d0", "i", 0, UNKNOWN, "0"),
    0xd8: ("unknown_d8", "i", 0, UNKNOWN, "0"),
}
BLENDS = {0: "add", 1: "opaque", 2: "normal"}
SORTED, FLAGS, PICTURE = 0x100, 0x98, 0x60


def read_name(data, where, problems):
    name = data.split(b"\0")[0]
    if len(name) >= NAME_SIZE or not all(0x20 <= c < 0x7F for c in name):
        problems.append(f"{where}: a file's name is too long or has other than plain characters: left out")
        return '""'
    return json.dumps(name.decode("ascii"))


def read_effect(data, where, problems):
    values = {"texture": read_name(data[:NAME_SIZE], where, problems), "alpha_texture": read_name(data[NAME_SIZE:2 * NAME_SIZE], where, problems)}
    for at, field in FIELDS.items():
        values |= read_fields(data[at:], [field], where, problems)
    numbers = read_fields(data[PICTURE:], [(str(n), "f", -100, 100, "0.0") for n in range(4)], f"{where}.picture", problems)
    values["picture"] = f"[{', '.join(numbers.values())}]"
    flags = struct.unpack_from("<I", data, FLAGS)[0]
    values["blend"] = json.dumps(BLENDS.get(flags & 7, "add"))
    values["sorted"] = "true" if flags & SORTED else "false"
    if flags & 7 not in BLENDS or flags & ~(7 | SORTED):
        problems.append(f"{where}: its flags, {flags:#x}, are not all known: {values['blend']} in their place")
    return values


def read_table(path, problems):
    data = path.read_bytes()
    if not data or len(data) % SIZE:
        raise SystemExit(f"{path}: not a table of the vehicles' effects")
    return {number: read_effect(data[number * SIZE:(number + 1) * SIZE], f"effects.{number}", problems) for number in range(len(data) // SIZE)}


def main():
    args = arguments("effects_car.def", "car_effects", has_names=False)
    problems = []
    effects = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else None
    sections = record_sections("effects", effects, base, problems, new_name="Effect")
    return save(args, "convert_car_effects.py", "effects", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

"""Translate the vehicles' tyres, Tables\\tyres.bin, into OpenHD2's tyres.toml (docs/Data_Tables.md).

    python convert_tyres.py tyres.bin tyres.toml                    every type
    python convert_tyres.py tyres.bin tyres.toml --base stock.bin   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, read_fields, record_sections, save

# As tyre_table.cpp's.
VERSION, NAME_SIZE, MATERIALS, MAX_ID = 1, 0x20, 256, 100000
FIELDS = [
    ("most_grip", "f", 0.001, 1000, "12.0"), ("peak_slip", "f", 0.1, 180, "9.0"), ("full_slip", "f", 0.1, 180, "30.0"),
    ("slide_grip", "f", 0, 1, "0.9"), ("tilt_grip", "f", 0, 1, "0.5"), ("grip_along", "f", 0.001, 100, "1.2"),
    ("grip_across", "f", 0.001, 100, "1.2"), ("rolling", "f", 0, 100, "0.02"), ("rim_most_grip", "f", 0.001, 1000, "10.0"),
    ("rim_grip_along", "f", 0.001, 100, "0.9"), ("rim_grip_across", "f", 0.001, 100, "0.9"), ("rim_rolling", "f", 0, 100, "0.1"),
]


def read_table(path, problems):
    data = path.read_bytes()
    version, count = struct.unpack_from("<2i", data)
    if version != VERSION:
        raise SystemExit(f"{path}: not a table of tyres")
    types, at = {}, 8
    for _ in range(count):
        _, name, number, entries = struct.unpack_from(f"<i{NAME_SIZE}s2i", data, at)
        at += 12 + NAME_SIZE
        where = f"types.{number}"
        surfaces = {}
        for _ in range(entries):
            material, size = struct.unpack_from("<iI", data, at)
            values = read_fields(data[at + 8:at + 8 + size], FIELDS, f"{where}.surfaces.{material}", problems)
            at += 8 + size
            if 0 <= material < MATERIALS:
                surfaces[str(material)] = values        # (the last one counts)
            else:
                problems.append(f"{where}: there is no material {material}: left out")
        text = name.split(b"\0")[0][:NAME_SIZE - 1].decode("ascii", "replace").replace("\ufffd", "?") or "?"
        if 0 <= number < MAX_ID:
            types[number] = {"name": json.dumps(text), "surfaces": surfaces}
        else:
            problems.append(f"{where}: the number is not from 0 to {MAX_ID - 1}: left out")
    return types


def main():
    args = arguments("tyres.bin", "tyres", has_names=False)
    problems = []
    types = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else None
    for number, values in (base or {}).items():
        if number in types and (gone := [key for key in values["surfaces"] if key not in types[number]["surfaces"]]):
            problems.append(f"types.{number} has no surfaces {', '.join(gone)}, which the other table has: a file cannot take these out")
    return save(args, "convert_tyres.py", "types", record_sections("types", types, base, problems, "name"), problems)


if __name__ == "__main__":
    sys.exit(main())

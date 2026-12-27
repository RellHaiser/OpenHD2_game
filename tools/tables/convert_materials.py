"""Translate a material table of the original game, Tables\\hdmaterials.def, into OpenHD2's materials.toml
(docs/Data_Tables.md).

    python convert_materials.py hdmaterials.def materials.toml                    every value of every material
    python convert_materials.py hdmaterials.def materials.toml --base stock.def   only what is different from another table

The first is the whole file in the new format; the second is what a mod changes. Both are read back and compared with the
table before anything is written. The fields come from src/game/material_fields.inc, which the game is built with.

The original game's table is in its archives: this reads unpacked files. What it writes from one is the game's data and does
not belong into this repository.

Python 3.11 or later.
"""
import math
import re
import struct
import sys
from pathlib import Path
from typing import NamedTuple

from tables_common import arguments, note_text, number_text, save

FIELDS_FILE = Path(__file__).resolve().parents[2] / "src/game/material_fields.inc"

RECORD = 0x100
NAME = 0x20
MATERIALS = 256
WITHOUT_KEY = (0x60, 0xD8)                              # 0 in every known table; nothing reads it


class Field(NamedTuple):
    key: str
    type: str
    offset: int
    start: float                                        # a new material's value


def read_fields(path):
    text = path.read_text(encoding="utf-8")
    fields = [Field(key, kind, int(offset, 16), float(start)) for key, kind, offset, start, _ in
              re.findall(r'^MATERIAL_FIELD\("(\w+)", (\w+), (0x\w+), (-?\d+), (\w+)\)$', text, re.M)]
    if not fields or len(fields) != len(re.findall(r'^MATERIAL_FIELD\(', text, re.M)):
        raise SystemExit(f"{path}: a line that this script cannot read")
    return fields


def value_text(field, record, where, encoding, problems):
    """The value of `field` in the record as TOML."""
    data = record[field.offset:]
    if field.type == "NOTE":
        return note_text(data[:NAME].split(b"\0")[0], encoding)
    if field.type == "FLOAT":
        if not math.isfinite(struct.unpack_from("<f", data)[0]):
            problems.append(f"{where}.{field.key} is not a number: left out")
            return None
        return number_text(data[:4])
    value = struct.unpack_from("<i", data)[0]
    return '"impenetrable"' if field.type == "COST" and value == -1 else str(value)


def read_table(path, fields, encoding, problems):
    """The materials in their order: {key: the value as TOML}."""
    data = path.read_bytes()
    if len(data) % RECORD:
        problems.append(f"the file ends within a material: its last {len(data) % RECORD} bytes are left out")
    materials = []
    for number in range(min(len(data) // RECORD, MATERIALS)):
        record = data[number * RECORD:(number + 1) * RECORD]
        where = f"materials.{number}"
        if any(record[slice(*WITHOUT_KEY)]):
            problems.append(f"{where} has values between {WITHOUT_KEY[0]:#x} and {WITHOUT_KEY[1]:#x}, which have no key: left out")
        values = {field.key: value_text(field, record, where, encoding, problems) for field in fields}
        materials.append({key: text for key, text in values.items() if text is not None})
    if len(data) // RECORD > MATERIALS:
        problems.append(f"there are more than {MATERIALS} materials: the rest is left out, no surface can have them")
    return materials


def differences(materials, base, problems):
    """What makes `materials` of `base`: {number: {key: text}}."""
    if len(materials) < len(base):
        problems.append(f"the table has {len(materials)} materials, the other {len(base)}: a file cannot take any away")
    changes = {}
    for number, material in enumerate(materials):
        old = base[number] if number < len(base) else {}        # (a new one: all its values, with its name)
        changed = {key: text for key, text in material.items() if old.get(key) != text}
        if changed:
            changes[number] = changed
    return changes


def main():
    args = arguments("hdmaterials.def", "materials")
    fields = read_fields(FIELDS_FILE)
    problems = []
    materials = read_table(args.table, fields, args.encoding, problems)
    if not materials:
        raise SystemExit(f"{args.table}: no materials in it")
    written = dict(enumerate(materials))
    if args.base:
        written = differences(materials, read_table(args.base, fields, args.encoding, []), problems)
    sections = {("materials", str(number)): values for number, values in written.items()}
    return save(args, "convert_materials.py", "materials", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

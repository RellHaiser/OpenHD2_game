"""Translate an item table of the original game, Tables\\items.sav, into OpenHD2's items.toml (docs/Data_Tables.md).

    python convert_items.py items.sav items.toml                    every value of every item
    python convert_items.py items.sav items.toml --base stock.sav   only what is different from another table

The first is the whole file in the new format; the second is what a mod changes. Both are read back and compared with the
table before anything is written. The fields come from src/game/item_fields.inc, which the game is built with.

The original game's table is in Tables.dta: this reads unpacked files. What it writes from one is the game's data and does
not belong into this repository.

Python 3.11 or later.
"""
import json
import math
import re
import struct
import sys
from pathlib import Path
from typing import NamedTuple

from tables_common import arguments, note_text, number_text, save

FIELDS_FILE = Path(__file__).resolve().parents[2] / "src/game/item_fields.inc"

ITEM_TYPES = 500
RECORD_TYPES = ("ammo", "animated", "static")
WEAPONS = ("MELEE", "MINE", "PROJECTILE", "FIREARM")
STREAM = 500
COMPONENTS_OFFSET = 0x80
RESERVED = 0x20                                         # after the components


class Field(NamedTuple):
    key: str
    type: str
    offset: int
    start: float                                        # a new item's value
    names: dict                                         # number: name


class Component(NamedTuple):
    part: str
    key: str
    size: int


class Schema:
    def __init__(self, path):
        text = path.read_text(encoding="utf-8")
        names = {}
        for table, name, number in re.findall(r'^ITEM_NAME\((\w+), "(\w+)", (\d+)\)$', text, re.M):
            names.setdefault(table, {})[int(number)] = name
        self.components = [Component(part, key, int(size, 16)) for part, key, size in
                           re.findall(r'^ITEM_COMPONENT\((\w+), "(\w+)", (0x\w+)\)$', text, re.M)]
        self.parts = {component.part: [] for component in self.components}
        self.parts.update({part: [] for part in ("HEAD", "WEAPON", "AMMO", "ANIMATED", "STATIC")})
        fields = re.findall(r'^ITEM_FIELD\((\w+), "(\w+)", (\w+), (0x\w+), (-?\d+), (\w+), (\w+)\)$', text, re.M)
        for part, key, kind, offset, start, table, _ in fields:
            self.parts[part].append(Field(key, kind, int(offset, 16), float(start), names.get(table, {})))
        for macro, count in (("NAME", sum(map(len, names.values()))), ("COMPONENT", len(self.components)),
                             ("FIELD", len(fields))):
            if count != len(re.findall(rf'^ITEM_{macro}\(', text, re.M)):
                raise SystemExit(f"{path}: an ITEM_{macro} line that this script cannot read")

    def fields(self, part):
        return (self.parts["WEAPON"] if part in WEAPONS else []) + self.parts[part]


def value_text(field, data, where, encoding, problems):
    """The value of `field` at the start of `data` as TOML."""
    if field.type == "FLOAT":
        if not math.isfinite(struct.unpack_from("<f", data)[0]):
            problems.append(f"{where}.{field.key} is not a number: left out")
            return None
        return number_text(data[:4])
    if field.type == "INT":
        value = struct.unpack_from("<i", data)[0]
        return json.dumps(field.names[value]) if value in field.names else str(value)
    if field.type == "BOOL":
        return "true" if data[0] else "false"
    text = data[:8 if field.type == "STRING8" else 20].split(b"\0")[0]
    if field.type == "NOTE":
        return note_text(text, encoding)
    if any(byte < 0x20 or byte > 0x7E for byte in text) or (field.type == "STRING20" and len(text) > 19):
        problems.append(f"{where}.{field.key} is not a name of plain characters: left out")
        return None
    return json.dumps(text.decode("ascii"))


def read_table(path, schema, encoding, problems):
    """{item type: {"": {key: text}, component: {key: text}}}, the values as TOML texts, as the game reads the file."""
    data = path.read_bytes()
    items = {}
    at = 0
    for item_type in range(ITEM_TYPES):
        if at + 4 > len(data):
            break
        if struct.unpack_from("<i", data, at)[0] == 0:
            at += 4
            continue
        if at + 8 > len(data):
            break
        record = struct.unpack_from("<i", data, at + 4)[0]
        if not 0 <= record < len(RECORD_TYPES):
            problems.append(f"items.{item_type}: no item, its record type is {record} (the game skips 8 bytes)")
            at += 8
            continue
        stream = data[at + 8:at + 8 + STREAM]
        at += 8 + STREAM
        if len(stream) < STREAM:
            problems.append(f"items.{item_type}: the file ends in it")
            break
        where = f"items.{item_type}"

        def values(part, offset, name):
            texts = {field.key: value_text(field, stream[offset + field.offset:], name, encoding, problems)
                     for field in schema.fields(part)}
            return {key: text for key, text in texts.items() if text is not None}

        item = {"": {"record": json.dumps(RECORD_TYPES[record])}}
        components = {}
        offset = COMPONENTS_OFFSET
        for _ in range(2):
            kind = struct.unpack_from("<i", stream, offset)[0]
            offset += 4
            if 1 <= kind <= len(schema.components):
                component = schema.components[kind - 1]
                if component.key in components:
                    problems.append(f"{where} has two components {component.key}: the second is left out")
                else:
                    components[component.key] = values(component.part, offset, f"{where}.{component.key}")
                offset += component.size
            elif kind != 0:
                problems.append(f"{where} has a component of the unknown kind {kind}: left out")
        item[""]["components"] = "[" + ", ".join(json.dumps(key) for key in components) + "]"
        item[""].update(values("HEAD", 0, where))
        item[""].update(values(RECORD_TYPES[record].upper(), offset + RESERVED, where))
        item.update(components)
        items[item_type] = item
    return items


def start_values(schema, part):
    """What the game gives a new part, as TOML texts."""
    texts = {}
    for field in schema.fields(part):
        if field.type == "FLOAT":
            texts[field.key] = number_text(struct.pack("<f", field.start))
        elif field.type == "INT":
            texts[field.key] = json.dumps(field.names[field.start]) if field.start in field.names else str(int(field.start))
        elif field.type == "BOOL":
            texts[field.key] = "true" if field.start else "false"
        else:
            texts[field.key] = '""'
    return texts


def differences(items, base, schema):
    """What makes `items` of `base`."""
    changes = {}
    for item_type in sorted(items.keys() | base.keys()):
        if item_type not in items:
            changes[item_type] = {"": {"present": "false"}}
            continue
        new, old = items[item_type], base.get(item_type)
        if old is None:
            changes[item_type] = new
            continue
        old = {part: dict(values) for part, values in old.items()}
        change = {"": {}}
        if new[""]["record"] != old[""]["record"]:
            # The game starts the record type's own values anew.
            for part, key in (("AMMO", '"ammo"'), ("ANIMATED", '"animated"'), ("STATIC", '"static"')):
                if key == old[""]["record"]:
                    for field in schema.fields(part):
                        del old[""][field.key]
            record_part = json.loads(new[""]["record"]).upper()
            old[""].update(start_values(schema, record_part))
        for component in schema.components:             # (one the item had not starts anew too)
            if component.key in new and component.key not in old:
                old[component.key] = start_values(schema, component.part)
        for part, values in new.items():
            changed = {key: text for key, text in values.items() if old[part].get(key) != text}
            if changed or part == "":
                change[part] = changed
        if len(change) > 1 or change[""]:
            changes[item_type] = change
    return changes


def apply(changes, base, schema):
    """The table that the game makes of `base` and `changes`: the check of differences()."""
    items = {item_type: {part: dict(values) for part, values in item.items()} for item_type, item in base.items()}
    for item_type, change in changes.items():
        if change[""].get("present") == "false":
            del items[item_type]
            continue
        old = items.get(item_type, {"": {}})
        new = {"": {**start_values(schema, "HEAD"), **old[""], **change[""]}}
        own = start_values(schema, json.loads(new[""]["record"]).upper())
        same_record = old[""].get("record") == new[""]["record"]
        for part in ("AMMO", "ANIMATED", "STATIC"):
            for field in schema.fields(part):
                if field.key not in own:
                    new[""].pop(field.key, None)
        for key, text in own.items():
            if not same_record:
                new[""][key] = change[""].get(key, text)
        for key in json.loads(new[""]["components"]):
            part = next(component.part for component in schema.components if component.key == key)
            new[key] = {**start_values(schema, part), **old.get(key, {}), **change.get(key, {})}
        items[item_type] = new
    return items


def main():
    args = arguments("items.sav", "items")
    schema = Schema(FIELDS_FILE)
    problems = []
    items = read_table(args.table, schema, args.encoding, problems)
    if not items:
        raise SystemExit(f"{args.table}: no items in it")
    written = items
    if args.base:
        base = read_table(args.base, schema, args.encoding, [])
        written = differences(items, base, schema)
        again = apply(written, base, schema)
        # (Every value that the table has. One that was left out, because it cannot be read, keeps the base's.)
        if again.keys() != items.keys() or any(
                again[item_type].keys() != item.keys() or
                any(not values.items() <= again[item_type][part].items() for part, values in item.items())
                for item_type, item in items.items()):
            raise SystemExit("The differences do not make the table again: nothing written.")
        if any(item[part].keys() != again[item_type][part].keys() for item_type, item in items.items() for part in item):
            problems.append(f"What is left out keeps the value that it has in {args.base}.")
    sections = {("items", str(item_type), *filter(None, [part])): values
                for item_type, item in written.items() for part, values in item.items() if values}
    return save(args, "convert_items.py", "items", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

"""Translate the game's table of first-person animations, Tables\\FpvAnims.sav, into OpenHD2's fpv_animations.toml
(docs/Data_Tables.md).

    python convert_fpv_animations.py FpvAnims.sav fpv_animations.toml                    every item that has animations
    python convert_fpv_animations.py FpvAnims.sav fpv_animations.toml --base stock.sav   only what is different from another table

An item that has most of its animations from another one is written as that one, with "like". What is written is read back, put
together again and compared with the table first. All of a table is the game's data, and what a mod changes the mod's: neither
belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys
import tomllib

from tables_common import arguments, chunks, save, toml_text

# As fpv_anim_table.cpp's.
TABLE, ITEM, EVENT, FILE = 0x3039, 100, 2000, 1000
EVENTS = ("idle", "idle_empty", "fire", "fire_last", "aim_fire", "aim_fire_last", "reload", "jammed", "draw", "put_away",
          "put_away_empty", "aim_in", "aim_out")
VARIANTS, ITEMS, LONGEST_FILE = 4, 0x8000, 63


def read_variant(data, where, problems):
    """(file, up to which of 100 it is played)"""
    inner = chunks(data[:6 + max(struct.unpack_from("<I", data, 2)[0] - 6, 0)] if len(data) >= 6 else b"", where, problems)
    if not inner or inner[0][0] != FILE:
        return "", 0
    file, rest = inner[0][1].split(b"\0")[0], data[6 + len(inner[0][1]):]
    if len(file) > LONGEST_FILE or not all(0x20 <= c < 0x7F for c in file):
        problems.append(f"{where}: a file's name has more than {LONGEST_FILE} characters or other than plain ones: left out")
        return "", 0
    up_to = struct.unpack_from("<i", rest)[0] if len(rest) >= 4 else 0
    if not 0 <= up_to <= 100:
        problems.append(f"{where}: {up_to} is not from 0 to 100: the nearest of them is written, which is played the same")
    return file.decode("ascii"), min(max(up_to, 0), 100)


def read_table(path, problems):
    """{item: {event: ((file, up to), ...)}}: those that have any."""
    root = chunks(path.read_bytes(), "the file", problems)
    if not root or root[0][0] != TABLE:
        raise SystemExit(f"{path}: not a table of first-person animations")
    items = {}
    for identity, item in chunks(root[0][1], "the table", problems):
        number = identity - ITEM
        where = f"items.{number}"
        if not 0 <= number < ITEMS:
            problems.append(f"{where} is not an item: left out")
            continue
        for identity, event in chunks(item, where, problems):
            if not 0 <= identity - EVENT < len(EVENTS):
                problems.append(f"{where} has a chunk {identity}, which is no event: left out")
                continue
            name = EVENTS[identity - EVENT]
            variants = [read_variant(data, f"{where}.{name}", problems) for _, data in chunks(event, f"{where}.{name}", problems)]
            if len(variants) > VARIANTS:
                problems.append(f"{where}.{name} has more than {VARIANTS} files: the game does not read the rest")
            variants = variants[:VARIANTS]
            while variants and variants[-1] == ("", 0):
                variants.pop()
            if variants:
                items.setdefault(number, {})[name] = tuple(variants)
    return items


def alike(count):
    """The numbers that a list of files without any has."""
    return tuple(100 * (i + 1) // count for i in range(count))


def event_text(variants):
    """An event as TOML."""
    files = [json.dumps(file) for file, _ in variants]
    if not files:
        return '""'
    if all(file for file, _ in variants) and tuple(up_to for _, up_to in variants) == alike(len(variants)):
        return files[0] if len(files) == 1 else f"[{', '.join(files)}]"
    return "[" + ", ".join(f"{{file = {file}, up_to = {up_to}}}" for file, (_, up_to) in zip(files, variants)) + "]"


def changed(events, old):
    return {name: event_text(events.get(name, ())) for name in EVENTS if events.get(name, ()) != old.get(name, ())}


def new_item(number, items, others):
    """An item as TOML: like the one of `others` that has the most of it, if that is shorter."""
    best = changed(items[number], {})
    for other in others:
        values = {"like": str(other), **changed(items[number], items[other])}
        if len(values) < len(best):
            best = values
    return best


def sections_of(items, base):
    """{("items", number): {key: the value as TOML}}"""
    sections = {}
    for number in sorted(items.keys() | base.keys()):
        if number in base:
            values = changed(items.get(number, {}), base[number])
        else:
            # (Those of the base, which are there without this file, and of the new ones those before: never in a circle.)
            values = new_item(number, items, sorted(other for other in items if other in base or other < number))
        if values:
            sections[("items", str(number))] = values
    return sections


def put_together(text, base):
    """The table that the TOML makes of `base`, as the game does it."""
    changes = {int(number): values for number, values in tomllib.loads(text).get("items", {}).items()}
    made = {}

    def item(number):
        if number not in made:
            values = changes.get(number, {})
            events = dict(item(values["like"]) if "like" in values else base.get(number, {}))
            for name, value in values.items():
                if name == "like":
                    continue
                if isinstance(value, str):
                    value = [value] if value else []
                files = tuple((one["file"], one["up_to"]) if isinstance(one, dict) else (one, up_to)
                              for one, up_to in zip(value, alike(len(value)) if value else ()))
                events[name] = files
            made[number] = {name: variants for name, variants in events.items() if variants}
        return made[number]

    for number in changes.keys() | base.keys():
        item(number)
    return {number: events for number, events in made.items() if events}


def main():
    args = arguments("FpvAnims.sav", "fpv_animations", has_names=False)
    problems = []
    items = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else {}
    sections = sections_of(items, base)
    if put_together(toml_text(sections, ""), base) != items:
        raise SystemExit("Not the same when put together again: nothing written.")
    return save(args, "convert_fpv_animations.py", "items", sections, problems, len(sections))


if __name__ == "__main__":
    sys.exit(main())

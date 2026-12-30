"""What the converters of the game's tables (convert_*.py) have in common: values and files as TOML."""
import argparse
import json
import math
import re
import struct
import tomllib
from pathlib import Path

CHUNK_HEADER = 6                                        # its id and its size, which counts the header too


def number_text(data):
    """The shortest text that is the same 32-bit float again."""
    value = struct.unpack("<f", data)[0]
    return repr(next(number for number in (float(f"{value:.{digits}g}") for digits in range(1, 10))
                     if struct.pack("<f", number) == data))


def note_text(text, encoding):
    """The bytes of a name for people, in the code page `encoding`."""
    return json.dumps(text.decode(encoding, "backslashreplace"), ensure_ascii=False).replace("\x7f", "\\u007F")


def chunks(data, where, problems):
    """The chunks of the original's tables (src/common/chunk.h) that follow each other in `data`: [(id, content)]."""
    found = []
    at = 0
    while at < len(data):
        identity, size = struct.unpack_from("<HI", data, at) if at + CHUNK_HEADER <= len(data) else (0, 0)
        if size < CHUNK_HEADER or at + size > len(data):
            problems.append(f"{where} ends within a chunk: its last {len(data) - at} bytes are left out")
            break
        found.append((identity, data[at + CHUNK_HEADER:at + size]))
        at += size
    return found


def arguments(original, name, has_names=True, folder="Tables\\"):
    """The command line: `original` is the table's file (or a folder of them), `name` the TOML file's and what it has ("items")."""
    parser = argparse.ArgumentParser(description=f"Translate {folder}{original} into {name}.toml.")
    parser.add_argument("table", type=Path, help=f"the {original}")
    parser.add_argument("output", type=Path, help=f"the {name}.toml to write")
    parser.add_argument("--base", type=Path, help=f"write only what is different from this {original}")
    if has_names:
        parser.add_argument("--encoding", default="cp1250", help="the code page of the names in it (cp1250)")
    parser.add_argument("--force", action="store_true", help="write over an existing file")
    args = parser.parse_args()
    if args.output.exists() and not args.force:
        raise SystemExit(f"{args.output} exists: --force writes over it")
    return args


def key_text(name):
    """A table's name, between quotes when it has other characters than TOML's plain ones."""
    return name if re.fullmatch("[A-Za-z0-9_-]+", name) else json.dumps(name)


def toml_text(sections, title):
    """`sections` is {(name, name ...): {key: the value as TOML}}."""
    lines = [f"# {title}", ""]
    for path, values in sections.items():
        lines += [f"[{'.'.join(map(key_text, path))}]"] + [f"{key} = {text}" for key, text in values.items()] + [""]
    return "\n".join(lines)


def check(text, sections):
    """Reads the TOML again and compares every value: how many there are, and what is different."""
    def walk(table, path, found):
        for key, value in table.items():
            if isinstance(value, dict):
                walk(value, (*path, key), found)
            else:
                found[(*path, key)] = value

    values, read = {}, {}
    for path, entries in sections.items():
        walk({key: tomllib.loads("v = " + value)["v"] for key, value in entries.items()}, path, values)
    walk(tomllib.loads(text), (), read)
    wrong = [".".join(path) for path in sorted(read.keys() | values.keys())
             if path not in read or path not in values or read[path] != values[path]]
    return len(values), wrong


def save(args, script, name, sections, problems, entries=None):
    """Writes the file when it reads as `sections`; the script's exit code. `entries`: how many there are of `name`."""
    whole = f"What {args.table.name} changes" if args.base else f"All of {args.table.name}"
    text = toml_text(sections, f"{whole}, by tools/tables/{script}.")
    count, wrong = check(text, sections)
    if wrong:
        raise SystemExit("Not the same when read again: nothing written.\n" + "\n".join(wrong[:20]))
    args.output.write_text(text, encoding="utf-8", newline="\n")
    for problem in problems:
        print(problem)
    entries = len({path[1] for path in sections}) if entries is None else entries
    print(f"{args.output}: {entries} {name}, {count} values, each the same when read again.")
    return 1 if problems else 0


# --- tables of numbered records, as particles.toml's ------------------------------------------------------------------

DEGREES = 0.017453292519943295                          # table_fields.h's

SIZES = {"f": 4, "i": 4, "b": 1, "d": 4, "3f": 12, "skip": 4}


def degrees_text(data):
    """The shortest number of degrees that the game makes this 32-bit float of (table_fields.h's Angle)."""
    value = struct.unpack("<f", data)[0]
    for digits in range(1, 18):
        number = float(f"{value / DEGREES:.{digits}g}")
        if struct.pack("<f", number * DEGREES) == data or (number == 0 and value == 0):
            return repr(number)
    return repr(value / DEGREES)


def read_fields(data, fields, where, problems):
    """`data`'s values, one after the other, as {key: TOML}. A field: (key, a kind of SIZES, smallest, largest, what it is
    without a value or with a wrong one)."""
    values, at = {}, 0
    for key, kind, smallest, largest, start in fields:
        size = SIZES[kind]
        part = data[at:at + size]
        at += size
        if kind == "skip":
            continue
        if len(part) < size:
            values[key] = start
            continue
        if kind == "b":
            values[key] = "true" if part != b"\0" else "false"
            continue
        numbers = struct.unpack(f"<{size // 4}{'i' if kind == 'i' else 'f'}", part)
        texts = [str(numbers[0])] if kind == "i" else [degrees_text(part)] if kind == "d" else \
            [number_text(part[i:i + 4]) for i in range(0, size, 4)]
        if all(math.isfinite(number) and smallest <= float(text) <= largest for number, text in zip(numbers, texts)):
            values[key] = texts[0] if len(texts) == 1 else f"[{', '.join(texts)}]"
        else:
            values[key] = start
            problems.append(f"{where}.{key}: {', '.join(texts)} is not from {smallest} to {largest}: {start} in its place")
    return values


def same_name(name, other):
    """As the game sees two names, given as TOML: without the characters that are not plain."""
    def plain(text):
        return "".join(c for c in json.loads(text) if ord(c) < 0x80)
    return plain(name) == plain(other)


def difference(new, old, gone, within=""):
    """What makes `new` of `old`, both {key: TOML, or the same again}. `gone` has what an entry of a table is where it was in
    `old` alone: {"kinds": {"present": "false"}}."""
    found = {}
    for key, value in new.items():
        if key not in old:
            found[key] = value
        elif isinstance(value, dict):
            if part := difference(value, old[key], gone, key):
                found[key] = part
        elif value != old[key]:
            found[key] = value
    if within in gone:
        found |= {key: gone[within] for key in old if key not in new}
    return found


def sections_of(path, values):
    """{(name, name ...): {key: TOML}} of a record and the tables in it."""
    own = {key: value for key, value in values.items() if not isinstance(value, dict)}
    sections = {path: own} if own else {}
    for key, value in values.items():
        if isinstance(value, dict):
            sections |= sections_of((*path, key), value)
    return sections


def record_sections(table, records, base, problems, name_key=None, gone=None, new_name=None):
    """The sections of `records`, {number: values}, or of what is different from `base`'s. With a `name_key` one of another name is
    another record, of which nothing of the old one stays. `new_name`: for records without names, what a new one is called."""
    sections = {}
    for number, values in records.items():
        old = base.get(number) if base is not None else None
        if old is not None and name_key and not same_name(values[name_key], old[name_key]):
            old = None
        if old is not None:
            values = difference(values, old, gone or {})
        elif new_name:
            values = {"name": json.dumps(f"{new_name} {number}")} | values
        sections |= sections_of((table, str(number)), values)
    if missing := [str(number) for number in base or {} if number not in records]:
        problems.append(f"{table} has no {', '.join(missing)}, which the other table has: a file cannot take these out")
    return sections

"""What the converters of the game's tables (convert_*.py) have in common: values and files as TOML."""
import argparse
import json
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
    """The command line: `original` is the table's file, `name` the TOML file's and what it has ("items")."""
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

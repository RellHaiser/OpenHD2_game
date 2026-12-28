"""Translate the game's sound table, Tables\\IngameSounds.def, into OpenHD2's sounds.toml (docs/Data_Tables.md).

    python convert_sounds.py IngameSounds.def sounds.toml                    every sound, and the length of every spoken line
    python convert_sounds.py IngameSounds.def sounds.toml --base stock.def   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import math
import struct
import sys

from tables_common import arguments, chunks, note_text, number_text, save

# As sound_table.cpp's and sound_changes.cpp's.
TABLE, LINES, CHAPTER, GROUP = 1000, 0x41A, 0x44C, 0x4B0
GROUP_NAME, SAMPLE, ALWAYS, FILE = 0x4BA, 0x514, 0x51E, 0x578
CHAPTERS = ("puppet_movement", "object_manipulation", "weapon_shooting", "weapon_manipulation", "bullet_hit", "falling_hit",
            "explosion", "version", "vehicle_not_car", "speech", "interface", "action", "music", "weapon_shooting_dist")
GROUPS, LONGEST_FILE = 0x8000, 63
# The numbers of a file: the chunk, what the game takes when there is none, and what a new sound of a sounds.toml has.
NUMBERS = {
    "near": (0x58C, "0.0", "0.0"),
    "far": (0x596, "20.0", "20.0"),
    "volume": (0x5AA, "1.0", "1.0"),
    "chance": (0x582, "100", "100"),
    "unknown_10": (0x5A0, "0.5", "0.0"),
    "unknown_18": (0x5BE, "0.5", "0.0"),
}
RANGES = {"near": (0, 100000), "far": (0, 100000), "volume": (0, 100), "chance": (0, 100), "unknown_10": (-1000, 1000), "unknown_18": (-1000, 1000)}


def read_file(data, where, problems):
    """{"file": its name, "near": the number as TOML, ...}; None for one that cannot be written."""
    parts = dict(chunks(data, where, problems))
    name = parts.get(FILE, b"").split(b"\0")[0]
    if not name or len(name) > LONGEST_FILE or not all(0x20 <= c < 0x7F for c in name):
        problems.append(f"{where}: a file's name is empty, has more than {LONGEST_FILE} characters or other than plain ones: left out")
        return None
    file = {"file": name.decode("ascii")}
    for key, (identity, without, _) in NUMBERS.items():
        content = parts.get(identity, b"")
        file[key] = without
        if len(content) < 4:
            continue
        text = str(struct.unpack_from("<i", content)[0]) if key == "chance" else number_text(content[:4])
        if math.isfinite(float(text)) and RANGES[key][0] <= float(text) <= RANGES[key][1]:
            file[key] = text
        else:
            problems.append(f"{where}.{key}: {text} is not from {RANGES[key][0]} to {RANGES[key][1]}: {without} in its place")
    return file


def read_group(data, where, problems):
    """(name, whether it is always audible, its files)"""
    name, always, files = b"#name error", False, []
    for identity, content in chunks(data, where, problems):
        if identity == GROUP_NAME:
            name = content.split(b"\0")[0]
        elif identity == ALWAYS:
            always = content[:1] not in (b"", b"\0")
        elif identity == SAMPLE:
            files.append(read_file(content, where, problems))
    return name, always, [file for file in files if file]


def read_table(path, problems):
    """The chapters' groups, and {spoken line: ms}."""
    root = chunks(path.read_bytes(), "the file", problems)
    if not root or root[0][0] != TABLE:
        raise SystemExit(f"{path}: not a sound table")
    chapters, lines = [], {}
    for identity, data in chunks(root[0][1], "the table", problems):
        if identity == LINES:
            lines.update(struct.iter_unpack("<ii", data[:len(data) // 8 * 8]))
        elif identity == CHAPTER and len(chapters) == len(CHAPTERS):
            problems.append(f"there are more than {len(CHAPTERS)} chapters: the rest is left out, nothing plays them")
            break
        elif identity == CHAPTER:
            name = CHAPTERS[len(chapters)]
            groups = [content for part, content in chunks(data, name, problems) if part == GROUP]
            chapters.append([read_group(content, f"{name}.{number}", problems) for number, content in enumerate(groups[:GROUPS])])
    for line, length in list(lines.items()):
        if not 0 <= line < 1000000000 or not 0 <= length <= 3600000:
            problems.append(f"the spoken line {line} takes {length} ms: left out")
            del lines[line]
    return chapters + [[] for _ in range(len(CHAPTERS) - len(chapters))], lines


def list_text(numbers):
    return numbers[0] if len(set(numbers)) == 1 else f"[{', '.join(numbers)}]"


def group_values(group, encoding):
    """All of a group as TOML."""
    name, always, files = group
    values = {"name": note_text(name or b"?", encoding), "files": json.dumps([file["file"] for file in files])}
    if files:
        values |= {key: list_text([file[key] for file in files]) for key in NUMBERS}
    return values | {"always_audible": "true" if always else "false"}


def same_name(name, other):
    """As the game sees it: without the characters that are not plain."""
    return bytes(c for c in name if c < 0x80) == bytes(c for c in other if c < 0x80)


def changes(group, old, encoding):
    """What makes `group` of `old`, None for a new one."""
    name, always, files = group
    values = group_values(group, encoding)
    if old is None or not same_name(name, old[0]):
        old = (None, False, [])                         # (nothing of another sound stays)
    elif name == old[0]:
        del values["name"]
    if always == old[1]:
        del values["always_audible"]
    if [file["file"] for file in files] == [file["file"] for file in old[2]]:
        del values["files"]
    for key, (_, _, start) in NUMBERS.items():
        # (Files in the place of others keep the numbers of those.)
        kept = [old[2][min(i, len(old[2]) - 1)][key] if old[2] else start for i in range(len(files))]
        if [file[key] for file in files] == kept:
            values.pop(key, None)
    return values


def sections_of(chapters, lines, base, encoding, problems):
    sections = {}
    for name, groups, old in zip(CHAPTERS, chapters, base[0] if base else chapters):
        for number, group in enumerate(groups):
            values = group_values(group, encoding) if not base else changes(group, old[number] if number < len(old) else None, encoding)
            if values:
                sections[(name, str(number))] = values
        if len(old) > len(groups):
            problems.append(f"{name} has {len(groups)} sounds, the other table {len(old)}: a file can only make the rest silent")
            sections |= {(name, str(number)): {"files": "[]"} for number in range(len(groups), len(old)) if old[number][2]}
    old = base[1] if base else {}
    # (A line that has none takes the game 2 seconds, as one of 0.)
    lengths = {str(line): str(lines.get(line, 0)) for line in sorted(lines.keys() | old.keys()) if lines.get(line, 0) != old.get(line)}
    return sections | ({("speech_lengths",): lengths} if lengths else {})


def main():
    args = arguments("IngameSounds.def", "sounds")
    problems = []
    chapters, lines = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else None
    sections = sections_of(chapters, lines, base, args.encoding, problems)
    return save(args, "convert_sounds.py", "sounds", sections, problems, sum(path != ("speech_lengths",) for path in sections))


if __name__ == "__main__":
    sys.exit(main())

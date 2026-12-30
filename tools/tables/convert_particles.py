"""Translate the game's particle effects, Tables\\effects.def, into OpenHD2's particles.toml (docs/Data_Tables.md).

    python convert_particles.py effects.def particles.toml                    every effect
    python convert_particles.py effects.def particles.toml --base stock.def   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, chunks, note_text, read_fields, record_sections, save

# As particle_table.cpp's.
EFFECTS, EFFECT, LOOK, NAME, TEXTURE, KIND, RANGE, BLEND = 1000, 0x3F2, 100, 0x65, 0x66, 0x67, 0x68, 0x69
KIND_PARAMS, KIND_NAME, FRAMES, PHASE, FLAGS = 0xC8, 0xC9, 0xCA, 0xCB, 0xCC
PHASE_PARAMS, PHASE_NAME, PHASE_UNKNOWN = 0x12C, 0x12D, 0x12E
BLENDS = ("opaque", "normal", "add", "custom")
MANY, LONG, WIDE, TURNS = 100000, 3600000, 10000, 36000
ZERO = "[0.0, 0.0, 0.0]"

KIND_FIELDS = [
    ("burst", "i", 0, MANY, "0"), ("burst_more", "i", 0, MANY, "0"), ("rate", "i", 0, MANY, "0"), ("unknown_30", "i", -MANY, MANY, "0"),
    ("fade_start", "i", 0, LONG, "0"), ("fade_rate", "i", 0, MANY, "0"), ("repeat", "i", -1, MANY, "0"), ("delay", "i", 0, LONG, "0"),
    ("position", "3f", -WIDE, WIDE, ZERO), ("position_spread", "3f", -WIDE, WIDE, ZERO), ("size", "f", -WIDE, WIDE, "1.0"),
    ("size_spread", "f", -WIDE, WIDE, "0.0"), ("speed", "f", -WIDE, WIDE, "1.0"), ("speed_spread", "f", -WIDE, WIDE, "0.0"),
    ("opacity", "f", 0, 1, "1.0"), ("opacity_spread", "f", -1, 1, "0.0"), ("angle", "d", -TURNS, TURNS, "0.0"),
    ("angle_spread", "d", -TURNS, TURNS, "0.0"),
]
PHASE_FIELDS = [
    ("direction", "3f", -WIDE, WIDE, ZERO), ("direction_spread", "3f", -WIDE, WIDE, ZERO), ("duration", "i", 0, LONG, "1000"),
    ("duration_spread", "i", 0, LONG, "0"), ("gravity", "f", -WIDE, WIDE, "0.0"), ("spin", "d", -TURNS, TURNS, "0.0"),
    ("spin_spread", "d", -TURNS, TURNS, "0.0"), ("end_size", "f", -WIDE, WIDE, "1.0"), ("end_size_spread", "f", -WIDE, WIDE, "0.0"),
    ("color", "3f", 0, 1, "[0.5, 0.5, 0.5]"), ("color_spread", "3f", -1, 1, ZERO), ("end_opacity", "f", 0, 1, "0.0"),
    ("end_opacity_spread", "f", -1, 1, "0.0"), ("acceleration", "f", -WIDE, WIDE, "0.0"), ("acceleration_spread", "f", -WIDE, WIDE, "0.0"),
]
UNKNOWN_FIELDS = [("unknown_70", "f", -MANY, MANY, "1.0"), ("unknown_74", "f", -MANY, MANY, "0.0")]


def file_text(data, where, problems):
    """A file's name as TOML."""
    name = data.split(b"\0")[0]
    if len(name) > 63 or not all(0x20 <= c < 0x7F for c in name):
        problems.append(f"{where}: a file's name has more than 63 characters or other than plain ones: left out")
        return '""'
    return json.dumps(name.decode("ascii"))


def read_phase(data, where, encoding, problems):
    parts = dict(chunks(data, where, problems))
    values = {}
    if name := parts.get(PHASE_NAME, b"").split(b"\0")[0]:
        values["name"] = note_text(name, encoding)
    values |= read_fields(parts.get(PHASE_PARAMS, b""), PHASE_FIELDS, where, problems)
    return values | read_fields(parts.get(PHASE_UNKNOWN, b""), UNKNOWN_FIELDS, where, problems)


def read_kind(data, where, encoding, problems):
    found = chunks(data, where, problems)
    parts = dict(found)
    values = {}
    if name := parts.get(KIND_NAME, b"").split(b"\0")[0]:
        values["name"] = note_text(name, encoding)
    values["world_space"] = "true" if parts.get(FLAGS, b"\0")[:1] not in (b"", b"\0") else "false"
    values |= read_fields(parts.get(KIND_PARAMS, b""), KIND_FIELDS, where, problems)
    pictures = parts.get(FRAMES, b"")
    loop, time, count = struct.unpack_from("<3i", pictures) if len(pictures) >= 12 else (0, 100, 0)
    frames = [read_fields(pictures[12 + 16 * i:28 + 16 * i], [(str(n), "f", -100, 100, "0.0") for n in range(4)], f"{where}.frames", problems)
              for i in range(max(0, min(count, (len(pictures) - 12) // 16)))]
    if frames:
        values["frames"] = f"[{', '.join(f'[{chr(44).join(frame.values())}]'.replace(',', ', ') for frame in frames)}]"
    values["loop_frame"] = str(min(max(loop, 0), max(len(frames) - 1, 0)))
    values["frame_time"] = str(min(max(time, 1), LONG))
    if frames and (int(values["loop_frame"]), int(values["frame_time"])) != (loop, time):
        problems.append(f"{where}: loop_frame {loop} or frame_time {time} cannot be")
    phases = [content for identity, content in found if identity == PHASE]
    values["phases"] = {str(i): read_phase(content, f"{where}.phases.{i}", encoding, problems) for i, content in enumerate(phases)}
    return values


def read_effect(data, where, encoding, problems):
    found = chunks(data, where, problems)
    parts = dict(found)
    lit, blend = struct.unpack_from("<Bi", parts[LOOK]) if len(parts.get(LOOK, b"")) >= 5 else (0, 1)
    if not 0 <= blend < len(BLENDS):
        problems.append(f"{where}: its way to blend, {blend}, is not known: normal in its place")
        blend = 1
    values = {
        "name": note_text(parts.get(NAME, b"").split(b"\0")[0] or b"?", encoding),
        "texture": file_text(parts.get(TEXTURE, b""), f"{where}.texture", problems),
        "lit": "true" if lit else "false",
        "blend": json.dumps(BLENDS[blend]),
    }
    values |= read_fields(parts.get(BLEND, b""), [("source_blend", "i", 1, 13, "5"), ("target_blend", "i", 1, 13, "6")], where, problems)
    values |= read_fields(parts.get(RANGE, b""), [("range", "f", 0, WIDE, "20.0"), ("unknown_1c", "f", -MANY, MANY, "50.0")], where, problems)
    kinds = [content for identity, content in found if identity == KIND]
    values["kinds"] = {str(i): read_kind(content, f"{where}.kinds.{i}", encoding, problems) for i, content in enumerate(kinds)}
    return values


def read_table(path, encoding, problems):
    root = chunks(path.read_bytes(), "the file", problems)
    if not root or root[0][0] != EFFECTS:
        raise SystemExit(f"{path}: not a table of effects")
    effects = [content for identity, content in chunks(root[0][1], "the table", problems) if identity == EFFECT]
    return {number: read_effect(content, f"effects.{number}", encoding, problems) for number, content in enumerate(effects)}


def main():
    args = arguments("effects.def", "particles")
    problems = []
    effects = read_table(args.table, args.encoding, problems)
    base = read_table(args.base, args.encoding, []) if args.base else None
    gone = {"kinds": {"present": "false"}, "phases": {"present": "false"}}
    return save(args, "convert_particles.py", "effects", record_sections("effects", effects, base, problems, "name", gone), problems)


if __name__ == "__main__":
    sys.exit(main())

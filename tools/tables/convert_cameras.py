"""Translate the camera table of the original game, Tables\\gamecam.set, into the views of OpenHD2's cameras.toml
(docs/Data_Tables.md).

    python convert_cameras.py gamecam.set cameras.toml                    every value of every view
    python convert_cameras.py gamecam.set cameras.toml --base stock.set   only what is different from another table

The first is the whole file in the new format; the second is what a mod changes. Both are read back and compared with the
table before anything is written.

The original game's table is in its archives: this reads unpacked files. What it writes from one is the game's data and does
not belong into this repository.

Python 3.11 or later.
"""
import math
import struct
import sys

from tables_common import arguments, chunks, number_text, save

VERSION = 2
VIEWS = 11
RECORD = 0x20
# S_CameraSettings (src/game/camera_module.h), with the keys of CameraViewFields (src/game/game_tables.cpp).
KEYS = ("distance", "unknown_04", "unknown_08", "radius", "flags", "max_pitch", "min_pitch", "speed")


def read_table(path, problems):
    """The views in their order: {key: the value as TOML}."""
    found = chunks(path.read_bytes(), "the file", problems)
    if len(found) < 2 or found[0][1][:4] != struct.pack("<I", VERSION):
        raise SystemExit(f"{path}: not a gamecam.set of version {VERSION}, the only one the game reads")
    data = found[1][1]
    if len(data) != VIEWS * RECORD:
        problems.append(f"the table has {len(data) / RECORD:g} views and not {VIEWS}: the game takes the whole ones, up to {VIEWS}")
    views = []
    for number in range(min(len(data) // RECORD, VIEWS)):
        view = {}
        for place, key in enumerate(KEYS):
            value = data[number * RECORD + place * 4:][:4]
            if key == "flags":
                view[key] = str(struct.unpack("<I", value)[0])
            elif math.isfinite(struct.unpack("<f", value)[0]):
                view[key] = number_text(value)
            else:
                problems.append(f"views.{number}.{key} is not a number: left out")
        views.append(view)
    return views


def main():
    args = arguments("gamecam.set", "cameras", has_names=False)
    problems = []
    views = read_table(args.table, problems)
    base = read_table(args.base, []) if args.base else []
    if len(views) < len(base):
        problems.append(f"the table has {len(views)} views, the other {len(base)}: a file cannot take any away")
    sections = {}
    for number, view in enumerate(views):
        old = base[number] if number < len(base) else {}
        changed = {key: text for key, text in view.items() if old.get(key) != text}
        if changed:
            sections[("views", str(number))] = changed
    return save(args, "convert_cameras.py", "views", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

"""Translate a mod's table of the planes that soldiers call, Tables\\airsupport.tbl, into OpenHD2's fire_support.toml
(docs/Data_Tables.md). The original game reads this table but does not have one.

    python convert_air_support.py airsupport.tbl fire_support.toml                    every value of every kind
    python convert_air_support.py airsupport.tbl fire_support.toml --base other.tbl   only what is different from another table

What is written is read back and compared with the table first. It is the mod's data and does not belong into this
repository.

Python 3.11 or later.
"""
import math
import struct
import sys
import tomllib
from pathlib import Path

from tables_common import arguments, chunks, note_text, number_text, save

DEFAULTS_FILE = Path(__file__).resolve().parents[2] / "data/tables/fire_support.toml"

KINDS = 16
MODEL = 1000                                            # it starts a kind
# The chunks of a kind's values, with the keys of PlanesFields (src/game/game_tables.cpp).
KEYS = {MODEL: "model", 2000: "speed", 3000: "sound", 4000: "bombs", 5000: "range", 6000: "damage"}
WHOLE = ("sound", "bombs")


def value_text(key, data, encoding):
    """The value as TOML, None for one that the file cannot have."""
    if key == "model":
        return note_text(data.split(b"\0")[0], encoding)
    if len(data) < 4:
        return None
    if key in WHOLE:
        return str(struct.unpack_from("<i", data)[0])
    return number_text(data[:4]) if math.isfinite(struct.unpack_from("<f", data)[0]) else None


def read_table(path, encoding, problems):
    """The kinds in their order: {key: the value as TOML}. As ReadAirSupport (src/game/game_tables.cpp) does it."""
    kinds = []
    for _, table in chunks(path.read_bytes(), "the file", problems)[:1]:
        for _, group in chunks(table, "the table", problems):
            for identity, data in chunks(group, "a kind", problems):
                key = KEYS.get(identity)
                if identity == MODEL:
                    kinds.append({})
                if key is None:
                    problems.append(f"a chunk {identity}, which the game does not read: left out")
                elif not kinds:
                    problems.append(f"a {key} before the first model: left out")
                else:
                    text = value_text(key, data, encoding)
                    if text is None:
                        problems.append(f"planes.{len(kinds) - 1}.{key} is not a number: left out")
                    else:
                        kinds[-1][key] = text
    if len(kinds) > KINDS:
        problems.append(f"there are more than {KINDS} kinds: the rest is left out, no team can have them")
    return kinds[:KINDS]


def main():
    args = arguments("airsupport.tbl", "fire_support")
    problems = []
    kinds = read_table(args.table, args.encoding, problems)
    if not kinds:
        raise SystemExit(f"{args.table}: no planes in it")
    if args.base:
        # A value that a table leaves out is the one of [planes.default].
        default = tomllib.loads(DEFAULTS_FILE.read_text(encoding="utf-8"))["planes"]["default"]
        default = {key: number_text(struct.pack("<f", value)) if key not in WHOLE else str(value)
                   for key, value in default.items()}
        base = read_table(args.base, args.encoding, [])
        if len(kinds) < len(base):
            problems.append(f"the table has {len(kinds)} kinds, the other {len(base)}: a file cannot take any away")
        base += [{}] * (len(kinds) - len(base))
        kinds = [{key: text for key, text in (default | kind).items() if (default | old).get(key) != text}
                 for kind, old in zip(kinds, base)]
    sections = {("planes", str(number)): kind for number, kind in enumerate(kinds) if kind}
    return save(args, "convert_air_support.py", "planes", sections, problems)


if __name__ == "__main__":
    sys.exit(main())

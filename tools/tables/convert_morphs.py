"""Translate the faces and hands of the soldiers' models, Tables\\morph.sav, into OpenHD2's morphs.toml (docs/Data_Tables.md).

    python convert_morphs.py morph.sav morphs.toml                    every state
    python convert_morphs.py morph.sav morphs.toml --base stock.sav   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import math
import struct
import sys

from tables_common import arguments, number_text, record_sections, save

# As morph_table.h's.
GROUPS, STATES, CHANNELS, TARGETS, WEIGHTS_SIZE, FLAGS_SIZE, FLAGS_AT = 5, 19, 8, 8, 0x108, 0x20, 0x0C
NAMES = ("face", "eyes", "channel_2", "grip_2", "grip", "channel_5", "channel_6", "channel_7")


def read_state(weights, flags):
    """The channels that the state sets; None for a state that is not there."""
    if struct.unpack_from("<i", weights, CHANNELS * TARGETS * 4)[0] != 1:
        return None
    values = {}
    for channel, name in enumerate(NAMES):
        if not flags[FLAGS_AT + channel]:
            continue
        parts = [weights[(channel * TARGETS + i) * 4:][:4] for i in range(TARGETS)]
        # (What the model has no shape for was never set.)
        right = [part if math.isfinite(value := struct.unpack("<f", part)[0]) and abs(value) <= 10 else bytes(4) for part in parts]
        while len(right) > 1 and right[-1] == bytes(4):
            right.pop()
        values[name] = f"[{', '.join(map(number_text, right))}]"
    return values


def read_table(path):
    data = path.read_bytes()
    if len(data) != GROUPS * STATES * (WEIGHTS_SIZE + FLAGS_SIZE):
        raise SystemExit(f"{path}: not a table of faces")
    flags = data[GROUPS * STATES * WEIGHTS_SIZE:]
    groups = {}
    for number in range(GROUPS * STATES):
        state = read_state(data[number * WEIGHTS_SIZE:(number + 1) * WEIGHTS_SIZE], flags[number * FLAGS_SIZE:(number + 1) * FLAGS_SIZE])
        if state is not None:
            groups.setdefault(number // STATES, {"states": {}})["states"][str(number % STATES)] = state
    return groups


def main():
    args = arguments("morph.sav", "morphs", has_names=False)
    problems = []
    groups = read_table(args.table)
    base = read_table(args.base) if args.base else None
    # (A channel that a state no longer sets.)
    for group, values in groups.items():
        for state, channels in values["states"].items():
            old = (base or {}).get(group, {"states": {}})["states"].get(state, {})
            channels |= {name: "false" for name in old if name not in channels}
    sections = record_sections("groups", groups, base, problems)
    return save(args, "convert_morphs.py", "states", sections, problems, len(sections))


if __name__ == "__main__":
    sys.exit(main())

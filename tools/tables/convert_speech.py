"""Translate what the soldiers say, Tables\\speech.set, into OpenHD2's speech.toml (docs/Data_Tables.md).

    python convert_speech.py speech.set speech.toml                    every set
    python convert_speech.py speech.set speech.toml --base stock.set   only what is different from another table

What is written is read back and compared with the table first. All of a table is the game's data, and what a mod changes the
mod's: neither belongs into this repository.

Python 3.11 or later.
"""
import json
import struct
import sys

from tables_common import arguments, chunks, note_text, record_sections, save

# As speech_table.cpp's.
SETS, NAME, SENTENCES, SENTENCE_COUNT, MOST_SAMPLES = 1000, 1, 2, 0x8A, 100


def read_set(data, where, encoding, problems):
    parts = dict(chunks(data, where, problems))
    sentences = {}
    for number, content in chunks(parts.get(SENTENCES, b""), where, problems):
        samples = [struct.unpack_from("<i", sample)[0] for _, sample in chunks(content, f"{where}.sentences.{number}", problems) if len(sample) >= 4]
        if number >= SENTENCE_COUNT or any(sample < 0 for sample in samples) or len(samples) > MOST_SAMPLES:
            problems.append(f"{where}: the sentence {number} cannot be: left out")
        elif samples:
            sentences[str(number)] = sentences.get(str(number), []) + samples
    name = note_text(parts.get(NAME, b"").split(b"\0")[0] or b"?", encoding)
    return {"name": name, "sentences": {number: json.dumps(samples) for number, samples in sentences.items()}}


def read_table(path, encoding, problems):
    root = chunks(path.read_bytes(), "the file", problems)
    if not root or root[0][0] != SETS:
        raise SystemExit(f"{path}: not a table of sentences")
    return {number: read_set(content, f"sets.{number}", encoding, problems)
            for number, (_, content) in enumerate(chunks(root[0][1], "the table", problems))}


def main():
    args = arguments("speech.set", "speech")
    problems = []
    sets = read_table(args.table, args.encoding, problems)
    base = read_table(args.base, args.encoding, []) if args.base else None
    return save(args, "convert_speech.py", "sets", record_sections("sets", sets, base, problems, "name", {"sentences": "[]"}), problems)


if __name__ == "__main__":
    sys.exit(main())

"""Check the port's own texts: data/texts/<language>.txt, which are built into both programs.

Each line is `<key>    "<text>"`, as in the game's text files, in UTF-8. This fails when
- a line is something else, a key is there twice or not in its place (they are in order);
- a key is outside 24000 to 24999, which the original game leaves free (but for the keys of EARLIER);
- a language does not have the same keys as English, or a text not as many %s;
- a character is not in the code page the game shows the language in, or not in the game's fonts;
- the game's code uses a key of that range that has no text.

Usage: python tools/checks/port_texts.py          (also in ctest)
       python tools/checks/port_texts.py --next   prints the next free key
"""
import argparse
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TEXTS = os.path.join(ROOT, "data", "texts")
FIRST, LAST = 24000, 24999
EARLIER = {2741}        # HEADGEAR, from before the range was chosen; the original has none there either
# The languages in Windows-1250, as src/game/port_texts.cpp has them; the others are in Windows-1252.
EASTERN = {"czech", "polish", "hungarian", "slovak"}
# What the game's fonts have not (it would show the plain ones).
TYPOGRAPHIC = re.compile("[\u2018-\u201A\u201C-\u201E\u2013\u2014\u2026\u00A0]")
LINE = re.compile(r'(\d+) {4}"(.*)"')


def read(path, problems):
    """A language's texts by key."""
    name = os.path.basename(path)
    page = "cp1250" if name[:-4] in EASTERN else "cp1252"
    with open(path, "rb") as f:
        data = f.read()
    texts, last = {}, -1
    if name != name.lower():
        problems.append("%s: the name has to be in small letters" % name)
    if data.startswith(b"\xEF\xBB\xBF"):
        problems.append("%s: a byte order mark" % name)
    try:
        lines = data.decode("utf-8").splitlines()
    except UnicodeDecodeError as e:
        problems.append("%s: not UTF-8 (%s)" % (name, e))
        return texts
    for number, line in enumerate(lines, 1):
        where = "%s, line %d: " % (name, number)
        found = LINE.fullmatch(line)
        if not found:
            problems.append(where + 'not <key>    "<text>"')
            continue
        key, text = int(found.group(1)), found.group(2)
        if key <= last:
            problems.append(where + "key %d is there twice or not in its place" % key)
        if not FIRST <= key <= LAST and key not in EARLIER:
            problems.append(where + "key %d is not one of the port's, %d to %d" % (key, FIRST, LAST))
        try:
            text.encode(page)
        except UnicodeEncodeError as e:
            problems.append(where + "%r is not in %s" % (text[e.start], page))
        if TYPOGRAPHIC.search(text):
            problems.append(where + "%a: write the plain character" % TYPOGRAPHIC.search(text).group())
        texts[key] = text
        last = max(last, key)
    return texts


def used_keys():
    """The keys of the port's range that stand in the game's code, each with a place."""
    keys = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) +
                       glob.glob(os.path.join(ROOT, "src", "**", "*.h"), recursive=True)):
        with open(path, encoding="latin-1") as f:
            for number, line in enumerate(f, 1):
                for key in re.findall(r"\b24\d{3}\b", line.split("//")[0]):
                    keys.setdefault(int(key), "%s:%d" % (os.path.relpath(path, ROOT).replace(os.sep, "/"), number))
    return keys


def main():
    parser = argparse.ArgumentParser(description="Check the port's own texts (data/texts).")
    parser.add_argument("--next", action="store_true", help="print the next free key")
    args = parser.parse_args()
    problems = []
    languages = {os.path.basename(p): read(p, problems) for p in sorted(glob.glob(os.path.join(TEXTS, "*.txt")))}
    english = languages.get("english.txt")
    if not english:
        sys.exit("port_texts: no texts in data/texts/english.txt")
    if args.next:
        print(max(max(texts, default=FIRST) for texts in languages.values()) + 1)
        return
    for name, texts in languages.items():
        for key in sorted(english.keys() - texts.keys()):
            problems.append("%s: %d is missing (%s)" % (name, key, english[key]))
        for key in sorted(texts.keys() - english.keys()):
            problems.append("%s: %d is not in english.txt" % (name, key))
        for key in sorted(texts.keys() & english.keys()):
            if texts[key].count("%s") != english[key].count("%s"):
                problems.append("%s: %d has not as many %%s as the English text" % (name, key))
    for key, place in sorted(used_keys().items()):
        if key not in english:
            problems.append("%s: text %d is in no file" % (place, key))
    if problems:
        sys.exit("\n".join(problems))
    print("port_texts: %d texts in %d languages" % (len(english), len(languages)))


if __name__ == "__main__":
    main()

"""Checks that a release's tag has the version of the code it is on (src/game/game_version.h) and is on the branch of its
build (src/game/compat_112.h). release.yml runs it.

Usage: python tools/build/check_tag.py TAG

v1.13 is 1.13.0. A tag that is no version (v2026-12-17-1.12, v0.0.0-test) only has to be on the right branch: the game's
update check (src/game/update_check.h) is never told of such a release.
"""
import os
import re
import sys

import downloads

GAME = os.path.join(downloads.ROOT, "src", "game")


def read(name):
    with open(os.path.join(GAME, name), encoding="utf-8") as fh:
        return fh.read()


def code_version():
    """Whether the code is the 1.12-compatible build's, and its version."""
    compat = re.search(r"^#define HD2_COMPAT_112 ([01])$", read("compat_112.h"), re.M).group(1) == "1"
    text = read("game_version.h")
    version = []
    for part in ("MAJOR", "MINOR", "PATCH"):
        one, yes, no = re.search(r"GAME_VERSION_%s = (?:(\d+)|HD2_COMPAT_112 \? (\d+) : (\d+));" % part, text).groups()
        version.append(int(one or (yes if compat else no)))
    return compat, tuple(version)


def problem(tag, compat, version):
    """What is wrong with the tag, or None."""
    if downloads.is_compat(tag) != compat:
        return "the tag is %s 1.12-compatible build's, the code is not" % ("the" if downloads.is_compat(tag) else "not the")
    tagged = downloads.version_of(tag)
    if tagged and tagged != version:
        return "the code is version %d.%d.%d (src/game/game_version.h)" % version
    return None


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    compat, version = code_version()
    wrong = problem(sys.argv[1], compat, version)
    if wrong:
        print("::error::Tag %s: %s." % (sys.argv[1], wrong))
        return 1
    print("check_tag: %s, on code of version %d.%d.%d" % ((sys.argv[1],) + version))
    return 0


if __name__ == "__main__":
    sys.exit(main())

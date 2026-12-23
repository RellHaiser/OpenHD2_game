"""Compares two runs of compiler_floats (compiler_floats.cpp), the same source built by two compilers.

Usage: python tools/tests/compare_compilers.py REFERENCE_FILE OTHER_FILE

Prints, for each arithmetic pattern, how many of its results differ, by how much, and the first ones. Exit code 1 when
any differ.
"""
import struct
import sys

ROUNDS, INPUTS, RESULTS = 200000, 20, 16


def ulps(a, b):
    key = lambda v: v if v < 0x80000000 else 0x80000000 - v         # noqa: E731
    return abs(key(a) - key(b))


def shown(v):
    return "%08x (%.9g, %d)" % (v, struct.unpack("<f", struct.pack("<I", v))[0], struct.unpack("<i", struct.pack("<I", v))[0])


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    a, b = (open(p, "rb").read() for p in sys.argv[1:])
    size = (INPUTS + RESULTS) * 4
    if len(a) != len(b) or len(a) % (24 + ROUNDS * size):
        sys.exit("the files are not two runs of the same test")
    failed = False
    for at in range(0, len(a), 24 + ROUNDS * size):
        name = a[at:at + 24].rstrip(b"\0").decode()
        start = at + 24
        differ, first = {}, {}
        if a[start:start + ROUNDS * size] != b[start:start + ROUNDS * size]:
            for r in range(ROUNDS):
                p = start + r * size
                if a[p:p + size] == b[p:p + size]:
                    continue
                x, y = (struct.unpack_from("<%dI" % (INPUTS + RESULTS), d, p) for d in (a, b))
                if x[:INPUTS] != y[:INPUTS]:
                    sys.exit("%s: the inputs differ: the test itself depends on the compiler" % name)
                for i in range(RESULTS):
                    if x[INPUTS + i] != y[INPUTS + i]:
                        count, most = differ.get(i, (0, 0))
                        differ[i] = (count + 1, max(most, ulps(x[INPUTS + i], y[INPUTS + i])))
                        first.setdefault(i, (r, x, y))
        print("%-18s %s" % (name, "the same (%d rounds)" % ROUNDS if not differ else "DIFFERS"))
        for i, (count, most) in sorted(differ.items()):
            r, x, y = first[i]
            print("    result %2d: %d of %d differ, by at most %d units; round %d: %s, %s" % (
                i, count, ROUNDS, most, r, shown(x[INPUTS + i]), shown(y[INPUTS + i])))
            print("        inputs %s" % " ".join("%.9g" % f for f in struct.unpack("<4f", struct.pack("<4I", *x[:4]))),
                  struct.unpack("<4i", struct.pack("<4I", *x[16:20])))
        failed |= bool(differ)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

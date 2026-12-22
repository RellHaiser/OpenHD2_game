"""Compares two builds of the same binaries section by section: does the CMake build make the scripts' code?

Usage: python tools/build/compare_builds.py FILE_A FILE_B [FILE_A FILE_B ...]

Compares the code and data of two PE or ELF files: every section that is loaded, by its bytes. Left out, because they
hold where and when a file was built: a PE's headers, debug directory and PDB path (blanked), and an ELF's build ID and
dynamic linking tables. Returns 1 when a section differs, and prints the first differences, with the function each is in
when the first file has a linker map (.map) beside it.

The length of a PDB's path moves what follows it in a PE. Link both builds with /PDBALTPATH:%_PDB% (the LINK environment
variable adds it to every link) to compare builds in different folders.
"""
import bisect
import os
import re
import struct
import sys

# ELF sections that name libraries or hash the file; the code and the data are the others that are loaded.
ELF_SKIP = {".note.gnu.build-id", ".dynstr", ".dynamic", ".interp", ".gnu.version_r"}


def pe_sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, optional_size = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    plus = struct.unpack_from("<H", data, optional)[0] == 0x20B
    directories = optional + (112 if plus else 96)
    sections = []
    for i in range(count):
        name, size, address, raw_size, raw = struct.unpack_from("<8sIIII", data, optional + optional_size + 40 * i)
        sections.append((name.rstrip(b"\0").decode(), address, min(size, raw_size), raw))
    data = bytearray(data)

    def offset(rva):
        return next((raw + rva - address for _, address, size, raw in sections if address <= rva < address + size), None)

    # The debug directory (IMAGE_DIRECTORY_ENTRY_DEBUG, 6) and what it points to; the export table's time (0).
    rva, size = struct.unpack_from("<II", data, directories + 8 * 6)
    if rva:
        start = offset(rva)
        for entry in range(start, start + size, 28):
            length, _, pointer = struct.unpack_from("<III", data, entry + 16)
            data[pointer:pointer + length] = bytes(length)
        data[start:start + size] = bytes(size)
    rva = struct.unpack_from("<I", data, directories)[0]
    if rva:
        data[offset(rva) + 4:offset(rva) + 8] = bytes(4)
    header = {"subsystem": struct.unpack_from("<H", data, optional + 68)[0],
              "subsystem version": struct.unpack_from("<HH", data, optional + 48),
              "DLL characteristics": struct.unpack_from("<H", data, optional + 70)[0],
              "characteristics": struct.unpack_from("<H", data, pe + 22)[0],
              "stack": struct.unpack_from("<Q" if plus else "<I", data, optional + 72)[0]}
    return header, {name: (address, bytes(data[raw:raw + size])) for name, address, size, raw in sections}


def elf_sections(data):
    if data[4] != 2:
        sys.exit("compare_builds: 64-bit ELF files only")
    offset, = struct.unpack_from("<Q", data, 0x28)
    size, count, names = struct.unpack_from("<HHH", data, 0x3A)
    headers = [struct.unpack_from("<IIQQQQIIQQ", data, offset + i * size) for i in range(count)]
    table = headers[names][4]
    out = {}
    for name, kind, flags, address, start, length, *_ in headers:
        text = data[table + name:data.index(b"\0", table + name)].decode()
        if flags & 2 and kind != 8 and text not in ELF_SKIP:           # SHF_ALLOC, not SHT_NOBITS
            out[text] = (address, data[start:start + length])
    return {}, out


def load(path):
    data = open(path, "rb").read()
    return pe_sections(data) if data[:2] == b"MZ" else elf_sections(data)


def load_map(path):
    """The symbols of a linker map: their addresses from the image's base, sorted, and their names."""
    path = os.path.splitext(path)[0] + ".map"
    if not os.path.exists(path):
        return [], []
    text = open(path, errors="replace").read()
    base = int(re.search(r"Preferred load address is ([0-9a-fA-F]+)", text).group(1), 16)
    symbols = sorted((int(address, 16) - base, name) for name, address in
                     re.findall(r"^ [0-9a-f]{4}:[0-9a-f]{8} +(\S+) +([0-9a-f]{8,16}) ", text, re.M))
    return [address for address, _ in symbols], [name for _, name in symbols]


def show_differences(x, y, address, symbols, limit=6):
    """Prints the first `limit` runs of differing bytes (those less than 4 bytes apart are one run)."""
    runs = []
    for i, (p, q) in enumerate(zip(x, y)):
        if p != q:
            if runs and i - runs[-1][1] < 4:
                runs[-1][1] = i
            else:
                runs.append([i, i])
    for start, end in runs[:limit]:
        end = min(end, start + 15)
        at = bisect.bisect_right(symbols[0], address + start) - 1
        print("      0x%x: %s | %s  %s" % (address + start, x[start:end + 1].hex(), y[start:end + 1].hex(),
                                          symbols[1][at] if at >= 0 else ""))
    if len(runs) > limit:
        print("      and %d more" % (len(runs) - limit))


def compare(a, b):
    (header_a, sections_a), (header_b, sections_b) = load(a), load(b)
    print("%s\n%s" % (a, b))
    symbols = load_map(a)
    same = True
    for key in header_a:
        if header_a[key] != header_b[key]:
            print("  %-24s DIFFERS: %s, %s" % (key, header_a[key], header_b[key]))
            same = False
    for name in sorted(sections_a.keys() | sections_b.keys()):
        address, x = sections_a.get(name, (0, None))
        y = sections_b.get(name, (0, None))[1]
        if x is None or y is None:
            print("  %-24s only in %s" % (name, "the first" if y is None else "the second"))
        elif x == y:
            print("  %-24s the same (%d bytes)" % (name, len(x)))
            continue
        else:
            differing = sum(p != q for p, q in zip(x, y))
            first = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), min(len(x), len(y)))
            print("  %-24s DIFFERS: %d and %d bytes, %d of them, first at 0x%x" % (name, len(x), len(y), differing, first))
            show_differences(x, y, address, symbols)
        same = False
    return same


def main():
    files = sys.argv[1:]
    if not files or len(files) % 2:
        sys.exit(__doc__)
    results = [compare(files[i], files[i + 1]) for i in range(0, len(files), 2)]
    print("the same" if all(results) else "NOT the same")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())

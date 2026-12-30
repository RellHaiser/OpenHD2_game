"""Tests of tools/dta_pack.py's spanned archives (ctest runs them; they need no build).

The 2 GB limit is lowered, and what was packed is read back by the small reader below: it checks the checksums
rw_data checks, and takes stored blocks only.
"""
import contextlib
import io
import os
import random
import struct
import sys
import tempfile
import threading
import unittest
from unittest import mock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
import dta_pack                                     # noqa: E402

LIMIT = 300_000
KEY = 0x9ABCDEF012345678


def read_archive(path, key=0):
    """{name: contents} of an ISD1 archive whose blocks are stored."""
    with open(path, "rb") as f:
        data = f.read()

    def plain(offset, size):
        return dta_pack.xor_key(data[offset:offset + size], key)

    count, table_offset, table_size, table_sum, header_sum = struct.unpack("<5I", plain(4, 20))
    assert data[:4] == b"ISD1" and table_offset + table_size == len(data) and table_size == count * 0x1C
    assert table_sum == dta_pack.checksum16(data[table_offset:])
    assert header_sum == dta_pack.checksum16(b"ISD1" + plain(4, 16) + bytes(4))
    table = plain(table_offset, table_size)
    files = {}
    hashes = []
    for i in range(count):
        name_hash, at, block, tail = struct.unpack_from("<III16s", table, i * 0x1C)
        hashes.append(name_hash)
        header = plain(at, 0x20)
        size, blocks, checksum, length, tables_sum = struct.unpack_from("<IIIHH", header, 0x10)
        assert checksum == dta_pack.checksum16(header[:0x18] + bytes(4) + header[0x1C:])
        length &= 0x7FFF
        name = plain(at + 0x20, length)
        sizes = data[at + 0x20 + length:][:4 * blocks]
        types = data[at + 0x20 + length + 4 * blocks:][:blocks]
        assert tables_sum == dta_pack.checksum16(types, dta_pack.checksum16(sizes, dta_pack.checksum16(name)))
        assert dta_pack.xor_key(types, key) == bytes(blocks), "a stored block"
        assert name_hash == length << 16 | sum(name.upper()) and tail.rstrip(b"\0") == name.upper()[-16:]
        contents = b""
        for entry in struct.unpack(f"<{blocks}I", sizes):
            stored = data[block:block + (entry & 0xFFFF)]
            assert entry >> 16 == dta_pack.checksum16(stored)
            contents += dta_pack.xor_key(stored, key)
            block += len(stored)
        assert len(contents) == size
        files[name.decode("ascii").replace("\\", "/")] = contents
    assert hashes == sorted(hashes)
    return files


class SpanTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.source = os.path.join(folder.name, "source")
        self.out = os.path.join(folder.name, "out")
        os.makedirs(self.source)
        os.makedirs(self.out)
        self.output = os.path.join(self.out, "Mod.dta")
        self.random = random.Random(1)
        limit = mock.patch.object(dta_pack, "MAX_ARCHIVE_SIZE", LIMIT)
        limit.start()
        self.addCleanup(limit.stop)

    def noise(self, size):
        return self.random.randbytes(size)

    def write(self, files):
        for name, data in files.items():
            path = os.path.join(self.source, *name.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(data)
        return files

    def pack(self, key=0, output=None, **options):
        output = output or self.output
        files = dta_pack.collect_files(self.source, dta_pack.output_files(output, key == 0))
        return dta_pack.pack_files(files, output, key, "none", 1, **options)

    def check(self, files, parts):
        """Out/ holds `parts` and nothing else, each within the limit, and `files` once in all."""
        self.assertEqual(sorted(os.listdir(self.out)), sorted(parts))
        found = {}
        for part in parts:
            path = os.path.join(self.out, part)
            self.assertLessEqual(os.path.getsize(path), LIMIT)
            contents = read_archive(path)
            self.assertTrue(contents)
            self.assertFalse(found.keys() & contents.keys())
            found.update(contents)
        self.assertEqual(found, files)

    def test_one_archive_keeps_its_name(self):
        files = self.write({"a.bin": self.noise(100_000), "Sub/b.bin": self.noise(1000), "empty": b""})
        result = self.pack()
        self.assertEqual(result["archives"], [self.output])
        self.check(files, ["Mod.dta"])

    def test_hidden_names_are_left_out(self):
        files = {"Models/a.4ds": b"a", "mod.toml": b""}
        with_hidden = dict(files, **{".git/config": b"no", "Models/.svn/b": b"no", ".gitignore": b"no"})
        self.write(with_hidden)
        self.pack()
        self.check(files, ["Mod.dta"])

    def test_spans(self):
        files = self.write({f"Dir{i % 3}/{i:02}.bin": self.noise(40_000 + 977 * i) for i in range(20)})
        result = self.pack()
        parts = [f"Mod_{i}.dta" for i in range(len(result["archives"]))]
        self.assertGreater(len(parts), 3)
        self.assertEqual(result["archives"], [os.path.join(self.out, p) for p in parts])
        self.assertEqual(result["archive_size"], sum(map(os.path.getsize, result["archives"])))
        self.check(files, parts)

    def test_a_file_begun_in_a_full_archive_is_moved(self):
        # With 1-block jobs, b's first blocks are in the first archive when it gets full.
        files = self.write({"a.bin": self.noise(150_000), "b.bin": self.noise(200_000), "c.bin": self.noise(500)})
        with mock.patch.object(dta_pack, "CHUNK_BLOCKS", 1):
            self.pack()
        self.check(files, ["Mod_0.dta", "Mod_1.dta"])
        self.assertEqual(list(read_archive(os.path.join(self.out, "Mod_0.dta"))), ["a.bin"])

    def test_the_limit_counts_everything(self):
        # The size of the whole archive, its table and duplicates included, decides: not one byte earlier or later.
        same = self.noise(70_000)
        files = self.write({"a.bin": same, "b.bin": self.noise(60_000), "copy1.bin": same, "copy2.bin": same})
        size = self.pack()["archive_size"]
        with mock.patch.object(dta_pack, "MAX_ARCHIVE_SIZE", size):
            self.assertEqual(self.pack()["archives"], [self.output])
        self.check(files, ["Mod.dta"])
        os.remove(self.output)
        with mock.patch.object(dta_pack, "MAX_ARCHIVE_SIZE", size - 1):
            self.assertEqual(len(self.pack()["archives"]), 2)
        self.check(files, ["Mod_0.dta", "Mod_1.dta"])

    def test_duplicates_are_with_their_original(self):
        same = self.noise(100_000)
        files = {f"{i}.bin": self.noise(90_000) for i in range(8)}
        files.update({"0a.bin": same, "9z.bin": same, "Sub/copy.bin": same})
        self.write(files)
        result = self.pack()
        self.assertEqual(result["duplicates"], 2)
        self.check(files, [f"Mod_{i}.dta" for i in range(len(result["archives"]))])
        for path in result["archives"]:
            self.assertIn(len({"0a.bin", "9z.bin", "Sub/copy.bin"} & read_archive(path).keys()), (0, 3))

    def test_a_file_too_large_for_an_archive(self):
        self.write({"a.bin": self.noise(1000), "big.bin": self.noise(LIMIT), "c.bin": self.noise(1000)})
        with self.assertRaisesRegex(dta_pack.PackError, "big.bin would need"):
            self.pack()
        self.assertEqual(os.listdir(self.out), [])

    def test_encrypted_and_no_span_stop(self):
        files = self.write({f"{i}.bin": self.noise(90_000) for i in range(5)})
        for options in ({"key": KEY}, {"span": False}):
            with self.assertRaisesRegex(dta_pack.PackError, "larger than 2 GB"):
                self.pack(**options)
            self.assertEqual(os.listdir(self.out), [])
        with mock.patch.object(dta_pack, "MAX_ARCHIVE_SIZE", 10 * LIMIT):
            self.pack(key=KEY)
        self.assertEqual(read_archive(self.output, KEY), files)

    def test_cancelling_leaves_nothing(self):
        self.write({f"{i}.bin": self.noise(90_000) for i in range(8)})
        cancel = threading.Event()

        def progress(done, _total, _name):
            if done > LIMIT * 1.5:
                cancel.set()

        with self.assertRaises(dta_pack.PackCancelled):
            self.pack(progress=progress, cancel=cancel)
        self.assertEqual(os.listdir(self.out), [])

    def test_leftovers_are_named_and_kept(self):
        self.write({f"{i}.bin": self.noise(90_000) for i in range(8)})
        for name in ("Mod.dta", "mod_7.dta", "Mod_07.dta", "Mod_x.dta", "Mod_1.txt", "Other_1.dta"):
            with open(os.path.join(self.out, name), "wb") as f:
                f.write(b"old")
        result = self.pack()
        self.assertEqual([os.path.basename(p) for p in result["leftovers"]], ["Mod.dta", "mod_7.dta"])
        for path in result["leftovers"]:
            with open(path, "rb") as f:
                self.assertEqual(f.read(), b"old")

    def test_packing_into_the_source_folder_again(self):
        files = self.write({f"{i}.bin": self.noise(90_000) for i in range(8)})
        output = os.path.join(self.source, "Mod.dta")
        first = self.pack(output=output)["archives"]
        self.assertGreater(len(first), 1)
        self.assertEqual(self.pack(output=output)["archives"], first)
        found = {}
        for path in first:
            found.update(read_archive(path))
        self.assertEqual(found, files)

    def test_command_line(self):
        files = self.write({f"{i}.bin": self.noise(90_000) for i in range(5)})
        arguments = [self.source, self.output, "--key", "blank", "--store", "--workers", "1"]
        with contextlib.redirect_stdout(io.StringIO()) as out, contextlib.redirect_stderr(io.StringIO()) as err:
            self.assertEqual(dta_pack.main(arguments + ["--no-span"]), 1)
            self.assertIn("larger than 2 GB", err.getvalue())
            self.assertEqual(dta_pack.main(arguments), 0)
        self.assertIn("into 2 archives", out.getvalue())
        self.check(files, ["Mod_0.dta", "Mod_1.dta"])


if __name__ == "__main__":
    unittest.main()

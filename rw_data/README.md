# rw_data.dll — source port

Clean C++17 rewrite of `rw_data.dll`, the data-file layer of Hidden & Dangerous 2: the
virtual file system over the `.dta` archives (lookup, decryption, LZSS / WAV block
decompression, and, as an addition, LZ4 blocks), plain file writing, file logs and FQL load recordings. It builds into a
drop-in replacement DLL: same 26 exports (`_dtaOpen@8`, … decorated `__stdcall` names,
same ordinals), plus `dtaModsMounted` (ordinal 27) for the [mod archives](#mods), `dtaFindFiles`
(ordinal 28), which lists the files in the mounted archives, and `dtaOpenCopy` (ordinal 29), which opens each of the files
of one name in turn. The archive object keeps the MSVC 6
virtual-table layout, so the game, `LS3DF.dll`, `LS3DRF.dll` and the dedicated server can use it unchanged.

The original is an MSVC 6 **debug** build of one source file
(`D:\hd2project\_src\rw_data\rw_data.cpp`); about 2/3 of its 317 functions are `std::vector`
instantiations, replaced here by the standard library. The statically linked debug C runtime
(0x10014e80 onwards) is not ported.

How every function works, the archive and FQL file formats and the algorithms are described
in [docs/rw_data_functions.md](docs/rw_data_functions.md).

## Off Windows

The same sources build on Linux, macOS and FreeBSD (`LS3D_POSIX`, from
`src/platform/win_types.h`): `src/dta_posix.cpp` implements the Win32 file functions the DLL
calls over POSIX file descriptors, and every name goes through `src/platform/ci_path.h`, which
accepts `\` and finds each part of a name whatever its case, as Windows does. The Windows build
does not use either. Off Windows the exports have no decoration and the compiler's own calling
conventions.

`tests/` holds `test_ci_path` (the path layer), `test_dta` (the library through its exports,
writing a log that must equal `tests/test_dta.expected`, written by the original DLL) and
`test_mods` (the port's additions: the [Mods folder](#mods) and LZ4 / LZ4 HC blocks; port only).
CMake builds them with the library, and `ctest` runs them:

```bash
cmake -G Ninja -S . -B build
```

```bash
cmake --build build
```

```bash
ctest --test-dir build --output-on-failure
```

## Mods

The DLL mounts every `.dta` archive and every [mod's folder](#folders) of the `Mods` folder next to the executable ahead of the
game's own archives, so a file in a mod replaces the game's copy. Nothing in the executable has
to change: the host's first `dtaCreate` mounts the mods before returning, and they are released
again with the host's last archive (a later `dtaCreate` mounts them again, reading the folder
afresh). Every program that uses the DLL gets the mods, the dedicated server included. The
environment variable `RW_DATA_MODS_DIR` names another folder. (`src/dta_mods.cpp`; the same
feature, `load_order.txt` and `mods.log` as the Rust port's `src/mods.rs`.)

Mod archives are not encrypted: OpenHD2's `hd2mod pack MyMod` makes them, or `dta_pack.py` with a blank key. Any compression works, LZ4 included.

```bash
python tools/dta_pack.py MyMod Mods/MyMod.dta --key blank --compression lz4hc
```

When two mods hold the same file, the archive mounted first wins. Archives are mounted in
alphabetical order (ignoring case), unless `Mods/load_order.txt` says otherwise:

```
# Comments start with '#'; blank lines are skipped.
prefer_archives = yes      # every archive is searched before loose files on disk (default: no)
HighestPriority.dta        # mounted first: wins over everything below
Second                     # ".dta" may be left out; names ignore case
+Textures.dta              # this archive is searched before loose files on disk
-Disabled.dta              # not mounted
```

Archives the file does not name are mounted after the named ones, in alphabetical order.

* `prefer_archives` is the global switch of `C_DtaArchive::SetPreferArchives`: with it every
  archive (the game's own too) is searched before loose files. Without it a loose file on disk
  overrides any archive, as in the original game. It is set back when the mods are released.
* `+` does the same for one mod archive only: `dtaOpen` searches the `+` archives, then the
  disk, then the other archives. (An explicit `archivesFirst` or `prefer_archives` still
  searches every archive first.)

**Profiles** are other such files, `Mods/profiles/<name>.txt`, used in the place of `load_order.txt`. Archives that a profile does not name are not
mounted. The environment variable `RW_DATA_MOD_PROFILE` names the profile, or else the first line of `Mods/profile.txt`. Without one, or with
`default`, it is `load_order.txt`; `vanilla` needs no file and mounts nothing. One that is not there is said in the log, and `load_order.txt` is used.

What was mounted, and every problem (a named archive that is missing, a file that is not an
archive, an archive packed with a key), is written to `Mods/mods.log`. The first mount of a
process rewrites it; later ones append. Errors while mounting mods go to that log, not the
host's error callback. Errors reading a mod archive later go to the callback, like those of
any other archive.

An archive packed with a key is detected by its ISD1 header checksum (and table checksum)
failing with the blank key; its header is checked before it is mounted, so a garbage table size
is never read. ISD0 archives have no checksums, so a keyed ISD0 mod may be mounted and read as
garbage. `dta_pack.py` writes ISD1.

### Folders

A folder in `Mods` is an unpacked archive: `Mods/MyMod/Models/w_colt.4ds` is the file `Models\w_colt.4ds`. It has its place in the order
like an archive, by the same name (`MyMod` or `MyMod.dta` in `load_order.txt`), and `+` and `-` work too.

* It is a mod's when it has a folder in it, or a `mod.toml`. Others are left alone, and `mods.log` says so.
* Its files are listed when it is mounted and opened where they are: a changed file counts at once, a new one with the next mount.
* What begins with `.` is left out. Names are looked up in any case, also off Windows.
* With `MyMod.dta` beside it the folder is used and not the archive.

### Notes for hosts

* `dtaModsMounted()` returns how many mod archives and folders are mounted now. A host that mounts mods
  itself (for use with the original DLL) can look the export up and skip its own mounting
  when it exists.
* `dtaListMods(callback, context)` gives every mod in the folder, those that are off too, in the order of the next start, with its `mod.toml`.
  `dtaSaveMods(files, enabled, count)` writes another order into `load_order.txt`: comments, settings, `+` and the names of mods that are not there stay.
  With a profile both are about its file; `vanilla` cannot be written.
  Neither changes what is mounted.
* `dtaReadFolders()` looks again which files the mounted mod folders have, for a host that reads files anew while it runs.
* `dtaOpen` gives one file, the first in the order above. `dtaOpenCopy(name, copy, &from)` gives the others too: copy 0 is
  `dtaOpen`'s, then the next, down to the game's own, and `from` says which archive it is from. With it a host can put
  together what several mods have in files of the same name, as OpenHD2 does with its data tables.
* The leak report of `dtaDumpMemoryLeaks` leaves the mod archives out: they belong to the DLL.
* A host that moves its own archive to position 0 with `SetPriority` puts it ahead of the mods.
* The folder is the executable's (`GetModuleFileName(NULL)`; `/proc/self/exe`, `sysctl` or
  `_NSGetExecutablePath` off Windows). The game, its dedicated server and `rw_data.dll` share
  one folder.

## Packing archives

`tools/dta_pack.py` (Python 3.9+, standard library only) packs a folder into an ISD1
archive that the original DLL and the port read: every file is stored under its path
relative to the folder (`Tables\items.sav`), LZSS-, LZ4- or LZ4 HC-compressed in 32 KB blocks on all CPU
cores, and encrypted with the key of one of the game's archives, a custom key or none. Files with
identical contents (same size, CRC-32 and then SHA-256) are stored once and share their blocks,
which the original DLL reads as well (`--no-dedup` turns this off).
`PatchX02.dta` and `PatchX03.dta` are mounted by the game before all its own archives but
are not part of the retail game, so they hold mods without replacing anything.

```bash
python tools/dta_pack.py
python tools/dta_pack.py MyMod PatchX02.dta --key PatchX02.dta
```

The first opens the window; the second packs from the command line (`--key` also takes
`blank` or `LOW:HIGH` in hex, `--compression lzss|lz4|lz4hc|none` picks the compression,
`--level 3..12` the LZ4 HC level (default 9), `--store` turns it off).

An archive cannot be larger than 2 GB. An unencrypted one that would be is spanned: `MyMod_0.dta`, `MyMod_1.dta`
and so on are written instead of `MyMod.dta`. Each is an archive of its own, holding whole files, and the `Mods`
folder mounts them all; `load_order.txt` needs a line for each. Only a single file that does not fit in 2 GB by
itself stops the packer. `--no-span` (or the window's checkbox) turns spanning off, and encrypted archives never
span: the game mounts those by their names and would not find the others. The packer names archives left over
from an earlier pack (`MyMod.dta` after it has become `MyMod_0.dta`, say) but does not delete them; do that, or
the game goes on loading their files.

LZ4 (block type 2, see section 4.6 of the docs) is designed for fast decoding but is an addition of
this port: the original `rw_data.dll` reads type 2 as stored data, so archives packed with
`--compression lz4` need the port's DLL. LZSS stays the default. `--compression lz4hc` writes
the same LZ4 blocks with the high-compression search of the reference's `lz4hc.c`: smaller
archives that pack slower but read just as fast, and need no further DLL support.

## Third-party code

The LZ4 decoder (`src/dta_lz4.cpp`) and `dta_pack.py`'s LZ4 and LZ4 HC compressors were written from the
library of the official [LZ4 repository](https://github.com/lz4/lz4), copyright 2011-2020 Yann Collet, under the
[BSD 2-Clause licence](../licenses/LZ4.txt). Whoever passes on `rw_data.dll` or `dta_pack.py` passes on that licence with it.

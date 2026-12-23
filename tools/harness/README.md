# Test harness

Suites that build parts of `src/` with a faked engine and check what they do. They need a compiler, but no game files
and no original executable. From the repository root:

```bash
python tools/harness/run_suites.py --portable
```

`--list` prints the suites. Name some to run only those, for example `run_suites.py "net.*"`. The header of
`run_suites.py` explains the other options, the statuses and the report.

- **Linux, macOS and FreeBSD:** `posix_bat.py` translates each suite's `.bat` and builds it as 64-bit with the host's
  `g++` (or `$CXX`: `CXX=clang++`, as CI does). They need an x86-64 processor.
  `.github/workflows/tests.yml` runs them for every pull request and push to `main`.
- **Windows:** the `.bat` files run as they are, with 32-bit MinGW. The compiler's path, `C:\nim-2.2.6\dist\mingw32\bin`, is
  written in `run_suites.py` and in each `.bat`. `crash.msvc` needs Visual Studio, whose path is in `run_suites.py`
  and `script_module/build_crash_msvc.bat`; `--portable` leaves it out.

`physics` also compares itself with the original executable when it is run on Windows with `HD2_ORIGINAL_EXE` naming
an unpacked copy.

The suites here are part of a larger set. The rest compare the port with the original executable or read the game's
data, and stayed in HD2_SabreSquadron's `_re/harness`, as did the mutation tests.

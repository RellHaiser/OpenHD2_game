"""Runs LS3DRF's differential tests, one line each; the full output goes to FOLDER/logs.

Usage: python ls3drf/tests/run_tests.py [FOLDER] [--only SUBSTR] [--ops N] [--seeds 1,2]

    FOLDER  where the tests were built (default build/windows-x86/ls3drf-tests; cmake --build --preset windows-x86
            --target ls3drf_tests).
    --ops N, --seeds 1,2  the random operations of each run (default 20000) and the seeds, a run for each (default 1).
The original DLLs come from %HD2_DIR%, or PATH.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(os.path.dirname(os.path.dirname(HERE)), "build", "windows-x86", "ls3drf-tests")

# Arguments of the tests that take no operation count and seed (after the original's path, "" = found
# by %HD2_DIR% or PATH). compare_math's count is the rounds; without it "--pc24" is read as 0 rounds.
RUN_ARGS = {"compare_math": ["{ops}", "--pc24"], "compare_dxerr8": [],
            # every model file and mission scene the game ships (not an operation count)
            "compare_load": ["0", "1", "1"]}


def run_tests(folder, only, ops, seeds):
    logs = os.path.join(folder, "logs")
    os.makedirs(logs, exist_ok=True)
    env = dict(os.environ)
    # The unpacked game files' names (research/ is local to the checkout that has it).
    unpacked = os.path.join(os.path.dirname(os.path.dirname(HERE)), "research", "out", "HD2_Unpacked")
    if not env.get("HD2_UNPACKED") and os.path.isdir(unpacked):
        env["HD2_UNPACKED"] = unpacked
    if env.get("HD2_DIR"):
        # The originals import rw_data.dll and others from the game folder.
        env["PATH"] = env["HD2_DIR"] + os.pathsep + env.get("PATH", "")
    ok = True
    for f in sorted(os.listdir(HERE)):
        name = f[:-4]
        if not f.endswith(".cpp") or (only and only not in f):
            continue
        exe = os.path.join(folder, name + ".exe")
        if not os.path.isfile(exe):
            print("run %s: not built" % name)
            ok = False
            continue
        runs = [[a.format(ops=ops) for a in RUN_ARGS[name]]] if name in RUN_ARGS else [[ops, s] for s in seeds]
        for args in runs:
            r = subprocess.run([exe, "", *args], capture_output=True, text=True, errors="replace", env=env)
            out = r.stdout + r.stderr
            with open(os.path.join(logs, "-".join([name, *args]) + ".txt"), "w", encoding="utf-8") as log:
                log.write(out)
            last = ([l for l in out.splitlines() if l.strip()] or ["(no output)"])[-1]
            print("run %s: %s%s" % (" ".join([name, *args]), last, "" if r.returncode == 0 else " (exit %d)" % r.returncode))
            ok &= r.returncode == 0
    return ok


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("folder", nargs="?", default=BUILD)
    ap.add_argument("--only", default="")
    ap.add_argument("--ops", default="20000")
    ap.add_argument("--seeds", default="1")
    args = ap.parse_args()
    return 0 if run_tests(os.path.abspath(args.folder), args.only, args.ops, args.seeds.split(",")) else 1


if __name__ == "__main__":
    sys.exit(main())

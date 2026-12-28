"""Builds and runs the harness suites: tests of the port's own code that need a compiler and no game files.

    python tools/harness/run_suites.py [--work DIR] [--list] [--portable] [--coverage] [NAME ...]

NAME: suite names or fnmatch patterns (default: all). --work: the logs and report (default %TEMP%\\hd2_suites).
--coverage: also measure the production sources' lines, functions and branches with gcov (MinGW
suites; crash.msvc is MSVC and not measured). Each build script runs from a temporary copy whose g++
line has `--coverage -dumpdir <notes>` added; every run writes its .gcda to its own folder through
GCOV_PREFIX; gcov reads each folder, and the counts of every source under src/ (not the tests' own files)
are added up per suite and over all suites: coverage/coverage.md, coverage/coverage.json.gz in the work folder.

Each suite ends in one status:
  pass                  built from the current sources, ran, and every check passed
  fail                  ran, and a check failed
  build-failed          the executable was not produced (it is deleted first: a stale one never runs)
  timeout               a run passed its time limit (killed)
  crashed               a run exited non-zero without a parsable result
  missing-prerequisite  a compiler is not there (named in the report)

The report (report.json, report.md in the work folder) records the source revision, uncommitted
changes, the compilers, and per suite: the status, the counts parsed from its output, the time, the
executable's hash and the log. Output is bounded (the tail of each run is kept) so a runaway test
cannot exhaust memory.

The manifest (SUITES below) is the inventory of the harnesses: build script, executable, how a result is
judged. Add an entry with every new build script; `--list` prints it.

On Linux, macOS and FreeBSD the same manifest runs natively (64-bit): each build script is translated by
posix_bat.py (its set/cd/g++/run lines; Windows libraries and link options dropped) and built with the
host's g++ (env CXX). The MSVC suite cannot run there and reports missing-prerequisite: --portable leaves
it out. The default --work there is $TEMP/hd2_suites (TEMP else the system's temporary folder plus
hd2_harness).

These are the self-contained suites of a larger set. The ones that compare the port with the original
executable or read the game's data stayed in HD2_SabreSquadron (_re/harness).
"""
import argparse
import datetime
import fnmatch
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
POSIX = os.name != "nt"
if POSIX:
    import signal
    import tempfile
    TEMP = os.environ.get("TEMP") or os.path.join(tempfile.gettempdir(), "hd2_harness")
    os.makedirs(TEMP, exist_ok=True)
    os.environ["TEMP"] = TEMP           # (the build scripts' %TEMP%, and the tests' own)
    MINGW = shutil.which(os.environ.get("CXX", "g++")) or "g++"
else:
    TEMP = os.environ.get("TEMP", os.environ.get("TMP", r"C:\Temp"))
    MINGW = r"C:\nim-2.2.6\dist\mingw32\bin\g++.exe"
VCVARS = r"T:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
TAIL = 256 * 1024


def suite(name, bat, exe, kind, needs=(), **kw):
    return dict(name=name, bat=bat, exe=exe, kind=kind, needs=list(needs), **kw)


def T(name, bat, exe, summary=r"(\d+) checks, (\d+) failures", needs=("mingw",), timeout=600, **kw):
    """A build script that builds and runs one test executable printing a summary line."""
    return suite(name, bat, exe, "selfrun", needs, summary=summary, timeout=timeout, **kw)


TMP = "%TEMP%"
SUITES = [
    T("net.replication", "net/build.bat", TMP + r"\net_test.exe", tree_copy="net/net_test.exe"),
    T("net.session", "net/build_session.bat", TMP + r"\netsession_test.exe", tree_copy="net/netsession_test.exe"),
    T("net.messages", "net/build_messages.bat", TMP + r"\netmessages_test.exe", tree_copy="net/netmessages_test.exe"),
    T("net.commands", "net/build_commands.bat", TMP + r"\netcommands_test.exe", tree_copy="net/netcommands_test.exe"),
    T("net.game", "net/build_game.bat", TMP + r"\netgame_test.exe", tree_copy="net/netgame_test.exe"),
    T("net.console", "net/build_console.bat", TMP + r"\console_test.exe", tree_copy="net/console_test.exe"),
    T("net.console_ds", "net/build_console_ds.bat", TMP + r"\console_ds_test.exe", tree_copy="net/console_ds_test.exe"),
    T("net.firewall", "net/build_firewall.bat", TMP + r"\firewall_test.exe", tree_copy="net/firewall_test.exe"),
    T("net.gamespy", "net/build_gamespy.bat", TMP + r"\gamespy_test.exe", tree_copy="net/gamespy_test.exe"),
    # (Forwarded object messages cleared by force, deleted once; net/fwd_test.cpp.)
    T("net.fwd", "net/build_fwd.bat", TMP + r"\fwd_test.exe", needs=("mingw",), summary=r"fwd: (\d+) checks, (\d+) failures"),
    T("script_module", "script_module/build.bat", TMP + r"\script_module_test.exe",
      tree_copy="script_module/script_module_test.exe"),
    T("controls", "script_module/build_controls.bat", TMP + r"\controls_test.exe",
      tree_copy="script_module/controls_test.exe"),
    T("crash", "script_module/build_crash.bat", TMP + r"\crash_test.exe"),
    T("crash.msvc", "script_module/build_crash_msvc.bat", TMP + r"\crash_msvc\crash_test.exe", needs=("msvc",)),
    T("crowd", "script_module/build_crowd.bat", TMP + r"\crowd_test.exe"),
    T("explosion", "script_module/build_explosion.bat", TMP + r"\explosion_test.exe"),
    T("formation", "script_module/build_formation.bat", TMP + r"\formation_test.exe"),
    T("protection", "script_module/build_protection.bat", TMP + r"\protection_test.exe",
      tree_copy="script_module/protection_test.exe"),
    T("quick_messages", "script_module/build_quick_messages.bat", TMP + r"\quick_messages_test.exe"),
    T("speech", "script_module/build_speech.bat", TMP + r"\speech_test.exe", tree_copy="script_module/speech_test.exe"),
    T("stains", "script_module/build_stains.bat", TMP + r"\stains_test.exe"),
    T("room_reverb", "room_reverb/build.bat", TMP + r"\room_reverb_test.exe"),
    T("shots", "shots/build.bat", TMP + r"\shots_test.exe"),
    T("weapon_sounds", "weapon_sounds/build.bat", TMP + r"\weapon_sounds_test.exe"),
    T("heavy_fire_support", "heavy_fire_support/build.bat", TMP + r"\heavy_fire_support_test.exe"),
    T("heavy_fire_support_112", "heavy_fire_support/build_112.bat", TMP + r"\heavy_fire_support_112_test.exe"),
    T("actors", "actors/build.bat", TMP + r"\actors_test.exe", needs=("mingw",)),
    T("knife_takedown", "knife_takedown/build.bat", TMP + r"\knife_takedown_test.exe"),
    T("carry_bodies", "carry_bodies/build.bat", TMP + r"\carry_bodies_test.exe"),
    T("coop_disguise", "coop_disguise/build.bat", TMP + r"\coop_disguise_test.exe"),
    T("compat_112", "compat_112/build.bat", TMP + r"\compat_112\compat_112_test.exe"),
    T("compat_112.game", "compat_112/build_game.bat", TMP + r"\compat_112_game\compat_112_game_test.exe"),
    T("compat_112.console", "compat_112/build_console.bat", TMP + r"\compat_112_console_test.exe"),
    T("compat_112.console_ds", "compat_112/build_console_ds.bat", TMP + r"\compat_112_console_ds_test.exe"),
    T("controller_messages", "controller_messages/build.bat", TMP + r"\controller_messages_test.exe"),
    T("climb_vehicles", "climb_vehicles/build.bat", TMP + r"\climb_vehicles_test.exe"),
    T("submarine", "actor_sync/build_submarine.bat", TMP + r"\submarine_test.exe"),
    T("melee_tracker_net", "actor_sync/build_melee_tracker_net.bat", TMP + r"\melee_tracker_net_test.exe"),
    T("train_net", "actor_sync/build_train_net.bat", TMP + r"\train_net_test.exe"),
    T("air_attack_net", "actor_sync/build_air_attack_net.bat", TMP + r"\air_attack_net_test.exe"),
    T("net_compass", "net_compass/build.bat", TMP + r"\net_compass_test.exe"),
    T("physics", "physics/build.bat", TMP + r"\physics_test.exe", needs=("mingw",)),
    T("prisoners", "prisoners/build.bat", TMP + r"\prisoners_test.exe"),
    suite("net_quantization", "net_quantization/build.bat", "net_quantization/quant_test.exe", "run",
          ["mingw"], args=[], summary=r"(\d+) cases, (\d+) failures", timeout=600),
]


# ---------------------------------------------------------------- helpers

def expand(path):
    path = path.replace("%TEMP%", TEMP)
    if POSIX:
        path = path.replace("\\", "/")
    return path if os.path.isabs(path) else os.path.join(HERE, path)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def run_bounded(cmd, log, cwd=None, timeout=600, env=None):
    """Runs cmd, writing the output's tail (TAIL bytes) to log. Returns (exit code or 'timeout', tail text)."""
    with open(log, "wb") as out:
        p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env,
                             creationflags=getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0),
                             start_new_session=POSIX)
        tail = bytearray()
        start = time.time()
        timed_out = False
        import threading

        def pump():
            for chunk in iter(lambda: p.stdout.read1(65536) if hasattr(p.stdout, "read1") else p.stdout.read(65536), b""):
                tail.extend(chunk)
                if len(tail) > TAIL:
                    del tail[:len(tail) - TAIL]

        t = threading.Thread(target=pump, daemon=True)
        t.start()
        while p.poll() is None:
            if time.time() - start > timeout:
                timed_out = True
                if POSIX:
                    try:
                        os.killpg(p.pid, signal.SIGKILL)
                    except OSError:
                        pass
                else:
                    subprocess.run(["taskkill", "/T", "/F", "/PID", str(p.pid)], capture_output=True)
                break
            time.sleep(0.2)
        p.wait()
        t.join(5)
        out.write(bytes(tail))
    text = bytes(tail).decode("latin-1")
    return ("timeout" if timed_out else p.returncode), text


def bat_cmd(bat, *args):
    if POSIX:
        return [sys.executable, os.path.join(HERE, "posix_bat.py"), expand(bat), *args]
    return ["cmd", "/d", "/c", "call", expand(bat), *args]


# ---------------------------------------------------------------- gcov

def covered(s):
    return "msvc" not in s["needs"]


def bat_for(s, ctx):
    """The build script to call: the suite's own, or with --coverage a copy beside it (its %~dp0 must
    stay the same) whose g++ line building the suite's executable has the coverage options."""
    bat = expand(s["bat"])
    cov = ctx and ctx.get("cov")
    if not cov or not covered(s):
        return bat
    if cov.get("bat"):
        return cov["bat"]
    text = open(bat, encoding="latin-1").read()
    joined = re.sub(r"\^[ \t]*\r?\n[ \t]*", " ", text)      # (continuation lines joined)
    exe = os.path.basename(s["exe"])
    lines, done = [], 0
    for line in joined.splitlines():
        m = re.match(r"(\s*)g\+\+ ", line)
        if m and exe in line:
            line = '%sg++ --coverage -dumpdir "%s\\\\" %s' % (m.group(1), cov["notes"], line[m.end():])
            done += 1
        lines.append(line)
    if not done:
        raise RuntimeError("no g++ line building %s in %s" % (exe, s["bat"]))
    path = os.path.join(os.path.dirname(bat), "zz_cov_%s.bat" % s["name"].replace(".", "_"))
    open(path, "w", encoding="latin-1", newline="\r\n").write("\n".join(lines) + "\n")
    cov["bat"] = path
    return path


def cov_env(ctx, tag):
    """With --coverage: the environment sending a run's .gcda files to its own folder."""
    cov = ctx and ctx.get("cov")
    if not cov or not cov.get("bat"):
        return None
    d = os.path.join(cov["dir"], "runs", tag)
    os.makedirs(d, exist_ok=True)
    notes = os.path.normpath(cov["notes"])
    strip = len([p for p in notes.split(os.sep) if p])
    return dict(os.environ, GCOV_PREFIX=d, GCOV_PREFIX_STRIP=str(strip))


def production_path(path, cwd):
    """A gcov source path as a repository path when it is a production source (src/), else None."""
    full = os.path.normcase(os.path.normpath(os.path.join(cwd, path)))
    src = os.path.normcase(os.path.join(ROOT, "src")) + os.sep
    if not full.startswith(src):
        return None
    return os.path.relpath(full, os.path.normcase(ROOT)).replace(os.sep, "/")


def gather_coverage(s, ctx):
    """gcov over every run folder of the suite; the production sources' counts added up:
    {file: {"lines": {n: count}, "functions": {name: [line, count, demangled]}, "branches": {"n:i": count}}}."""
    import gzip
    cov = ctx["cov"]
    notes = glob.glob(os.path.join(cov["notes"], "*.gcno"))
    runs = sorted(glob.glob(os.path.join(cov["dir"], "runs", "*")))
    cwd = os.path.dirname(expand(s["bat"]))
    gcov = (shutil.which("gcov") or "gcov") if POSIX else os.path.join(os.path.dirname(MINGW), "gcov.exe")
    total = {}
    for run in runs:
        for n in notes:
            shutil.copy2(n, run)
        subprocess.run([gcov, "--json-format", "-b", "-o", run] + [os.path.basename(n) for n in notes],
                       cwd=run, capture_output=True)
        for j in glob.glob(os.path.join(run, "*.gcov.json.gz")):
            for f in json.load(gzip.open(j))["files"]:
                rel = production_path(f["file"], cwd)
                if not rel:
                    continue
                t = total.setdefault(rel, {"lines": {}, "functions": {}, "branches": {}})
                for ln in f["lines"]:
                    no = str(ln["line_number"])
                    t["lines"][no] = t["lines"].get(no, 0) + ln["count"]
                    for i, b in enumerate(x for x in ln["branches"] if not x.get("throw")):
                        key = "%s:%d" % (no, i)
                        t["branches"][key] = t["branches"].get(key, 0) + b["count"]
                for fn in f["functions"]:
                    e = t["functions"].setdefault(fn["name"], [fn["start_line"], 0, fn.get("demangled_name", "")])
                    e[1] += fn["execution_count"]
    return total


def merge_coverage(into, part):
    for rel, t in part.items():
        m = into.setdefault(rel, {"lines": {}, "functions": {}, "branches": {}})
        for k in ("lines", "branches"):
            for key, c in t[k].items():
                m[k][key] = m[k].get(key, 0) + c
        for name, (line, c, dem) in t["functions"].items():
            e = m["functions"].setdefault(name, [line, 0, dem])
            e[1] += c


def coverage_counts(t):
    lines = t["lines"].values()
    fns = [c for _, c, _ in t["functions"].values()]
    br = t["branches"].values()
    return (sum(1 for c in lines if c), len(lines), sum(1 for c in fns if c), len(fns),
            sum(1 for c in br if c), len(br))


def write_coverage(ctx, ident, per_suite, merged):
    import gzip
    d = os.path.join(ctx["work"], "coverage")
    with gzip.open(os.path.join(d, "coverage.json.gz"), "wt") as f:
        json.dump(dict(identity=ident, suites={k: sorted(v) for k, v in per_suite.items()}, files=merged), f)

    def pct(a, b):
        return "%.1f" % (100.0 * a / b) if b else "-"

    tot = [0] * 6
    rows = []
    for rel in sorted(merged):
        c = coverage_counts(merged[rel])
        tot = [a + b for a, b in zip(tot, c)]
        rows.append("| %s | %d / %d | %d / %d | %d / %d (%s %%) |" % (rel, c[0], c[1], c[2], c[3], c[4], c[5],
                                                                      pct(c[4], c[5])))
    lines = ["# Harness coverage (gcov)", "",
             "- Revision: `%s`%s" % (ident["revision"], " plus %d uncommitted changes" % len(ident["uncommitted"])
                                      if ident["uncommitted"] else ""),
             "- Suites measured: %d (%s)" % (len(per_suite), ", ".join(sorted(per_suite))),
             "- Production sources: those under src/ that a measured suite compiles (its .gcno); the suites' own "
             "files and fakes are left out. Files no suite compiles are not in this table.",
             "- Branches: gcov's branch outcomes, exception edges left out; a header's inline code counts once per "
             "line however many objects include it.", "",
             "| | Lines | Functions | Branch outcomes taken |", "|---|---:|---:|---:|",
             "| **all %d files** | %d / %d (%s %%) | %d / %d (%s %%) | %d / %d (%s %%) |" % (
                 len(merged), tot[0], tot[1], pct(tot[0], tot[1]), tot[2], tot[3], pct(tot[2], tot[3]), tot[4],
                 tot[5], pct(tot[4], tot[5])), "",
             "| Source | Lines | Functions | Branch outcomes taken |", "|---|---:|---:|---:|"] + rows
    # The client's sources no measured suite compiles: outside the table above, not 0 % inside it.
    unmeasured = []
    for dp, dirs, fns in os.walk(os.path.join(ROOT, "src")):
        for f in fns:
            if f.endswith(".cpp"):
                rel = os.path.relpath(os.path.join(dp, f), ROOT).replace(os.sep, "/")
                if rel not in merged:
                    n = sum(1 for _ in open(os.path.join(dp, f), encoding="utf-8", errors="replace"))
                    unmeasured.append((rel, n))
    total_cpp = len(unmeasured) + sum(1 for r in merged if r.endswith(".cpp"))
    lines[4:4] = ["- Client .cpp files no suite compiles: %d of %d (%d source lines): listed at the end. The "
                  "percentages are of the measured files only." % (len(unmeasured), total_cpp,
                                                                  sum(n for _, n in unmeasured))]
    lines += ["", "## Client sources no suite compiles", "", "| Source | Source lines |", "|---|---:|"]
    lines += ["| %s | %d |" % u for u in sorted(unmeasured, key=lambda u: -u[1])]
    open(os.path.join(d, "coverage.md"), "w").write("\n".join(lines) + "\n")
    return tot


# ---------------------------------------------------------------- suites

def judge_summary(text, pattern, runs=1):
    """Every summary line must report 0 failures, and there must be `runs` of them."""
    found = [(int(a), int(b)) for a, b in re.findall(pattern, text, re.M)] if pattern.count("(") == 2 else \
        [(None, int(b)) for b in re.findall(pattern, text, re.M)]
    counts = dict(summaries=len(found), checks=sum(a or 0 for a, _ in found), failures=sum(b for _, b in found))
    if len(found) < runs:
        return None, counts
    return counts["failures"] == 0, counts


def run_selfrun(s, ctx, log):
    code, text = run_bounded(bat_cmd(bat_for(s, ctx)), log, cwd=os.path.dirname(expand(s["bat"])), timeout=s["timeout"],
                             env=cov_env(ctx, "run"))
    if not os.path.exists(expand(s["exe"])):
        return "build-failed", {}, code
    if code == "timeout":
        return "timeout", {}, code
    ok, counts = judge_summary(text, s["summary"], s.get("runs", 1))
    if ok is None:
        return "crashed", counts, code
    return ("pass" if ok and code == 0 else "fail"), counts, code


def build(s, log, ctx=None):
    code, _ = run_bounded(bat_cmd(bat_for(s, ctx)), log, cwd=os.path.dirname(expand(s["bat"])), timeout=1800)
    return code, os.path.exists(expand(s["exe"]))


def run_plain(s, ctx, log):
    code, built = build(s, log, ctx)
    if not built:
        return "build-failed", {}, code
    exe = expand(s["exe"])
    code, text = run_bounded([exe, *s["args"]], log + ".run.txt", cwd=os.path.dirname(exe), timeout=s["timeout"],
                             env=cov_env(ctx, "run"))
    if code == "timeout":
        return "timeout", {}, code
    ok, counts = judge_summary(text, s["summary"])
    if ok is None:
        return "crashed", counts, code
    return ("pass" if ok and code == 0 else "fail"), counts, code


RUNNERS = dict(selfrun=run_selfrun, run=run_plain)


# ---------------------------------------------------------------- main

def identity():
    def out(cmd, **kw):
        try:
            return subprocess.run(cmd, capture_output=True, text=True, **kw).stdout.strip()
        except OSError:
            return None

    gxx = out([MINGW, "--version"]) if os.path.exists(MINGW) else None
    if POSIX:
        u = os.uname()
        gxx = "%s (%s %s %s)" % ((gxx or "none").splitlines()[0], u.sysname, u.release, u.machine)
    return dict(
        date=datetime.datetime.now().isoformat(timespec="seconds"),
        revision=out(["git", "rev-parse", "HEAD"], cwd=ROOT),
        uncommitted=[l for l in (out(["git", "status", "--porcelain"], cwd=ROOT) or "").splitlines() if l],
        python=sys.version.split()[0],
        mingw=gxx.splitlines()[0] if gxx else None,
        msvc=VCVARS if os.path.exists(VCVARS) else None)


def missing(s):
    have = dict(mingw=os.path.exists(MINGW), msvc=not POSIX and os.path.exists(VCVARS))
    lost = [n for n in s["needs"] if not have.get(n, False)]
    return [n + " (Windows only)" if POSIX and n == "msvc" else n for n in lost]


def write_report(ctx, ident, results):
    with open(os.path.join(ctx["work"], "report.json"), "w") as f:
        json.dump(dict(identity=ident, suites=results), f, indent=1)
    by = {}
    for r in results:
        by[r["status"]] = by.get(r["status"], 0) + 1
    lines = ["# Harness report", "",
             "- Revision: `%s`%s" % (ident["revision"],
                                     " plus %d uncommitted changes" % len(ident["uncommitted"]) if ident["uncommitted"] else ""),
             "- Date: %s; %s: %s; MSVC: %s" % (ident["date"], "g++" if POSIX else "MinGW", ident["mingw"],
                                               "yes" if ident["msvc"] else "no"),
             "- Totals: " + ", ".join("%s %d" % kv for kv in sorted(by.items())), "",
             "| Suite | Status | Result | Seconds | Note |", "|---|---|---|---:|---|"]
    for r in results:
        c = r.get("counts") or {}
        res = ", ".join("%s %s" % kv for kv in c.items())
        note = "; ".join(x for x in (r.get("missing"), r.get("note"), r.get("error")) if x)
        lines.append("| %s | %s | %s | %.0f | %s |" % (r["name"], r["status"], res, r.get("seconds", 0), note))
    open(os.path.join(ctx["work"], "report.md"), "w").write("\n".join(lines) + "\n")


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("names", nargs="*")
    p.add_argument("--work", default=os.path.join(TEMP, "hd2_suites"))
    p.add_argument("--list", action="store_true")
    p.add_argument("--coverage", action="store_true")
    p.add_argument("--portable", action="store_true", help="only the suites that do not need MSVC "
                   "(those that also run natively on Linux, macOS and FreeBSD)")
    a = p.parse_args()
    chosen = [s for s in SUITES if not a.names or any(fnmatch.fnmatch(s["name"], n) for n in a.names)]
    if a.portable:
        chosen = [s for s in chosen if "msvc" not in s["needs"]]
    if a.list:
        for s in chosen:
            print("%-22s %-14s %-40s needs %s" % (s["name"], s["kind"], s["bat"], ", ".join(s["needs"])))
        return 0
    if not chosen:
        sys.exit("no suite matches %s" % a.names)

    os.makedirs(os.path.join(a.work, "logs"), exist_ok=True)
    ctx = dict(work=a.work)
    ident = identity()
    results = []
    per_suite, merged = {}, {}
    if a.coverage:
        shutil.rmtree(os.path.join(a.work, "coverage"), ignore_errors=True)
        os.makedirs(os.path.join(a.work, "coverage"))
    for s in chosen:
        r = dict(name=s["name"], bat=s["bat"], note=s.get("note"))
        lost = missing(s)
        if lost:
            r.update(status="missing-prerequisite", missing="missing: " + ", ".join(lost))
        else:
            for stale in [s["exe"], *( [s["tree_copy"]] if s.get("tree_copy") else [])]:
                if os.path.exists(expand(stale)):
                    os.remove(expand(stale))
            log = os.path.join(a.work, "logs", s["name"] + ".log")
            start = time.time()
            if a.coverage and covered(s):
                d = os.path.join(a.work, "coverage", s["name"])
                ctx["cov"] = dict(dir=d, notes=os.path.join(d, "notes"))
                os.makedirs(ctx["cov"]["notes"])
            try:
                status, counts, code = RUNNERS[s["kind"]](s, ctx, log)
            except Exception as e:
                status, counts, code = "crashed", {}, None
                r["error"] = "runner: %r" % e
            if ctx.get("cov"):
                if ctx["cov"].get("bat") and os.path.exists(ctx["cov"]["bat"]):
                    os.remove(ctx["cov"]["bat"])
                try:
                    part = gather_coverage(s, ctx)
                    per_suite[s["name"]] = part
                    merge_coverage(merged, part)
                    c = [sum(x) for x in zip(*(coverage_counts(v) for v in part.values()))] or [0] * 6
                    r["coverage"] = "lines %d/%d, functions %d/%d, branches %d/%d" % tuple(c)
                except Exception as e:
                    r["coverage"] = "gcov failed: %r" % e
                ctx["cov"] = None
            r.update(status=status, counts=counts, exit=code, seconds=time.time() - start, log=log)
            if os.path.exists(expand(s["exe"])):
                r["exe_sha256"] = sha256(expand(s["exe"]))
        results.append(r)
        print("%-22s %-20s %s%s" % (r["name"], r["status"], json.dumps(r.get("counts") or r.get("missing") or ""),
                                    ("  [%s]" % r["coverage"]) if r.get("coverage") else ""), flush=True)
        write_report(ctx, ident, results)
    if a.coverage:
        tot = write_coverage(ctx, ident, per_suite, merged)
        print("coverage: lines %d/%d, functions %d/%d, branch outcomes %d/%d over %d production files" % (
            *tot, len(merged)))
        print("coverage report:", os.path.join(a.work, "coverage", "coverage.md"))
    print("report:", os.path.join(a.work, "report.md"))
    return 0 if all(r["status"] == "pass" for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())

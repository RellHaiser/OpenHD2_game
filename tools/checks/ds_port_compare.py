"""Which functions of the port compile differently for the dedicated server.

Compiles every src/ file the server builds twice, with the commands of the CMake build for the client and for the
server (HD2_DEDICATED), to assembly listings (/FAs), and compares the listings function by function (labels
renumbered, comments dropped). A function that compiles the same
in both runs is the client's code on the server: what the client's suites test of it holds there too. Header
changes under the define (i3d.h's LS3DRF slots and offsets) show up here as well.

Usage: python ds_port_compare.py [--build DIR] [--work DIR] [--compare-only]
    --build  a build folder configured with MSVC for x86 (default build/windows-x86); it need not be built.
    --work   where the listings go (default %TEMP%\\ds_port_compare).
Writes DIR/port_diff.json: {function: {"verdict": same|differs|client_only|server_only, "file", "lines": [a, b],
"marks": [client addresses written in the source within its lines]}}.
"""
import argparse
import collections
import json
import os
import re
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools", "build"))
import msvc  # noqa: E402

ADDR = re.compile(r"0x(00[4-8][0-9a-fA-F]{5})")


def compile_commands(build):
    """{target: {source: command}} of the two executables, from the build folder's compile_commands.json."""
    path = os.path.join(build, "compile_commands.json")
    if not os.path.exists(path):
        sys.exit("%s not found: configure it first (cmake --preset windows-x86)" % path)
    commands = {"game": {}, "dedicated_server": {}}
    for entry in json.load(open(path)):
        for target, files in commands.items():
            if "/%s.dir/" % target in entry["output"].replace("\\", "/"):
                files[os.path.normpath(entry["file"])] = entry["command"]
    return commands


def compile_all(files, out, commands, build):
    """Compiles `files` as the build does, to assembly listings in `out`."""
    os.makedirs(out, exist_ok=True)
    msvc.environment("x86")

    def one(path):
        # The build's command without the compiler, its object and its PDB (/Z7: no PDB).
        line = re.sub(r'^(?:"[^"]*"|\S+)\s+', "", commands[path])
        line = re.sub(r"(?<=\s)/F[od]\S+", "", line)
        line = re.sub(r"(?<=\s)[/-]Zi(?=\s)", "/Z7", line)
        output = os.path.join(out, os.path.splitext(os.path.basename(path))[0])
        r = msvc.cl("x86", '/FAs /Fa"%s.asm" /Fo"%s.obj" %s' % (output, output, line), build)
        return [] if r.returncode == 0 else [l for l in r.stdout.splitlines() if "error" in l] or [r.stdout]

    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        errors = [l for lines in pool.map(one, files) for l in lines]
    print(out, "compiled", len(files), "errors", len(errors))
    for l in errors[:20]:
        print(l)


PROC = re.compile(r"^(\S+)\s+PROC\b\s*(?:;\s*([^,]+))?")
ENDP = re.compile(r"^(\S+)\s+ENDP\b")
SRCLINE = re.compile(r"^; (\d+)\s*:")
FILELINE = re.compile(r"^; File (.+)$")


def functions(asm):
    """{mangled: (normalized text, file, first line, last line)} of one listing."""
    out = {}
    cur, body, lines, cur_file, fn_file, pretty = None, [], [], None, None, ""
    labels = {}
    for raw in open(asm, errors="replace"):
        line = raw.rstrip("\n")
        m = FILELINE.match(line)
        if m:
            cur_file = m.group(1).strip()
        if cur is None:
            m = PROC.match(line)
            if m:
                cur, body, lines, labels, fn_file = m.group(1), [], [], {}, cur_file
                pretty = (m.group(2) or "").strip()
            continue
        m = ENDP.match(line)
        if m and m.group(1) == cur:
            # Compiler temporaries' numbers, jump sizes and padding are noise between the two runs.
            body = [re.sub(r"\btv\d+", "tv", l.replace("SHORT ", "")) for l in body if not l.startswith("npad")]
            text = "\n".join(body)
            text = re.sub(r"\$[A-Za-z]+\d+@[\w?@$]*", lambda mm: labels.setdefault(mm.group(0), "L%d" % len(labels)), text)
            out[cur] = (text, fn_file, min(lines) if lines else 0, max(lines) if lines else 0, pretty)
            cur = None
            continue
        m = SRCLINE.match(line)
        if m:
            if fn_file == cur_file:
                lines.append(int(m.group(1)))
            continue
        code = line.split(";")[0].rstrip()
        if code.strip():
            body.append(code.strip())
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", default=os.path.join(ROOT, "build", "windows-x86"))
    ap.add_argument("--work", default=os.path.join(tempfile.gettempdir(), "ds_port_compare"))
    ap.add_argument("--compare-only", action="store_true")
    args = ap.parse_args()
    args.work = os.path.abspath(args.work)
    commands = compile_commands(args.build)
    files = sorted(set(commands["game"]) & set(commands["dedicated_server"]))
    cdir, ddir = os.path.join(args.work, "client"), os.path.join(args.work, "server")
    if not args.compare_only:
        compile_all(files, cdir, commands["game"], args.build)
        compile_all(files, ddir, commands["dedicated_server"], args.build)

    result = {}
    counts = collections.Counter()
    for f in files:
        name = os.path.splitext(os.path.basename(f))[0] + ".asm"
        a, b = os.path.join(cdir, name), os.path.join(ddir, name)
        if not (os.path.exists(a) and os.path.exists(b)):
            print("no listing:", name)
            continue
        fa, fb = functions(a), functions(b)
        for k in set(fa) | set(fb):
            if k in result and result[k]["verdict"] != "differs":
                continue            # an inline function seen in another listing
            if k not in fb:
                v, info = "client_only", fa[k]
            elif k not in fa:
                v, info = "server_only", fb[k]
            else:
                v, info = ("same" if fa[k][0] == fb[k][0] else "differs"), fb[k]
            result[k] = {"verdict": v, "file": info[1], "lines": [info[2], info[3]], "listing": name,
                         "pretty": info[4]}
    # The client addresses written on a function's definition lines (up to 3 lines above its first line).
    cache = {}
    for k, r in result.items():
        path = r["file"]
        if not path or not os.path.exists(path):
            r["marks"] = []
            continue
        if path not in cache:
            cache[path] = open(path, errors="replace").read().splitlines()
        src = cache[path]
        lo, hi = max(r["lines"][0] - 4, 0), r["lines"][0] + 1      # the definition's lines, not the body's comments
        marks = []
        for ln in src[lo:hi]:
            comment = ln.split("//", 1)[1] if "//" in ln else ""
            comment = re.sub(r"\(DS [^)]*\)|\bDS 0x[0-9a-fA-F]+", "", comment)     # the server's addresses
            marks += [m.lower() for m in ADDR.findall(comment)]
        r["marks"] = sorted(set(marks))
        r["file"] = os.path.relpath(path, ROOT).replace(os.sep, "/") if path.lower().startswith(ROOT.lower()) else path
    for r in result.values():
        counts[r["verdict"]] += 1
    json.dump(result, open(os.path.join(args.work, "port_diff.json"), "w"), indent=1)
    print(dict(counts))


if __name__ == "__main__":
    main()

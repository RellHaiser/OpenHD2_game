"""Writes a .def file with x64's decorated names from an engine's x86 .def and its x64 objects.

Usage: python tools/exports_x64.py ls3df.def OBJECTS OUT.def       (OBJECTS: a file with one object's path per line)
Needs undname and dumpbin on the PATH (a Visual Studio x64 prompt). build.py imports it; the engines' CMake builds run it.
"""
import re
import subprocess
import sys


def undecorated(name):
    """A decorated C++ name's undecorated form, without what differs between x86 and x64 (the calling
    convention, __ptr64, the access, spaces)."""
    for word in ("__stdcall", "__cdecl", "__thiscall", "__ptr64", "public:", "private:", "protected:"):
        name = name.replace(word, "")
    return re.sub(r"\s+", "", name)


def def_file_x64(def_file, objs, path, tool=lambda name: name, env=None):
    """Writes `path`: `def_file` (ls3df.def, ls3drf.def) with x64's names. Each C++ export is the objects'
    defined symbol with the same undecorated form (undname for the .def's x86 names, dumpbin's for the
    objects'); an alias (export=internal) keeps the export's access letter. The C names and the ordinals stay."""
    lines = open(def_file).read().splitlines()
    names = sorted({n for l in lines for n in re.findall(r"(\?\S+?)(?==|\s|$)", l.split(";")[0])
                    if n.startswith("?")})
    r = subprocess.run([tool("undname"), *names], capture_output=True, text=True, env=env)
    x86 = dict(re.findall(r'Undecoration of :- "(\S+)"\s+is :- "([^"]*)"', r.stdout))
    rsp = path + ".rsp"
    open(rsp, "w").write("\n".join('"%s"' % o for o in objs))
    r = subprocess.run([tool("dumpbin"), "/symbols", "@" + rsp], capture_output=True, text=True, env=env)
    x64 = {}
    # (Defined: "SECTn  notype ()    External     | ?name (undecorated)".)
    for sym, text in re.findall(r"SECT\w+\s+notype[ ()]*External\s+\|\s+(\?\S+)\s+\((.*)\)\s*$", r.stdout, re.M):
        x64[undecorated(text)] = sym

    def find(name):
        if name not in x86 or undecorated(x86[name]) not in x64:
            sys.exit("x64 exports: no symbol for %s (%s)" % (name, x86.get(name, "not undecorated")))
        return x64[undecorated(x86[name])]

    out = []
    for line in lines:
        m = re.match(r"(\s+)(\?\S+?)(?:=(\?\S+))?(\s+@\d+.*)$", line)
        if not m:
            out.append(line)
            continue
        export, internal = m.group(2), m.group(3)
        if internal:
            new_internal = find(internal)
            # (The same name with the export's access letter: x86's after the @@, x64's too.)
            i = next(k for k in range(len(export)) if export[k] != internal[k])
            j = new_internal.index("@@", 1) + 2
            new_export = new_internal[:j] + export[i] + new_internal[j + 1:]
            out.append("%s%s=%s%s" % (m.group(1), new_export, new_internal, m.group(4)))
        else:
            out.append("%s%s%s" % (m.group(1), find(export), m.group(4)))
    open(path, "w").write("\n".join(out) + "\n")
    return path


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    def_file_x64(sys.argv[1], [line.strip() for line in open(sys.argv[2]) if line.strip()], sys.argv[3])

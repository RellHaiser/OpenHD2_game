"""TEMPORARY: compares two package folders: names, links, files, and the port's binaries by compare_builds.py."""
import os
import subprocess
import sys

old, new = sys.argv[1:]
here = os.path.dirname(os.path.abspath(__file__))
walk = lambda top: sorted(os.path.relpath(os.path.join(d, f), top) for d, _, fs in os.walk(top) for f in fs)
a, b = walk(old), walk(new)
print("files:", len(a), len(b), "the same names" if a == b else "DIFFERENT NAMES %s" % sorted(set(a) ^ set(b)))
bad = a != b
pairs = []
for name in sorted(set(a) & set(b)):
    x, y = os.path.join(old, name), os.path.join(new, name)
    if (os.stat(x).st_mode & 0o777) != (os.stat(y).st_mode & 0o777):
        print(name, "MODES DIFFER"); bad = True
    if name.endswith(".pdb"):
        print(name, os.path.getsize(x), os.path.getsize(y))
    elif open(x, "rb").read() == open(y, "rb").read():
        print(name, "identical")
    else:
        pairs += [x, y]
if pairs:
    print("by section:", pairs[::2], flush=True)
    bad |= subprocess.run([sys.executable, os.path.join(here, "compare_builds.py"), *pairs]).returncode != 0
print("PACKAGES DIFFER" if bad else "PACKAGES THE SAME")
sys.exit(bad)

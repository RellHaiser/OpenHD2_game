"""Finds Visual Studio's compiler, for the checks and tests that run cl themselves (CMake finds its own).

    environment(arch)          the environment vcvars32.bat (x86) or vcvars64.bat (x64) sets up, a dict
    cl(arch, arguments, cwd)   runs cl.exe in it: a CompletedProcess whose stdout has all the output
"""
import functools
import os
import shutil
import subprocess
import sys

VSWHERE = os.path.expandvars(r"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe")


@functools.lru_cache(maxsize=None)
def environment(arch):
    if os.name != "nt":
        sys.exit("this needs Visual Studio's compiler, on Windows")
    found = ""
    if os.path.exists(VSWHERE):
        found = subprocess.run([VSWHERE, "-latest", "-products", "*", "-requires",
                                "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                               capture_output=True, text=True).stdout.strip()
    bat = os.path.join(found, r"VC\Auxiliary\Build", {"x86": "vcvars32.bat", "x64": "vcvars64.bat"}[arch])
    if not found or not os.path.exists(bat):
        sys.exit("no Visual Studio with the C++ tools found (vswhere)")
    r = subprocess.run('cmd /s /c ""%s" >nul && set"' % bat, capture_output=True, text=True, errors="replace")
    env = dict(line.split("=", 1) for line in r.stdout.splitlines() if "=" in line[1:])
    if r.returncode or not any(name.upper() == "INCLUDE" for name in env):
        sys.exit("%s failed:\n%s" % (bat, r.stdout + r.stderr))
    return env


def cl(arch, arguments, cwd=None):
    """`arguments` is a list, or a command line as cl.exe takes it."""
    env = environment(arch)
    path = next(value for name, value in env.items() if name.upper() == "PATH")
    exe = shutil.which("cl.exe", path=path)
    line = arguments if isinstance(arguments, str) else subprocess.list2cmdline(arguments)
    return subprocess.run('"%s" %s' % (exe, line), env=env, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          text=True, errors="replace")

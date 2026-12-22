"""Checks LS3DRF's sources without building them.

Usage: python ls3drf/tools/check.py [--ls3df] [--64]

    The device boundaries: only a backend may use its API. Prints the lines outside the backends that do, and the files
    that name a Win32 type or calling convention without including platform/win_types.h (MSVC would not notice).
    --ls3df  lists the files LS3DF has changed since the commit whose changes this port has taken (README, "Source and
             LS3DF"). Needs the repository's whole history.
    --64     compiles every source and every header on its own for x86-64, with Clang ($CLANG, PATH or LLVM's install),
             syntax only: the 64-bit build's own layouts (src/core/layout.h).

Returns 1 when a check fails.
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

# The device seams (docs/render_device.md, sound_device.md, input_device.md, video_device.md): only a
# backend and the API declarations may name the API's interfaces or include them; the rest of the
# engine names no device API. (The Direct3D 8, sound, video and input backends and the render device
# are cut from this build: their entries now hold for the whole tree. The tests' Direct3D 8
# declarations live in tests/d3d8.)
SEAMS = [
    ("the Direct3D 8 backend", ("dx/",),
     re.compile(r'#include "dx/d3d8\.h"|#include "gfx/d3d8/|\bIDirect3D\w*8\b|\bg_pD3D\b|\bg_pDevice\b')),
    ("the DirectSound backend", ("dx/", "audio/dsound/"),
     re.compile(r'#include <dsound\.h>|#include "audio/dsound/|\bIDirectSound\w*|\bIKsPropertySet\b|'
                r'\bLPDIRECTSOUND\w*|\bDirectSound(Create8|Enumerate\w*)\b')),
    ("the DirectInput backend", ("dx/", "input/dinput/"),
     re.compile(r'#include <dinput\.h>|#include "input/dinput/|\bIDirectInput\w*|\bLPDIRECTINPUT\w*|'
                r'\bDirectInput8Create\b')),
    # Bink and DirectShow (with the DirectShow base classes, src/dshow, part of the video backend).
    ("the Windows video backend", ("dx/", "external/", "dshow/", "video/win32/"),
     re.compile(r'#include <dshow\.h>|#include "external/bink\.h"|#include "dshow/|#include "video/win32/|'
                r'\bBink[A-Z]\w*\s*\(|\b(IGraphBuilder|IMediaControl|IMediaSeeking|IBasicAudio|IMediaEvent|'
                r'CTextureRenderer)\b')),
    # The window, its messages, the cursor, time, threads, locks and events (docs/platform.md). (The
    # DirectShow base classes keep theirs: they belong to the video backend. The window and the
    # threads are cut from this build.)
    ("the Win32 platform", ("platform/win32/", "dshow/"),
     re.compile(r'#include <(mmsystem|objbase)\.h>|\b(timeGetTime|GetTickCount|Sleep|QueryPerformanceFrequency|'
                r'QueryPerformanceCounter|GetCommandLineA|_splitpath(_s)?|_strdate(_s)?|_strtime(_s)?|'
                r'MessageBoxA|CoInitialize|GetVersionExA|CreateWindowExA|RegisterClassExA|'
                r'DefWindowProcA|PeekMessageA|DispatchMessageA|TranslateMessage|IsDialogMessageA|WaitMessage|'
                r'SetWindowTextA|SetFocus|UpdateWindow|GetWindowRect|GetSystemMetrics|ClipCursor|SetCursorPos|'
                r'SystemParametersInfoA|PostQuitMessage|GetForegroundWindow|IsChild|LoadMenuA|LoadCursorA|'
                r'GetStockObject|GetDesktopWindow|VkKeyScanA|MapVirtualKeyA|CreateThread|SuspendThread|'
                r'ResumeThread|TerminateThread|SetThreadPriority|WaitForSingleObject|InitializeCriticalSection|'
                r'DeleteCriticalSection|EnterCriticalSection|LeaveCriticalSection|CreateEventA|CloseHandle|'
                r'MsgWaitForMultipleObjects)\s*\(')),
    # Its POSIX counterpart.
    ("the POSIX platform", ("platform/posix/",),
     re.compile(r'#include <(unistd|sched|sys/utsname|mach-o/dyld)\.h>|\b(clock_gettime|nanosleep|sched_yield|'
                r'uname|readlink|_NSGetExecutablePath)\s*\(')),
    # <windows.h> itself: platform/win_types.h brings it in on Windows (dinput_types.h is Windows-only,
    # over the SDK's dinput.h).
    ("<windows.h>", ("platform/win_types.h", "platform/win32/", "dx/dinput_types.h", "dshow/"),
     re.compile(r'#include <windows\.h>')),
]


# The LS3DF commit whose changes this port has taken (README, "Source and LS3DF").
LS3DF_CARRIED = "d8ced1c"


def check_ls3df():
    """False when ls3df/ changed, since LS3DF_CARRIED, a file this port has."""
    repo = os.path.dirname(ROOT)
    if not os.path.isdir(os.path.join(repo, "ls3df", "src")):
        return True
    r = subprocess.run(["git", "-C", repo, "diff", "--name-only", LS3DF_CARRIED + "^{tree}", "HEAD:ls3df",
                        "--", "src", "tests", "lib"], capture_output=True, text=True)
    if r.returncode:
        print("ls3df: cannot compare with %s: %s" % (LS3DF_CARRIED, r.stderr.strip()))
        return False
    changed = r.stdout.split()
    here = [f for f in changed if os.path.exists(os.path.join(ROOT, f))]
    if changed and not here:
        print("ls3df: %d file(s) changed since %s, none of them in this port" % (len(changed), LS3DF_CARRIED))
    if here:
        print("ls3df: changed since %s and not carried over (README, \"Source and LS3DF\"):" % LS3DF_CARRIED)
        for f in here:
            print("  " + f)
    return not here


def check_seams():
    """Lines outside the backends that use what only a backend may (printed); True when none."""
    bad = []
    for d, _, files in os.walk(SRC):
        for f in files:
            path = os.path.join(d, f)
            rel = os.path.relpath(path, SRC).replace("\\", "/")
            if not f.endswith((".cpp", ".h")):
                continue
            lines = list(enumerate(open(path, encoding="utf-8", errors="replace"), 1))
            for name, allowed, pattern in SEAMS:
                if rel.startswith(allowed):
                    continue
                for n, line in lines:
                    if pattern.search(line.split("//", 1)[0]):   # (comments may name them)
                        bad.append("%s(%d): uses %s: %s" % (rel, n, name, line.strip()))
    for line in bad:
        print(line)
    return not bad


# The Win32 terms platform/win_types.h provides off Windows. MSVC knows the calling conventions
# without a header and <windows.h> used to come in sideways, so a file that names one of these
# without reaching win_types.h through its includes builds on Windows and breaks elsewhere.
WIN_TYPES = "platform/win_types.h"
WIN_TERMS = re.compile(r"\b(__stdcall|__cdecl|__fastcall|__thiscall|WINAPI|HRESULT|DWORD|WORD|BYTE|BOOL|UINT|"
                       r"LONG|INT|LPVOID|HWND|HINSTANCE|HMENU|GUID|LARGE_INTEGER|FILETIME|SUCCEEDED|FAILED|LS3D_EXPORT|"
                       r"LS3D_POSIX)\b")
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"')


def check_win_types():
    """Files that use a Win32 term without including win_types.h (printed); True when none."""
    files, code, includes = {}, {}, {}
    for d, _, names in os.walk(SRC):
        for f in names:
            if f.endswith((".cpp", ".h")):
                rel = os.path.relpath(os.path.join(d, f), SRC).replace("\\", "/")
                files[rel] = os.path.join(d, f)
    for rel, path in files.items():
        text = open(path, encoding="utf-8", errors="replace").read()
        text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
        lines = [l.split("//", 1)[0] for l in text.splitlines()]
        code[rel] = lines
        here = os.path.dirname(rel)
        inc = []
        for l in lines:
            m = INCLUDE.match(l)
            if m:
                name = m.group(1)
                local = os.path.normpath(os.path.join(here, name)).replace("\\", "/")
                inc.append(local if local in files else name)
        includes[rel] = inc

    reach = {}

    def reaches(rel, seen=()):
        if rel == WIN_TYPES:
            return True
        if rel in reach:
            return reach[rel]
        if rel in seen:
            return False
        result = any(reaches(i, seen + (rel,)) for i in includes.get(rel, ()) if i in files)
        reach[rel] = result
        return result

    bad = []
    for rel in sorted(files):
        # (dinput_types.h is Windows-only, over the SDK's dinput.h; rw_data.h, the rw_data port's
        # public header, guards its own.)
        if rel.startswith("platform/win32/") or rel in (WIN_TYPES, "dx/dinput_types.h", "external/rw_data.h"):
            continue
        for n, line in enumerate(code[rel], 1):
            m = WIN_TERMS.search(line)
            if m and not reaches(rel):
                bad.append("%s(%d): uses %s without including %s" % (rel, n, m.group(1), WIN_TYPES))
                break
    for line in bad:
        print(line)
    return not bad


CLANG_PATHS = [r"C:\Program Files\LLVM\bin\clang++.exe"]


def check64():
    """Compiles (syntax only, Clang) every source and every header on its own for x86-64: the build
    that has its own layouts (core/layout.h). On Windows two passes: the Win32 platform, and the
    POSIX types (LS3D_FORCE_POSIX; the POSIX backend itself needs a POSIX system). Elsewhere one pass,
    the POSIX platform. Errors only: whether the 64-bit build runs is not checked here."""
    clang = (os.environ.get("CLANG") or shutil.which("clang++")
             or next((p for p in CLANG_PATHS if os.path.exists(p)), None))
    if not clang:
        sys.exit("check64: clang++ not found (set CLANG)")
    base = ["-std=c++17", "-fsyntax-only", "-ferror-limit=0", "-Wno-everything", "-DLS3D_API=", "-I" + SRC]
    if os.name == "nt":
        win = base + ["--target=x86_64-pc-windows-msvc", "-fms-extensions", "-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN",
                      "-D_CRT_SECURE_NO_WARNINGS"]
        passes = [("win32", win, "win32"), ("posix types", win + ["-DLS3D_FORCE_POSIX"], None)]
    else:
        passes = [("posix", base + ["-m64"], "posix")]

    def files(backend):
        out = []
        for d, _, names in os.walk(SRC):
            for f in names:
                rel = os.path.relpath(os.path.join(d, f), SRC).replace("\\", "/")
                if not f.endswith((".cpp", ".h")):
                    continue
                if rel.startswith("platform/") and rel.count("/") > 1 and not rel.startswith("platform/%s/" % backend):
                    continue
                if rel == "dx/dinput_types.h" and backend != "win32":
                    continue                    # (over the SDK's dinput.h)
                out.append(os.path.join(d, f))
        return sorted(out)

    ok = True
    for name, flags, backend in passes:
        def one(path):
            r = subprocess.run([clang, *flags, "-x", "c++", path], capture_output=True, text=True)
            return r.returncode == 0, (r.stdout + r.stderr).strip()

        paths = files(backend)
        errors = 0
        with ThreadPoolExecutor(max(2, os.cpu_count() or 4)) as ex:
            for good, text in ex.map(one, paths):
                if not good:
                    errors += 1
                    print(text)
        print("check64 (%s): %d files, %s" % (name, len(paths), "ok" if not errors else "%d with errors" % errors))
        ok &= not errors
    return ok


def main():
    if sys.argv[1:] == ["--64"]:
        return 0 if check64() else 1
    if sys.argv[1:] == ["--ls3df"]:
        return 0 if check_ls3df() else 1
    if sys.argv[1:]:
        sys.exit(__doc__)
    ok = check_seams()
    ok &= check_win_types()
    print("LS3DRF's boundaries: %s" % ("ok" if ok else "BROKEN"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

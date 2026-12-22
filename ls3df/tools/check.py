"""Checks LS3DF's sources without building them.

Usage: python tools/check.py [--64]

    The device boundaries: only a backend may use its API (docs/render_device.md, sound_device.md, input_device.md,
    video_device.md, platform.md). Prints the lines outside the backends that do.
    --64  compiles every source and every header on its own for x86-64 instead, with Clang ($CLANG, PATH or LLVM's
          install), syntax only: the 64-bit build's own layouts (src/core/layout.h). SDL3_DIR, OPENAL_DIR and
          FFMPEG_DIR name the libraries' folders, else deps/<name>-x86 next to the checkout.

Returns 1 when a check fails.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import shaders

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

# The device seams (docs/render_device.md, sound_device.md, input_device.md, video_device.md): only a
# backend and the API declarations may name the API's interfaces or include them; the rest of the
# engine draws through gfx::Device, plays sound through audio::Device, reads input through
# input::Device and plays videos through video::Device.
SEAMS = [
    ("the Direct3D 8 backend", ("dx/", "gfx/d3d8/"),
     re.compile(r'#include "dx/d3d8\.h"|#include "gfx/d3d8/|\bIDirect3D\w*8\b|\bg_pD3D\b|\bg_pDevice\b')),
    ("the DirectSound backend", ("dx/", "audio/dsound/"),
     re.compile(r'#include <dsound\.h>|#include "audio/dsound/|\bIDirectSound\w*|\bIKsPropertySet\b|'
                r'\bLPDIRECTSOUND\w*|\bDirectSound(Create8|Enumerate\w*)\b')),
    ("the OpenAL backend", ("audio/openal/",),
     re.compile(r'#include <AL/|#include "audio/openal/|\balc?[A-Z]\w*\s*\(|\bEAX(Set|Get)\b')),
    ("the FFmpeg backend", ("video/ffmpeg/",),
     re.compile(r'#include <lib(avcodec|avformat|avutil|swscale|swresample)/|#include "video/ffmpeg/|'
                r'\b(av|avcodec|avformat|sws|swr)_\w+\s*\(|\bAV[A-Z][A-Za-z]+\b')),
    ("the SDL3 backends", ("platform/sdl3/", "input/sdl3/", "gfx/sdlgpu/", "gfx/fixed/", "gfx/opengl/"),
     re.compile(r'#include <SDL3/|#include "platform/sdl3/|\bSDL_[A-Za-z]\w*\s*\(')),
    ("the OpenGL backend", ("gfx/opengl/",),
     re.compile(r'#include "gfx/opengl/gfx|\bgl[A-Z]\w*\s*\(')),
    ("the DirectInput backend", ("dx/", "input/dinput/"),
     re.compile(r'#include <dinput\.h>|#include "input/dinput/|\bIDirectInput\w*|\bLPDIRECTINPUT\w*|'
                r'\bDirectInput8Create\b')),
    # Bink and DirectShow (with the DirectShow base classes, src/dshow, part of the video backend).
    ("the Windows video backend", ("dx/", "external/", "dshow/", "video/win32/"),
     re.compile(r'#include <dshow\.h>|#include "external/bink\.h"|#include "dshow/|#include "video/win32/|'
                r'\bBink[A-Z]\w*\s*\(|\b(IGraphBuilder|IMediaControl|IMediaSeeking|IBasicAudio|IMediaEvent|'
                r'CTextureRenderer)\b')),
    # The window, its messages, the cursor, time, threads, locks and events (docs/platform.md). (The
    # DirectShow base classes keep theirs: they belong to the video backend.)
    ("the Win32 platform", ("platform/win32/", "dshow/"),
     re.compile(r'#include <mmsystem\.h>|\b(timeGetTime|GetTickCount|Sleep|CreateWindowExA|RegisterClassExA|'
                r'DefWindowProcA|PeekMessageA|DispatchMessageA|TranslateMessage|IsDialogMessageA|WaitMessage|'
                r'SetWindowTextA|SetFocus|UpdateWindow|GetWindowRect|GetSystemMetrics|ClipCursor|SetCursorPos|'
                r'SystemParametersInfoA|PostQuitMessage|GetForegroundWindow|IsChild|LoadMenuA|LoadCursorA|'
                r'GetStockObject|GetDesktopWindow|VkKeyScanA|MapVirtualKeyA|CreateThread|SuspendThread|'
                r'ResumeThread|TerminateThread|SetThreadPriority|WaitForSingleObject|InitializeCriticalSection|'
                r'DeleteCriticalSection|EnterCriticalSection|LeaveCriticalSection|CreateEventA|CloseHandle|'
                r'MsgWaitForMultipleObjects)\s*\(')),
    # Its POSIX counterpart.
    ("the POSIX platform", ("platform/posix/", "platform/module.h"),
     re.compile(r'#include <(pthread|dlfcn)\.h>|\b(pthread_\w+|dlopen|dlsym|dlclose)\s*\(')),
]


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


# ---------------------------------------------------------------- the 64-bit compile check

# The backends of the 32-bit reference build only: Direct3D 8, DirectSound with EAX, DirectInput, and
# Bink with DirectShow (the 64-bit builds have the portable ones; Bink 1 has no 64-bit library).
REFERENCE_ONLY = ("gfx/d3d8/", "audio/dsound/", "input/dinput/", "video/win32/", "dshow/", "dx/d3d8.h",
                  "external/bink.h")
# The Win32 platform: the POSIX pass leaves it out too.
WINDOWS_ONLY = ("platform/win32/",)
# The POSIX platform: needs a POSIX system's headers (the Windows passes leave it out).
POSIX_ONLY = ("platform/posix/",)
CLANG_PATHS = [r"C:\Program Files\LLVM\bin\clang++.exe"]


def dep_dir(variable, name):
    return os.environ.get(variable) or os.path.join(os.path.dirname(ROOT), "deps", name + "-x86")


def optional_includes():
    """The optional backends' include folders that exist here, and the source folders that need a
    missing one (check64 leaves those out rather than stopping)."""
    found, missing = [], []
    for name, folder, probe, needers in (
            ("OpenAL Soft", dep_dir("OPENAL_DIR", "openal-soft"), os.path.join("AL", "alext.h"), ("audio/openal/",)),
            ("FFmpeg", dep_dir("FFMPEG_DIR", "ffmpeg"), os.path.join("libavformat", "avformat.h"), ("video/ffmpeg/",)),
            ("SDL3", dep_dir("SDL3_DIR", "sdl3"), os.path.join("SDL3", "SDL.h"),
             ("platform/sdl3/", "input/sdl3/", "gfx/sdlgpu/", "gfx/fixed/", "gfx/opengl/"))):
        inc = os.path.join(folder, "include")
        if os.path.exists(os.path.join(inc, probe)):
            found.append(inc)
        else:
            print("check64: %s not found (%s): leaving out %s" % (name, folder, ", ".join(needers)))
            missing += needers
    return found, tuple(missing)


def check64():
    """Compiles (syntax only, Clang) every source and every header on its own for x86-64: the build
    that has its own layouts (core/layout.h), without the 32-bit reference build's backends. On
    Windows two passes: the Win32 platform, and the POSIX types (LS3D_FORCE_POSIX) without it.
    Elsewhere one pass, the POSIX side. Errors only: whether the 64-bit build runs is not checked
    here."""
    clang = (os.environ.get("CLANG") or shutil.which("clang++")
             or next((p for p in CLANG_PATHS if os.path.exists(p)), None))
    if not clang:
        sys.exit("check64: clang++ not found (set CLANG)")
    generated = os.path.join(tempfile.gettempdir(), "ls3df_check", "generated")
    if not shaders.build_shaders(generated):
        print("shaders: ERRORS")
        return False
    includes, missing = optional_includes()
    base = ["-std=c++17", "-fsyntax-only", "-ferror-limit=0", "-Wno-everything", "-DLS3D_API=", "-I" + SRC,
            "-I" + os.path.join(ROOT, "include"), "-I" + generated] + ["-I" + i for i in includes]
    if os.name == "nt":
        win = base + ["--target=x86_64-pc-windows-msvc", "-fms-extensions", "-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN",
                      "-D_CRT_SECURE_NO_WARNINGS"]
        passes = [("win32", win, False), ("posix types", win + ["-DLS3D_FORCE_POSIX"], True)]
    else:
        passes = [("posix", base + ["-m64"], True)]

    def files(posix):
        out = []
        for d, _, names in os.walk(SRC):
            for f in names:
                rel = os.path.relpath(os.path.join(d, f), SRC).replace("\\", "/")
                if not f.endswith((".cpp", ".h")) or rel.startswith(missing + REFERENCE_ONLY):
                    continue
                if posix and rel.startswith(WINDOWS_ONLY):
                    continue
                if (not posix or os.name == "nt") and rel.startswith(POSIX_ONLY):
                    continue
                out.append(os.path.join(d, f))
        return sorted(out)

    ok = True
    for name, flags, posix in passes:
        def one(path):
            r = subprocess.run([clang, *flags, "-x", "c++", path], capture_output=True, text=True)
            return r.returncode == 0, (r.stdout + r.stderr).strip()

        paths = files(posix)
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
    if sys.argv[1:]:
        sys.exit(__doc__)
    ok = check_seams()
    print("LS3DF's boundaries: %s" % ("ok" if ok else "BROKEN"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

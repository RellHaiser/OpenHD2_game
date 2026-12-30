"""Writes sdlgpu_shaders.h: the SDL_GPU backend's shaders, compiled by dxc (and for Metal turned into its own language by
spirv-cross), and their sources for OpenGL.

Usage: python tools/shaders.py OUT_DIR        (CMakeLists.txt runs it; check.py imports it)
"""
import hashlib
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

# The SDL_GPU render backend's shaders (src/gfx/sdlgpu/shaders, docs/render_device.md): DXIL for Direct3D 12 with the Windows SDK's dxc (it
# signs them with its dxil.dll), SPIR-V for Vulkan with the Vulkan SDK's (%VULKAN_SDK%), and MSL for Metal, made from the
# SPIR-V by spirv-cross. A missing compiler leaves that format out (the backend then offers only the others).
SHADERS = os.path.join(SRC, "gfx", "sdlgpu", "shaders")
SHADER_ENTRIES = [("fixed_function.hlsl", "VSMain", "vs_6_0", "kFixedFunctionVS"),
                  ("fixed_function.hlsl", "PSMain", "ps_6_0", "kFixedFunctionPS"),
                  ("fixed_function.hlsl", "PSDepth", "ps_6_0", "kFixedFunctionDepthPS"),
                  *(("fixed_function.hlsl", "PSMain", "ps_6_0", "kFixedFunctionPlainPS%d" % v) for v in range(11)),
                  ("present.hlsl", "VSMain", "vs_6_0", "kPresentVS"),
                  ("present.hlsl", "PSMain", "ps_6_0", "kPresentPS"),
                  ("occlusion.hlsl", "VSMain", "vs_6_0", "kOcclusionVS"),
                  ("occlusion.hlsl", "PSOcclusion", "ps_6_0", "kOcclusionPS"),
                  ("occlusion.hlsl", "PSBlur", "ps_6_0", "kOcclusionBlurPS"),
                  ("occlusion.hlsl", "PSApply", "ps_6_0", "kOcclusionApplyPS"),
                  ("occlusion.hlsl", "PSSmallDepth", "ps_6_0", "kOcclusionSmallDepthPS"),
                  ("occlusion.hlsl", "PSOcclusionFast", "ps_6_0", "kOcclusionFastPS"),
                  ("occlusion.hlsl", "PSApplyFast", "ps_6_0", "kOcclusionApplyFastPS"),
                  ("resample.hlsl", "VSMain", "vs_6_0", "kResampleVS"),
                  ("resample.hlsl", "PSMain", "ps_6_0", "kResamplePS"),
                  ("bloom.hlsl", "VSMain", "vs_6_0", "kBloomVS"),
                  ("bloom.hlsl", "PSDown", "ps_6_0", "kBloomDownPS"),
                  ("bloom.hlsl", "PSUp", "ps_6_0", "kBloomUpPS")]


def windows_sdk_dxc():
    root = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Windows Kits", "10", "bin")
    if not os.path.isdir(root):
        return None
    for version in sorted(os.listdir(root), reverse=True):
        exe = os.path.join(root, version, "x64", "dxc.exe")
        if os.path.exists(exe):
            return exe
    return None


def vulkan_sdk_tool(name):
    sdk = os.environ.get("VULKAN_SDK")
    if not sdk:
        try:                            # (set by its installer for new sessions only)
            import winreg
            key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,
                                 r"SYSTEM\CurrentControlSet\Control\Session Manager\Environment")
            sdk = winreg.QueryValueEx(key, "VULKAN_SDK")[0]
        except (ImportError, OSError):   # (no registry off Windows)
            sdk = None
    if sdk:
        for exe in (os.path.join(sdk, "Bin", name + ".exe"), os.path.join(sdk, "bin", name)):
            if os.path.exists(exe):
                return exe
    return None


def vulkan_sdk_dxc():
    dxc = vulkan_sdk_tool("dxc")
    if dxc:
        return dxc
    if os.name == "nt":
        return None
    # Off Windows: $DXC, else a dxc on the PATH (Microsoft's Linux release, Debian's directx-shader-compiler).
    return os.environ.get("DXC") or shutil.which("dxc")


# The SPIR-V shaders as a build with the Vulkan SDK's dxc made them, kept in the tree for the builds without one
# (Ubuntu 24.04 has no dxc package, Microsoft's Linux release is x86_64 only, and SPIR-V is the same on every CPU):
# <name>Spirv.bin, and stamp.txt, the SHA-256 of the shader sources they were made from. A build with dxc remakes them
# when the sources changed; a build without uses them only while the stamp matches.
SPIRV_KEPT = os.path.join(SRC, "gfx", "sdlgpu", "spirv")


# The same shaders in Metal's language, made from the SPIR-V by spirv-cross (the Vulkan SDK's, $SPIRV_CROSS, or one on the
# PATH: MSYS2's, Homebrew's and Debian's spirv-cross packages) and kept as the SPIR-V is: <name>Msl.metal and stamp.txt.
# The bindings stay the SPIR-V's, which are SDL_GPU's for Metal too: uniform block b is [[buffer(b)]], texture and
# sampler n are [[texture(n)]] and [[sampler(n)]]. MSL 2.3 is macOS 11's, the oldest the packages run on.
# tools/checks/metal_shaders.py checks the result.
MSL_KEPT = os.path.join(SRC, "gfx", "sdlgpu", "msl")
# (Direct3D's points are a pixel: Metal draws points of an undefined size unless the vertex shader writes one.)
MSL_OPTIONS = ["--msl", "--msl-version", "20300", "--msl-decoration-binding", "--msl-default-point-size", "1"]


def spirv_cross():
    return os.environ.get("SPIRV_CROSS") or vulkan_sdk_tool("spirv-cross") or shutil.which("spirv-cross")


def make_msl(tool, spirv, entry, vertex):
    """`spirv` (a file) as MSL text; None on an error (printed)."""
    r = subprocess.run([tool, spirv, *MSL_OPTIONS, "--entry", entry, "--stage", "vert" if vertex else "frag"],
                       capture_output=True, text=True)
    if r.returncode != 0 or not r.stdout:
        print("spirv-cross %s:\n%s" % (spirv, r.stdout + r.stderr))
        return None
    return r.stdout.replace("\r\n", "\n")


def stamped(folder, current):
    """Whether `folder`'s kept files are of the sources with the hash `current`."""
    stamp = os.path.join(folder, "stamp.txt")
    return os.path.exists(stamp) and open(stamp).read().strip() == current


def write_stamp(folder, current):
    with open(os.path.join(folder, "stamp.txt"), "w", newline="\n") as fh:
        fh.write(current + "\n")


def shader_sources_hash():
    h = hashlib.sha256()
    for f in sorted(os.listdir(SHADERS)):
        h.update(f.encode() + b"\0" + open(os.path.join(SHADERS, f), "rb").read().replace(b"\r\n", b"\n") + b"\0")
    return h.hexdigest()


def msl_hash(current):
    """The kept MSL's stamp: the sources' hash `current`, and spirv-cross's options."""
    return hashlib.sha256("\0".join([current, *MSL_OPTIONS]).encode()).hexdigest()


def add_code(lines, name, data):
    lines.append("inline const uint8_t %s[] = {%s};" % (name, ", ".join(str(b) for b in data) if data else "0"))
    lines.append("inline const size_t %sSize = %d;" % (name, len(data)))


def build_shaders(generated, force=False):
    """`generated`/sdlgpu_shaders.h (remade when a shader is newer, or with `force`); False on a compile error."""
    os.makedirs(generated, exist_ok=True)
    header = os.path.join(generated, "sdlgpu_shaders.h")
    sources = [os.path.join(SHADERS, f) for f in os.listdir(SHADERS)] if os.path.isdir(SHADERS) else []
    newest = max([os.path.getmtime(f) for f in sources + [os.path.abspath(__file__)]] or [0])
    if not force and os.path.exists(header) and os.path.getmtime(header) >= newest:
        return True
    compilers = [("Dxil", windows_sdk_dxc(), []), ("Spirv", vulkan_sdk_dxc(), ["-spirv", "-fspv-target-env=vulkan1.0"])]
    current = shader_sources_hash()
    kept = stamped(SPIRV_KEPT, current)
    if not compilers[1][1]:
        print("shaders: no dxc for SPIR-V (VULKAN_SDK, DXC, PATH): %s" % (
            "the kept SPIR-V (gfx/sdlgpu/spirv)" if kept else
            "the kept SPIR-V is of other shader sources, none used: SDL_GPU will not draw with Vulkan"))
    lines = ["// Generated by tools/shaders.py from src/gfx/sdlgpu/shaders: do not edit.", "#pragma once", "",
             "#include <cstddef>", "#include <cstdint>", ""]
    ok = True
    spirv = {}      # name: the file its SPIR-V is in
    for suffix, dxc, extra in compilers:
        for source, entry, profile, name in SHADER_ENTRIES:
            data = b""
            if dxc:
                out = os.path.join(generated, "%s%s.bin" % (name, suffix))
                # (fixed_function.hlsl: each entry point with its own stage alone, as OpenGL compiles it.)
                stage = (["-D", "VERTEX_STAGE" if profile.startswith("vs") else "PIXEL_STAGE"]
                         if source == "fixed_function.hlsl" else [])
                if name.startswith("kFixedFunctionPlainPS"):
                    stage += ["-D", "PLAIN_PIXELS=" + name[len("kFixedFunctionPlainPS"):]]
                r = subprocess.run([dxc, "-nologo", *extra, *stage, "-T", profile, "-E", entry, "-O3", "-Fo", out,
                                    os.path.join(SHADERS, source)], capture_output=True, text=True)
                if r.returncode != 0:
                    print("dxc %s %s:\n%s" % (source, entry, r.stdout + r.stderr))
                    ok = False
                    continue
                data = open(out, "rb").read()
                if suffix == "Spirv":
                    spirv[name] = out
                if suffix == "Spirv" and not kept:
                    os.makedirs(SPIRV_KEPT, exist_ok=True)
                    shutil.copyfile(out, os.path.join(SPIRV_KEPT, "%sSpirv.bin" % name))
            elif suffix == "Spirv" and kept:
                spirv[name] = os.path.join(SPIRV_KEPT, "%sSpirv.bin" % name)
                data = open(spirv[name], "rb").read()
            add_code(lines, name + suffix, data)
    # MSL, embedded on a Mac only: nothing else draws with Metal.
    msl_kept = stamped(MSL_KEPT, msl_hash(current))
    tool = None if msl_kept else spirv_cross()
    msl_made = ok and not msl_kept and tool and len(spirv) == len(SHADER_ENTRIES)
    if not msl_kept and not msl_made:
        print("%sshaders: the kept MSL (gfx/sdlgpu/msl) is of other shader sources or options and there is no spirv-cross "
              "(VULKAN_SDK, SPIRV_CROSS, PATH) or no SPIR-V to remake it: SDL_GPU will not draw with Metal"
              % ("WARNING: " if sys.platform == "darwin" else ""))
    made = {}       # (Written once all are made: an error leaves the kept files as they were.)
    for source, entry, profile, name in SHADER_ENTRIES:
        text = None
        path = os.path.join(MSL_KEPT, "%sMsl.metal" % name)
        if msl_made:
            text = make_msl(tool, spirv[name], entry, profile.startswith("vs"))
            if text is None:
                ok = False
                continue
            made[path] = text
        elif msl_kept:
            text = open(path, "rb").read().decode().replace("\r\n", "\n")
        add_code(lines, name + "Msl", text.encode() if text and sys.platform == "darwin" else b"")
    if ok and msl_made:
        os.makedirs(MSL_KEPT, exist_ok=True)
        for path, text in made.items():
            with open(path, "w", newline="\n") as fh:
                fh.write(text)
        write_stamp(MSL_KEPT, msl_hash(current))
        print("shaders: the kept MSL (gfx/sdlgpu/msl) remade for the changed sources or options: commit it")
    # The sources themselves, for the OpenGL driver to compile (a terminating 0).
    for source, name in (("fixed_function.hlsl", "kFixedFunctionSource"), ("present.hlsl", "kPresentSource"), ("occlusion.hlsl", "kOcclusionSource"),
                         ("resample.hlsl", "kResampleSource"),
                         ("bloom.hlsl", "kBloomSource")):
        text = open(os.path.join(SHADERS, source), "rb").read().replace(b"\r\n", b"\n") + b"\0"
        lines.append("inline const char %s[] = {%s};" % (name, ", ".join(str(c) for c in text)))
    if ok and compilers[1][1] and not kept:
        write_stamp(SPIRV_KEPT, current)
        print("shaders: the kept SPIR-V (gfx/sdlgpu/spirv) remade for the changed sources: commit it")
    if ok:
        open(header, "w").write("\n".join(lines) + "\n")
    return ok


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(0 if build_shaders(sys.argv[1], force=True) else 1)

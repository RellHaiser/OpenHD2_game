"""Checks the engine's shaders for Metal (ls3df/src/gfx/sdlgpu/msl, made by ls3df/tools/shaders.py): they are of the shader
sources in the tree, and each has the entry point and the bindings that the SDL_GPU backend loads it with, in the slots
the HLSL gives them. With --compile (a Mac with Xcode) Apple's compiler builds them too, for macOS 11.

Usage: python tools/checks/metal_shaders.py [--compile]

SDL_GPU's bindings for MSL: uniform block n is [[buffer(n)]], texture and sampler n are [[texture(n)]] and
[[sampler(n)]], and the vertex attributes are [[attribute(location)]] (SDL_CreateGPUShader's documentation).
Exit 1 when something is wrong.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "ls3df", "tools"))
import shaders  # noqa: E402

BACKEND = os.path.join(ROOT, "ls3df", "src", "gfx", "sdlgpu", "gfx_sdlgpu.cpp")


def loads():
    """What the backend's MakeDevice loads: name: (entry point, whether a vertex shader, samplers, uniform blocks)."""
    with open(BACKEND, encoding="utf-8") as fh:
        text = fh.read()
    slots = re.search(r"constexpr int kSamplerSlots = (\d+);", text).group(1)
    found = re.findall(r'shader\(SHADER_CODE\((\w+)\), "(\w+)", SDL_GPU_SHADERSTAGE_(VERTEX|FRAGMENT), (\w+)(?:, (\d+))?\)', text)
    return {name: (entry, stage == "VERTEX", int(samplers.replace("kSamplerSlots", slots)), int(blocks or 1))
            for name, entry, stage, samplers, blocks in found}


def declared(source):
    """The slots of the HLSL file `source`: {(kind, name): slot}, with the names that spirv-cross gives them."""
    with open(os.path.join(shaders.SHADERS, source), encoding="utf-8") as fh:
        text = fh.read()
    slots = {}
    for name, n in re.findall(r"\bTexture2D (\w+)\s*: register\(t(\d+)", text):
        slots["texture", name] = slots["sampler", name + "Smplr"] = int(n)
    for name, n in re.findall(r"^(?:cbuffer (?=\w+ :)|BLOCK\()(\w+)(?: : register\(|, )b(\d+)", text, re.M):
        slots["buffer", name] = int(n)
    return slots


def check(text, slots, entry, vertex, samplers, blocks):
    """What is wrong with one shader's MSL; `slots`: its source's."""
    wrong = []
    head = re.search(r"^(vertex|fragment) .*\b%s\((.*)\)$" % entry, text, re.M)
    if not head or (head.group(1) == "vertex") != vertex:
        return ["no %s function %s" % ("vertex" if vertex else "fragment", entry)]
    for kind, count in (("buffer", blocks), ("texture", samplers), ("sampler", samplers)):
        for name, n in re.findall(r"(\w+) \[\[%s\((\d+)\)\]\]" % kind, head.group(2)):
            if int(n) >= count:
                wrong.append("%s %s, of %d" % (kind, n, count))
            if slots.get((kind, name)) != int(n):
                wrong.append("%s %s in slot %s, the HLSL's is %s" % (kind, name, n, slots.get((kind, name))))
    # (Data spirv-cross wants beside the shader's own: nothing would bind it.)
    wrong += ["takes %s" % n for n in re.findall(r"\b(spv\w+) \[\[(?:buffer|texture)", head.group(2))]
    if vertex and "[[point_size]]" not in text:
        wrong.append("no point size")
    return wrong


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--compile", action="store_true", help="with Apple's compiler too")
    args = ap.parse_args()
    failed = 0
    if args.compile and subprocess.run(["xcrun", "-sdk", "macosx", "--find", "metal"], capture_output=True).returncode:
        print("no Metal compiler here (Xcode's; from Xcode 26 on: xcodebuild -downloadComponent MetalToolchain): NOT COMPILED")
        args.compile = False
        failed += 1
    if not shaders.stamped(shaders.MSL_KEPT, shaders.msl_hash(shaders.shader_sources_hash())):
        print("the kept MSL is not of the tree's shader sources and options: build with spirv-cross installed (ls3df/tools/shaders.py)")
        failed += 1
    loaded = loads()
    for source, entry, _, name in shaders.SHADER_ENTRIES:
        path = os.path.join(shaders.MSL_KEPT, "%sMsl.metal" % name)
        if name not in loaded or loaded[name][0] != entry:
            wrong = ["the backend does not load it as %s" % entry]
        elif not os.path.exists(path):
            wrong = ["missing"]
        else:
            with open(path, encoding="utf-8") as fh:
                wrong = check(fh.read(), declared(source), *loaded[name])
        if not wrong and args.compile:
            r = subprocess.run(["xcrun", "-sdk", "macosx", "metal", "-std=macos-metal2.3", "-c", path, "-o", os.devnull],
                               capture_output=True, text=True)
            print(r.stdout + r.stderr, end="")
            if r.returncode:
                wrong = ["does not compile"]
        print("%s: %s" % (name, ", ".join(wrong) or "ok"))
        failed += bool(wrong)
    print("metal_shaders: %s" % ("%d failed" % failed if failed else "passed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

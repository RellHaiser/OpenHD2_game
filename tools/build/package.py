"""Gathers a build of the game into one folder and an archive, to be copied into an installed game's folder
(phase 3's packaging: a tarball first; the Windows release's 7z).

Usage: python tools/build/package.py BUILD [--bundle DIR] [--server-only] [--out DIR]

    BUILD       a CMake build folder with everything built: build/windows-x86-clang, build/linux-gcc...
    --bundle DIR  libraries to bring along (below).
    --server-only  the dedicated server alone (HD2DS_Port, libls3drf.so, librw_data.so): the systems where only the
                server has been tried (FreeBSD). The folder and tarball are hd2-port-server-<os>-<arch>.
    --out DIR   where the folder and the archive go (default: BUILD/package).

Windows, 32-bit only (the Windows release is build/windows-x86-clang's):

    HD2_Port.exe, LS3DF.dll and rw_data.dll (the original's exports and ordinals, and the Mods folder: it replaces the
    game's), each with its PDB, in hd2-port-windows-x86.7z (.zip without 7-Zip). --bundle DIR adds DIR's *.dll and its
    licenses folder: the DLLs LS3DF's optional backends load (SDL3, OpenAL Soft, FFmpeg; see windows_bundle.py). The
    game's own binkw32.dll and vorbisfile.dll are used.

Other systems:

    The game (HD2_Port), the server (HD2DS_Port) and the shared libraries they link (libls3df.so, libls3drf.so,
    librw_data.so), in hd2-port-<os>-<arch>.tar.gz. The executables find those beside themselves ($ORIGIN rpath), and
    LS3DF loads SDL3, OpenAL Soft and FFmpeg from beside the executable before the system's: --bundle DIR copies DIR's
    shared libraries (*.so*, links kept as links) in with them, for the systems that have no such versions of their own.
"""
import argparse
import glob
import os
import platform
import shutil
import struct
import subprocess
import sys
import tarfile

WINDOWS_FILES = ["HD2_Port.exe", "HD2_Port.pdb", "LS3DF.dll", "LS3DF.pdb", "rw_data.dll", "rw_data.pdb"]
# (The libraries' names without lib and .so or .dylib.)
EXECUTABLES, LIBRARIES = ["HD2_Port", "HD2DS_Port"], ["ls3df", "ls3drf", "rw_data"]
SERVER_EXECUTABLES, SERVER_LIBRARIES = ["HD2DS_Port"], ["ls3drf", "rw_data"]
README = """\
Hidden & Dangerous 2: Sabre Squadron, the port ({os}, {arch})

Copy every file here into an installed game's folder (the one with HD2_SabreSquadron.exe and its
Maps, Missions and *.dta files), then run ./HD2_Port there, or ./HD2DS_Port -c ServerConfigs/<file>.cfg
for the dedicated server. The settings go to settings.ini in that folder (if it can be written; otherwise
$XDG_DATA_HOME/HD2SabreSquadron, else ~/.local/share/HD2SabreSquadron).

Needed from the system: libvorbisfile (libvorbisfile3), OpenAL Soft (libopenal1), and a Vulkan or
OpenGL 3.3 driver. SDL3 3.x and FFmpeg 7 are here when the package brings them ({bundled}).
Mods: every .dta archive in a Mods folder beside the executable is mounted ahead of the game's own, so its
files replace the game's (Mods/load_order.txt sets the order; RW_DATA_MODS_DIR names another folder).
"""
README_SERVER = """\
Hidden & Dangerous 2: Sabre Squadron, the port's dedicated server ({os}, {arch})

Copy every file here into a folder with an installed game's data (its Maps, Missions, ServerConfigs and *.dta
files: real copies, not links), then run ./HD2DS_Port -c ServerConfigs/<file>.cfg there.

Only the dedicated server is packaged for this system: the game itself has not been tried on it yet.
Mods: every .dta archive in a Mods folder beside the executable is mounted ahead of the game's own, so its
files replace the game's (Mods/load_order.txt sets the order; RW_DATA_MODS_DIR names another folder).
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("build", metavar="BUILD")
    ap.add_argument("--bundle", metavar="DIR")
    ap.add_argument("--server-only", action="store_true")
    ap.add_argument("--out", metavar="DIR")
    args = ap.parse_args()
    out = args.out or os.path.join(args.build, "package")
    if os.name == "nt":
        if args.server_only:
            sys.exit("package: --server-only is for the other systems")
        return package_windows(args.build, out, args.bundle)
    executables, libraries = (SERVER_EXECUTABLES, SERVER_LIBRARIES) if args.server_only else (EXECUTABLES, LIBRARIES)
    suffix = ".dylib" if sys.platform == "darwin" else ".so"
    files = built(args.build, executables + ["lib" + name + suffix for name in libraries])
    osname = platform.system().lower()          # linux, darwin, freebsd
    arch = "arm64" if platform.machine().lower() in ("arm64", "aarch64") else "x64"
    stem = "hd2-port-%s%s-%s" % ("server-" if args.server_only else "", osname, arch)
    folder = os.path.join(out, stem)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    for f in files:
        shutil.copy2(f, folder)
    bundled = []
    if args.bundle:
        for f in sorted(glob.glob(os.path.join(args.bundle, "*.so*")) + glob.glob(os.path.join(args.bundle, "*.dylib"))):
            dst = os.path.join(folder, os.path.basename(f))
            if os.path.islink(f):
                os.symlink(os.readlink(f), dst)
            else:
                shutil.copy2(f, dst)
            bundled.append(os.path.basename(f))
    with open(os.path.join(folder, "README-port.txt"), "w", newline="\n") as fh:
        if args.server_only:
            fh.write(README_SERVER.format(os=osname, arch=arch))
        else:
            fh.write(README.format(os=osname, arch=arch, bundled=", ".join(bundled) if bundled else "none bundled"))
    tarball = os.path.join(out, stem + ".tar.gz")
    with tarfile.open(tarball, "w:gz") as tar:
        tar.add(folder, arcname=stem)
    for name in sorted(os.listdir(folder)):
        print("  %s" % name)
    print("package:", tarball)
    return 0


def built(build, names):
    """The paths of `names` in the build's bin folder; stops when one is not there."""
    files = [os.path.join(build, "bin", name) for name in names]
    missing = [f for f in files if not os.path.exists(f)]
    if missing:
        sys.exit("package: not built: " + ", ".join(missing))
    return files


def is_x86(exe):
    """Whether a Windows executable is a 32-bit x86 one."""
    with open(exe, "rb") as f:
        header = f.read(4096)
    return struct.unpack_from("<H", header, struct.unpack_from("<I", header, 0x3C)[0] + 4)[0] == 0x14C


def package_windows(build, out, bundle=None):
    """The Windows release's files (see the docstring) in a folder and a .7z (a .zip without 7-Zip)."""
    files = built(build, WINDOWS_FILES)
    if not is_x86(files[0]):
        sys.exit("package: %s is not a 32-bit build, the only one packaged for Windows" % files[0])
    stem = "hd2-port-windows-x86"
    folder = os.path.join(out, stem)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    for f in files:
        shutil.copy2(f, folder)
    if bundle:
        dlls = sorted(glob.glob(os.path.join(bundle, "*.dll")))
        if not dlls:
            print("package: no DLLs in", bundle)
            return 1
        for f in dlls:
            shutil.copy2(f, folder)
        if os.path.isdir(os.path.join(bundle, "licenses")):
            shutil.copytree(os.path.join(bundle, "licenses"), os.path.join(folder, "licenses"))
    sevenzip = shutil.which("7z") or shutil.which("7z.exe")
    if sevenzip:
        archive = os.path.join(out, stem + ".7z")
        if os.path.exists(archive):
            os.remove(archive)
        subprocess.run([sevenzip, "a", "-t7z", "-mx=9", "-bd", archive, os.path.join(folder, "*")],
                       check=True, stdout=subprocess.DEVNULL)
    else:
        archive = shutil.make_archive(os.path.join(out, stem), "zip", folder)
    for name in sorted(os.listdir(folder)):
        print("  %s" % name)
    print("package:", archive)
    return 0


if __name__ == "__main__":
    sys.exit(main())

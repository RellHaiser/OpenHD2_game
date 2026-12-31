"""Gathers a build of the game into one folder and an archive, to be copied into an installed game's folder
(phase 3's packaging: a tarball first; the Windows release's 7z).

Usage: python tools/build/package.py BUILD [--bundle DIR] [--server-only] [--out DIR]

    BUILD       a CMake build folder with everything built: build/windows-x86-clang, build/linux...
    --bundle DIR  libraries to bring along (below).
    --server-only  the dedicated server alone (OpenHD2DS, libls3drf.so, librw_data.so, hd2mod): the systems where only the
                server has been tried (FreeBSD). The folder and tarball are OpenHD2-server-<os>-<arch>.
    --out DIR   where the folder and the archive go (default: BUILD/package).

Every archive has its files at the top, without a folder around them: players extract it into the game's folder. Each has
the data tables (data/tables) in Tables/OpenHD2. The programs have those and the texts (data/texts) built in as well. hd2mod is
the tool for those who make mods (tools/hd2mod), which needs rw_data's library beside it.

Windows (the release is build/windows-x64-clang's; the 32-bit packages, build/windows-x86-clang's, are only made by hand):

    The game (OpenHD2.exe), the server (OpenHD2DS.exe), LS3DF.dll, LS3DRF.dll and rw_data.dll (the original's exports
    and ordinals, and the Mods folder: these three replace the game's) and hd2mod.exe, in OpenHD2-windows-<arch>.7z (.zip without
    7-Zip). Their PDBs are in an archive of their own for x64, OpenHD2-windows-x64-symbols, and in x86's package.
    --bundle DIR adds DIR's *.dll and its licenses folder: the DLLs LS3DF's optional backends load (SDL3, OpenAL Soft,
    FFmpeg; see windows_bundle.py). x86 uses the game's own binkw32.dll and vorbisfile.dll, which are 32-bit: x64 needs
    none of the game's. Every file must be for the package's architecture.

Other systems:

    The game (OpenHD2), the server (OpenHD2DS), hd2mod and the shared libraries they link (libls3df.so, libls3drf.so,
    librw_data.so), in OpenHD2-<os>-<arch>.tar.gz. The executables find those beside themselves ($ORIGIN rpath), and
    LS3DF loads SDL3, OpenAL Soft and FFmpeg from beside the executable before the system's: --bundle DIR copies DIR's
    shared libraries (*.so*, links kept as links) in with them, for the systems that have no such versions of their own.

macOS:

    The same files (.dylib) for the build's architecture, in OpenHD2-macos-arm64.tar.gz or -x64. It needs --bundle DIR
    (macos_bundle.sh): nothing in the package may come from Homebrew, which players do not have. Every file is checked for
    that and for its architecture, and signed ad hoc, which Apple silicon asks of all code.

Every package has THIRD-PARTY-NOTICES.txt: the notices, and after them the licence texts of all third-party code in the
package, from the bundle's and the repository's licenses folders and that of STATIC_LIBS_DIR, the build's folder of the
libraries inside LS3DF (static_libs.py). It is not made when one is missing (third_party.py): so x64, Linux and macOS
packages need a build with STATIC_LIBS_DIR.
tools/checks/check_package.py has the list of every package's files, and checks them.
"""
import argparse
import glob
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import tarfile

import third_party

WINDOWS_FILES = ["OpenHD2.exe", "OpenHD2DS.exe", "LS3DF.dll", "LS3DRF.dll", "rw_data.dll", "hd2mod.exe"]
WINDOWS_PDBS = [os.path.splitext(name)[0] + ".pdb" for name in WINDOWS_FILES]
# (The libraries' names without lib and .so or .dylib.)
EXECUTABLES, LIBRARIES = ["OpenHD2", "OpenHD2DS", "hd2mod"], ["ls3df", "ls3drf", "rw_data"]
SERVER_EXECUTABLES, SERVER_LIBRARIES = ["OpenHD2DS", "hd2mod"], ["ls3drf", "rw_data"]
README = """\
Hidden & Dangerous 2: Sabre Squadron, the port ({os}, {arch})

Extract this package into an installed game's folder (the one with HD2_SabreSquadron.exe and its
Maps, Missions and *.dta files), then run ./OpenHD2 there, or ./OpenHD2DS -c ServerConfigs/<file>.cfg
for the dedicated server. The settings go to settings.ini in that folder (if it can be written; otherwise
$XDG_DATA_HOME/HD2SabreSquadron, else ~/.local/share/HD2SabreSquadron).

Needed from the system: OpenAL Soft (libopenal1), and a Vulkan or OpenGL 3.3 driver. FFmpeg 7 is here when the
package brings it ({bundled}).
Mods: every .dta archive or unpacked folder in a Mods folder beside the executable goes before the game's own
archives, so its files replace the game's (Mods/load_order.txt sets the order; RW_DATA_MODS_DIR names another folder).
./hd2mod is for those who make mods: it converts, checks and packs them, and shows what each one changes.

Third-party code and its licences: THIRD-PARTY-NOTICES.txt.
"""
README_MACOS = """\
Hidden & Dangerous 2: Sabre Squadron, the port (macOS, {arch})

For {macs}, macOS {minimum} or later.

Extract this package into a copy of an installed game's folder (the one with HD2_SabreSquadron.exe and its Maps, Missions
and *.dta files). The build is not signed by an Apple developer, so macOS blocks it when a browser downloaded it. In
Terminal, in that folder, allow it once:

    xattr -dr com.apple.quarantine .

Then run ./OpenHD2 there (./OpenHD2 -window for a window), or ./OpenHD2DS -c ServerConfigs/<file>.cfg for the dedicated
server. The settings go to settings.ini in that folder (if it can be written; otherwise ~/Library/Application
Support/HD2SabreSquadron). Everything else it needs is here: {bundled}.

When something goes wrong, please send log.txt, OpenHD2.RPT (after a crash) and what Terminal showed.

Mods: every .dta archive or unpacked folder in a Mods folder beside the executable goes before the game's own
archives, so its files replace the game's (Mods/load_order.txt sets the order; RW_DATA_MODS_DIR names another folder).
./hd2mod is for those who make mods: it converts, checks and packs them, and shows what each one changes.

Third-party code and its licences: THIRD-PARTY-NOTICES.txt.
"""
README_SERVER = """\
Hidden & Dangerous 2: Sabre Squadron, the port's dedicated server ({os}, {arch})

Extract this package into a folder with an installed game's data (its Maps, Missions, ServerConfigs and *.dta
files: real copies, not links), then run ./OpenHD2DS -c ServerConfigs/<file>.cfg there.

Only the dedicated server is packaged for this system: the game itself has not been tried on it yet.
Mods: every .dta archive or unpacked folder in a Mods folder beside the executable goes before the game's own
archives, so its files replace the game's (Mods/load_order.txt sets the order; RW_DATA_MODS_DIR names another folder).
./hd2mod is for those who make mods: it converts, checks and packs them, and shows what each one changes.

Third-party code and its licences: THIRD-PARTY-NOTICES.txt.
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
    macos = sys.platform == "darwin"
    if macos and not args.bundle:
        sys.exit("package: a macOS package needs --bundle (macos_bundle.sh)")
    osname = "macos" if macos else platform.system().lower()          # linux, freebsd
    # (macOS: the build's, which need not be this Mac's.)
    machine = output("lipo", "-archs", files[0]).strip() if macos else platform.machine().lower()
    arch = "arm64" if machine in ("arm64", "aarch64") else "x64"
    stem = "OpenHD2-%s%s-%s" % ("server-" if args.server_only else "", osname, arch)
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
    if macos:
        minimum = finish_macos(folder, machine)
    add_licenses(folder, args.build, args.bundle)
    add_tables(folder)
    with open(os.path.join(folder, "README-port.txt"), "w", newline="\n") as fh:
        if args.server_only:
            fh.write(README_SERVER.format(os=osname, arch=arch))
        elif macos:
            fh.write(README_MACOS.format(arch=arch, bundled=", ".join(bundled), minimum=minimum,
                                         macs="Macs with Apple silicon" if arch == "arm64" else "Intel Macs"))
        else:
            fh.write(README.format(os=osname, arch=arch, bundled=", ".join(bundled) if bundled else "none bundled"))
    tarball = write_tarball(out, stem, folder)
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


def output(*command):
    """What a command prints; stops when it fails."""
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout


def finish_macos(folder, machine):
    """Checks every binary of a macOS package and signs it ad hoc. The oldest macOS the executables run on."""
    minimum = {}
    for name in sorted(os.listdir(folder)):
        path = os.path.join(folder, name)
        if not os.path.isfile(path):
            continue
        archs = output("lipo", "-archs", path).strip()
        if archs != machine:
            sys.exit("package: %s is for %s, not %s" % (name, archs, machine))
        # The libraries it loads (the first line is the file's name): macOS' own, or the package's.
        for line in output("otool", "-L", path).splitlines()[1:]:
            library = line.split(" (")[0].strip()
            if library.startswith(("/usr/lib/", "/System/")):
                continue
            if not library.startswith("@") or not os.path.exists(os.path.join(folder, os.path.basename(library))):
                sys.exit("package: %s loads %s, which is not in the package" % (name, library))
        minimum[name] = re.search(r"minos ([0-9.]+)", output("vtool", "-show-build", path)).group(1)
        subprocess.run(["codesign", "--force", "--sign", "-", path], check=True)
    version = {name: tuple(int(n) for n in m.split(".")) for name, m in minimum.items()}
    newer = [name for name in version if version[name] > version["OpenHD2DS"]]
    if newer:
        sys.exit("package: they need a newer macOS than OpenHD2DS's %s: %s" % (minimum["OpenHD2DS"], ", ".join(newer)))
    return minimum["OpenHD2DS"]


def static_libs(build):
    """The folder of the libraries linked into the build's LS3DF (static_libs.py), from its CMake cache; None without."""
    cache = os.path.join(build, "CMakeCache.txt")
    if not os.path.exists(cache):
        return None
    with open(cache, encoding="utf-8", errors="replace") as fh:
        found = re.search(r"^STATIC_LIBS_DIR:\w+=(.+)$", fh.read(), re.M)
    folder = found and found.group(1).strip()
    if folder and not os.path.isdir(folder):
        sys.exit("package: the build's STATIC_LIBS_DIR, %s, is not there any more: its licences are needed" % folder)
    return folder


def add_licenses(folder, build, bundle, windows=False, x86=False):
    """THIRD-PARTY-NOTICES.txt: the notices, then the licence of all third-party code in the package's `folder`, each text
    from the bundle or the repository."""
    sources = [third_party.KEPT] + [os.path.join(d, "licenses") for d in (bundle, static_libs(build)) if d]
    names = third_party.needed(sorted(os.listdir(folder)), windows, x86)
    with open(third_party.NOTICES, encoding="utf-8") as fh:
        text = fh.read()
    for name in names:
        found = [os.path.join(d, name) for d in sources if os.path.exists(os.path.join(d, name))]
        if not found:
            sys.exit("package: no licenses/%s in %s%s" % (name, " or ".join(sources), ": build with STATIC_LIBS_DIR "
                     "(tools/build/static_libs.py)" if name in third_party.IN_LS3DF else ""))
        with open(found[0], encoding="utf-8") as fh:
            text += third_party.heading(name) + fh.read().strip("\n") + "\n"
    with open(os.path.join(folder, "THIRD-PARTY-NOTICES.txt"), "w", encoding="utf-8") as fh:
        fh.write(text)


def add_tables(folder):
    """The data tables (docs/Data_Tables.md), where the game looks for them. After add_licenses, which knows no folder."""
    target = os.path.join(folder, "Tables", "OpenHD2")
    os.makedirs(target)
    for f in sorted(glob.glob(os.path.join(third_party.ROOT, "data", "tables", "*.toml"))):
        shutil.copy2(f, target)


def windows_arch(binary):
    """The architecture of a Windows executable or DLL: x86, x64, or another one's machine number."""
    with open(binary, "rb") as f:
        header = f.read(4096)
    machine = struct.unpack_from("<H", header, struct.unpack_from("<I", header, 0x3C)[0] + 4)[0]
    return {0x14C: "x86", 0x8664: "x64"}.get(machine, "machine 0x%X" % machine)


def write_tarball(out, stem, folder):
    """The files of `folder` in OUT/STEM.tar.gz, without the folder itself, as in write_archive. Its path."""
    tarball = os.path.join(out, stem + ".tar.gz")
    with tarfile.open(tarball, "w:gz") as tar:
        # (Each by its name, not the folder as ".": tar would give its date and rights to the folder it extracts into.)
        for name in sorted(os.listdir(folder)):
            tar.add(os.path.join(folder, name), arcname=name)
    return tarball


def write_archive(out, stem, folder):
    """The files of `folder` in OUT/STEM.7z (a .zip without 7-Zip), without the folder itself: they are extracted into the
    game's folder. Its path."""
    sevenzip = shutil.which("7z") or shutil.which("7z.exe")
    if not sevenzip:
        return shutil.make_archive(os.path.join(out, stem), "zip", folder)
    archive = os.path.abspath(os.path.join(out, stem + ".7z"))
    if os.path.exists(archive):
        os.remove(archive)
    # (In the folder: 7-Zip keeps the folders of a path like build\x\*.)
    subprocess.run([sevenzip, "a", "-t7z", "-mx=9", "-bd", archive, "*"], cwd=folder, check=True, stdout=subprocess.DEVNULL)
    listed = re.findall(r"^Path = (.+)$", output(sevenzip, "l", "-ba", "-slt", archive), re.M)
    wanted = [os.path.relpath(os.path.join(d, name), folder) for d, folders, names in os.walk(folder) for name in folders + names]
    if sorted(listed) != sorted(wanted):
        sys.exit("package: %s has other files than %s: %s" % (archive, folder, sorted(set(listed) ^ set(wanted))[:5]))
    return archive


def package_windows(build, out, bundle=None):
    """The Windows release's files (see the docstring) in a folder and a .7z (a .zip without 7-Zip), x64's PDBs in another."""
    files, pdbs = built(build, WINDOWS_FILES), built(build, WINDOWS_PDBS)
    arch = windows_arch(files[0])
    if arch not in ("x86", "x64"):
        sys.exit("package: %s is for %s, which is not packaged" % (files[0], arch))
    stem = "OpenHD2-windows-" + arch
    folder = os.path.join(out, stem)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    for f in files + (pdbs if arch == "x86" else []):
        shutil.copy2(f, folder)
    if bundle:
        dlls = sorted(glob.glob(os.path.join(bundle, "*.dll")))
        if not dlls:
            print("package: no DLLs in", bundle)
            return 1
        for f in dlls:
            shutil.copy2(f, folder)
    add_licenses(folder, build, bundle, windows=True, x86=arch == "x86")
    add_tables(folder)
    for name in sorted(os.listdir(folder)):
        if name.lower().endswith((".exe", ".dll")) and windows_arch(os.path.join(folder, name)) != arch:
            sys.exit("package: %s is for %s, not %s" % (name, windows_arch(os.path.join(folder, name)), arch))
    archives = [(stem, folder)]
    if arch == "x64":
        symbols = os.path.join(out, stem + "-symbols")
        shutil.rmtree(symbols, ignore_errors=True)
        os.makedirs(symbols)
        for f in pdbs:
            shutil.copy2(f, symbols)
        archives.append((stem + "-symbols", symbols))
    for name, files_in in archives:
        archive = write_archive(out, name, files_in)
        for f in sorted(os.listdir(files_in)):
            print("  %s" % f)
        print("package:", archive)
    return 0


if __name__ == "__main__":
    sys.exit(main())

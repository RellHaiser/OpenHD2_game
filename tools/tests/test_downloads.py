"""The update file and the symbols' links that tools/build/downloads.py makes, and tools/build/check_tag.py's answers. ctest runs it."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build"))
sys.dont_write_bytecode = True
import check_tag   # noqa: E402
import downloads   # noqa: E402

failed = 0


def check(what, got, expected):
    global failed
    print("%s %s: %s" % ("ok    " if got == expected else "FAILED", what, got))
    failed += got != expected


def release(tag, day, draft=False, prerelease=False, packages=("windows-x64.7z", "linux-x64.tar.gz")):
    return {"tag_name": tag, "published_at": "2027-01-%02dT00:00:00Z" % day, "draft": draft, "prerelease": prerelease,
            "assets": [{"name": "OpenHD2-%s-%s" % (tag, p), "browser_download_url": "%s/%s" % (tag, p)} for p in packages] + [{"name": "SHA256SUMS.txt"}]}


def main():
    made = downloads.updates([
        release("v1.14", 5), release("v1.13.2", 9),                 # (a fix for the older version, later)
        release("v1.15", 10, draft=True), release("v1.16", 11, prerelease=True), release("v0.0.0-test", 12),
        release("v1.12.9", 1), release("v1.12.10", 2, packages=("windows-x64.7z", "server-freebsd-x64.tar.gz")),
        release("v2027-01-20-1.12", 20)])
    check("the full game's", made["releases"]["full"],
          {"version": "1.14", "tag": "v1.14", "packages": ["windows-x64", "linux-x64"]})
    check("the 1.12-compatible build's", made["releases"]["1.12-compatible"],
          {"version": "1.12.10", "tag": "v1.12.10", "packages": ["windows-x64"]})
    check("the format", made["format"], 1)
    check("no releases", downloads.updates([]), {"format": 1, "releases": {}})

    with_symbols = ("windows-x64.7z", "windows-x64-symbols.7z")
    check("the symbols are no package", downloads.updates([release("v1.14", 5, packages=with_symbols[1:])])["releases"]["full"]["packages"], [])
    check("the package's link is not the symbols'", "v1.14/windows-x64.7z" in downloads.cell(
        dict(release("v1.14", 5), assets=[{"name": "OpenHD2-v1.14-" + p, "browser_download_url": "v1.14/" + p, "size": 1}
                                          for p in reversed(with_symbols)]), "windows-x64.7z"), True)
    check("the symbols' link", downloads.symbols([release("v1.14", 5, packages=with_symbols), release("v1.12.3", 6)]),
          "[v1.14](v1.14/windows-x64-symbols.7z)")
    check("  of both builds", downloads.symbols([release("v1.14", 5, packages=with_symbols), release("v1.12.3", 6, packages=with_symbols)]),
          "[v1.14](v1.14/windows-x64-symbols.7z), [v1.12.3 (1.12-compatible)](v1.12.3/windows-x64-symbols.7z)")
    check("  without any", downloads.symbols([release("v1.13.1", 5)]), "in the package itself, up to v1.13.1")

    check("v1.13", downloads.version_of("v1.13"), (1, 13, 0))
    for tag in ("1.13", "v1", "v1.13-rc1", "v1.13.1.2", "v2026-12-17-1.12"):
        check(tag, downloads.version_of(tag), None)

    for tag, compat, version, right in (("v1.14", False, (1, 14, 0), True), ("v1.14.1", False, (1, 14, 1), True),
                                        ("v1.14.1", False, (1, 14, 0), False), ("v1.12.3", True, (1, 12, 3), True),
                                        ("v1.12.3", False, (1, 14, 0), False), ("v1.14", True, (1, 12, 3), False),
                                        ("v2026-12-17-1.12", True, (1, 12, 3), True), ("v0.0.0-test", False, (1, 14, 0), True)):
        check("tag %s on %d.%d.%d" % ((tag,) + version), check_tag.problem(tag, compat, version) is None, right)
    compat, version = check_tag.code_version()
    check("this code's own tag", check_tag.problem("v%d.%d.%d" % version, compat, version), None)
    print("%d failed" % failed)
    return failed != 0


if __name__ == "__main__":
    sys.exit(main())

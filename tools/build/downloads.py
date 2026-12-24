"""Fills the README's download table from the repository's GitHub releases: the newest release, and the newest one of the
1.12-compatible build (a tag that starts with v1.12. or ends in -1.12, on the 1.12-compatible branch). downloads.yml runs
it when a release is published.

Usage: python tools/build/downloads.py [--repo OWNER/NAME] [--releases FILE] [--readme FILE]

--releases takes the releases from a JSON file (the API's list) instead of asking GitHub with gh. Drafts do not count, and
a pre-release only while there is no other. What is between the README's downloads markers is replaced.
"""
import argparse
import datetime
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BEGIN = "<!-- downloads: made by tools/build/downloads.py, do not edit -->"
END = "<!-- /downloads -->"
PREFIX_112, SUFFIX_112 = "v1.12.", "-1.12"
BADGE = '<img alt="%s" src="https://img.shields.io/badge/%s-%s?style=flat-square%s">'
# The table's rows: (system, its badge's colour and logo, a note, the end of its package's name for x64, for arm64).
SYSTEMS = (("Windows", "0078D6", "", "", "windows-x64.7z", None),
           ("Linux", "FCC624", "&logo=linux&logoColor=black", "", "linux-x64.tar.gz", "linux-arm64.tar.gz"),
           ("macOS", "333333", "&logo=apple&logoColor=white", "11 or later", "macos-x64.tar.gz", "macos-arm64.tar.gz"),
           ("FreeBSD", "AB2B28", "&logo=freebsd&logoColor=white", "server", "server-freebsd-x64.tar.gz", None))
MONTHS = ("January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November",
          "December")


def is_compat(tag):
    """Whether a tag is the 1.12-compatible build's: its version (v1.12.1), or a date's with the suffix."""
    return tag.startswith(PREFIX_112) or tag.endswith(SUFFIX_112)


def newest(releases, compat):
    """The newest published release of the 1.12-compatible build (`compat`) or of the other; None without one."""
    found = [r for r in releases if not r["draft"] and is_compat(r["tag_name"]) == compat]
    found = [r for r in found if not r["prerelease"]] or found
    return max(found, key=lambda r: r["published_at"], default=None)


def cell(release, end):
    """A package's link with its size; `end` None: there is never one for this system."""
    text = "–" if not end else "not built" if release else "soon"
    if end and release:
        for a in release["assets"]:
            if a["name"].endswith(end):
                # (MB as GitHub's own list of a release's files counts them.)
                text = '<a href="%s"><b>⬇&nbsp;%.1f&nbsp;MB</b></a>' % (a["browser_download_url"], a["size"] / 1048576)
    return '<td align="center">%s</td>' % text


def head(name, release):
    if not release:
        return '<th colspan="2">%s<br><sub>no release yet</sub></th>' % name
    day = datetime.date.fromisoformat(release["published_at"][:10])
    return '<th colspan="2">%s <a href="%s">%s</a><br><sub>%d %s %d%s</sub></th>' % (
        name, release["html_url"], release["tag_name"].removesuffix(SUFFIX_112), day.day, MONTHS[day.month - 1], day.year,
        ", pre-release" if release["prerelease"] else "")


def downloads(releases, repo):
    """The README's lines between the markers."""
    url = "https://github.com/%s" % repo
    full, compat = newest(releases, False), newest(releases, True)
    lines = ["<table>",
             '<tr><th rowspan="2" width="180" align="left">System</th>%s%s</tr>' % (head("OpenHD2", full),
                                                                                   head("1.12-compatible", compat)),
             "<tr>%s</tr>" % ('<th width="160">x64</th><th width="160">arm64</th>' * 2)]
    for name, colour, logo, note, x64, arm64 in SYSTEMS:
        lines += ["<tr>", "<td>%s%s</td>" % (BADGE % (name, name, colour, logo), " <sub>%s</sub>" % note if note else "")]
        lines += [cell(release, end) for release in (full, compat) for end in (x64, arm64)] + ["</tr>"]
    lines += ["</table>", ""]
    if not full:
        lines += ["Until the first release, take a package from the newest build of `main`, for "
                  "[Windows, Linux and FreeBSD](%s/actions/workflows/build.yml?query=branch%%3Amain) or "
                  "[macOS](%s/actions/workflows/macos.yml?query=branch%%3Amain): it needs a GitHub account." % (url, url), ""]
    return lines + ["The **1.12-compatible** build is for playing with the original game: on original servers, and with original "
                    "players on yours. It leaves out some features "
                    "([which ones](%s/blob/1.12-compatible/docs/1.12_Compatible_Build.md))." % url, ""]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY") or "RellHaiser/OpenHD2_game")
    ap.add_argument("--releases", metavar="FILE")
    ap.add_argument("--readme", metavar="FILE", default=os.path.join(ROOT, "README.md"))
    args = ap.parse_args()
    if args.releases:
        with open(args.releases, encoding="utf-8") as fh:
            releases = json.load(fh)
    else:
        releases = json.loads(subprocess.run(["gh", "api", "repos/%s/releases?per_page=100" % args.repo], check=True,
                                             capture_output=True).stdout)
    with open(args.readme, encoding="utf-8", newline="") as fh:
        text = fh.read()
    end = "\r\n" if "\r\n" in text else "\n"
    made = end.join([BEGIN, ""] + downloads(releases, args.repo) + [END])
    new, count = re.subn("%s.*?%s" % (re.escape(BEGIN), re.escape(END)), lambda _: made, text, flags=re.S)
    if count != 1:
        raise SystemExit("downloads: %s has %d pairs of downloads markers, not one" % (args.readme, count))
    if new != text:
        with open(args.readme, "w", encoding="utf-8", newline="") as fh:
            fh.write(new)
    print("downloads: the README is %s" % ("changed" if new != text else "as it was"))


if __name__ == "__main__":
    main()

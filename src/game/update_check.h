// (Port) Is there a newer version of the game? Asked once, when it starts ([Game] UpdateCheck, on by default): a thread
// fetches updates.json, a small file on GitHub Pages with the newest version of each build (tools/build/downloads.py
// makes it, .github/workflows/updates.yml publishes it), and the main menu then asks the player whether to open the
// release's page in the browser. The game never waits for it and downloads nothing else, and offline
// it says nothing. The player's "no" is kept ([Game] UpdateSkipped): that version is not offered again.
//
// The file (`format` goes up only when this reader could not read it any more; members it does not know are passed over):
//
//   {"format": 1, "releases": {"full": {"version": "1.14", "tag": "v1.14", "packages": ["windows-x64", ...]},
//                              "1.12-compatible": {...}}}
//
// Each build looks at its own line only (game/compat_112.h), and at a release that has a package for its system.
//
// HD2_UPDATE_FILE in the environment names a file to read in place of the one on the Internet: for trying it out.
//
// Portable builds' client only: the 32-bit reference build has no settings.ini and no row in the options for it, and a
// server has nobody to ask.
#pragma once

#include <string>

#include "ls3d/win_types.h"

#if LS3D_PORTABLE && !defined(HD2_DEDICATED)

namespace update_check {

struct S_Release {
    std::string version;    // "1.14", "1.13.1"
    std::string tag;        // "v1.14"
};

// Two or three numbers ("1.14": 1, 14, 0), nothing else; false: not a version.
bool ParseVersion(const std::string &text, int (&version)[3]);
// The release of `line` that `file` (updates.json's text) has for `package`, when it is newer than `own`, and not
// `skipped` (empty: none). False: `why` says why not, for the log.
bool FindNewer(const std::string &file, const char *line, const char *package, const int (&own)[3], const std::string &skipped,
               S_Release *release, std::string *why);

// This build's version, line and package.
std::string OwnVersion();

// The thread started. (Once.)
void Start(const std::string &skipped);
// Its result, once: false while there is none, and ever after. `note` is a line for the log (log.txt has it only
// with the engine's IG_VERBOSE: without, the engine ends its log before the menu); the release's version is empty when there
// is nothing to offer.
bool TakeResult(S_Release *release, std::string *note);
// Before the program ends: a thread still at it is told to stop, and given a moment to (libcurl looks once a second).
void Stop();

// The release's page opened in the browser; false: it could not be.
bool OpenPage(const S_Release &release);

} // namespace update_check

#endif

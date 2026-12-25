// The version of each build (game/game_version.h): built as the branch has it, and as both builds. The original's servers
// take 1.12 only, so a wrong number here lets the full game onto them, or keeps the 1.12-compatible build out.
#include <cstdio>
#include <string>

#include "game/game_version.h"

// Which build this branch makes: 0 on `main`, 1 on 1.12-compatible. (BUILD_112: the test built as the one or the other.)
#ifndef BUILD_112
#define BUILD_112 0
#endif

int main()
{
    // (Written out, not worked out from the switch.)
    const std::string expected = BUILD_112 ? "1.12.2" : "1.13.1";
    const std::string version = std::to_string(GAME_VERSION_MAJOR) + "." + std::to_string(GAME_VERSION_MINOR) + "." +
                                std::to_string(GAME_VERSION_PATCH);
    // As the original reads a server's version from the Internet list.
    int major = 0, minor = 0;
    const bool read = std::sscanf(version.c_str(), "%d.%d", &major, &minor) == 2;
    const bool ok = HD2_COMPAT_112 == BUILD_112 && version == expected && read && major == 1 &&
                    (major == 1 && minor == 12) == (BUILD_112 == 1);
    std::printf("%s HD2_COMPAT_112 %d: version %s, expected %s; the original reads %d.%d\n", ok ? "ok    " : "FAILED",
                HD2_COMPAT_112, version.c_str(), expected.c_str(), major, minor);
    return !ok;
}

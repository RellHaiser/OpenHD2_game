// (Port) A version of the game as text: this build's (game_version.h), and those that others name: the update check's file
// (update_check.h) and the mods (mods.h).
#pragma once

#include <string>

#include "game/game_version.h"

namespace version_text {

constexpr int OWN[3] = {GAME_VERSION_MAJOR, GAME_VERSION_MINOR, GAME_VERSION_PATCH};

// Two or three numbers ("1.14": 1, 14, 0), nothing else; false: not a version.
inline bool ParseVersion(const std::string &text, int (&version)[3])
{
    version[0] = version[1] = version[2] = 0;
    int part = 0, digits = 0;
    for (const char c : text) {
        if (c == '.') {
            if (!digits || ++part > 2)
                return false;
            digits = 0;
        } else if (c >= '0' && c <= '9' && ++digits <= 4) {
            version[part] = version[part] * 10 + (c - '0');
        } else {
            return false;
        }
    }
    return digits && part > 0;
}

// Above 0: `a` is the newer one. 0: the same.
inline int Compare(const int (&a)[3], const int (&b)[3])
{
    int order = 0;
    for (int i = 0; i < 3 && !order; ++i)
        order = a[i] - b[i];
    return order;
}

// "1.14", "1.14.1"
inline std::string OwnVersion()
{
    std::string version = std::to_string(OWN[0]) + "." + std::to_string(OWN[1]);
    if (OWN[2])
        version += "." + std::to_string(OWN[2]);
    return version;
}

}  // namespace version_text

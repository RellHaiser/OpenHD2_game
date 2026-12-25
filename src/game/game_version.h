// (Port) The version of each build (game/compat_112.h). Both are here, on both branches: a merge changes neither.
//
// The first two numbers are the original's: a server takes only clients that send the same two, and the lists show the
// others' servers grey. The original's last is 1.12, and the 1.12-compatible build has to say so to play with it. The full
// game's is higher, so that it cannot. A higher second number (255 at most, 8 bits in a server's answer) locks out every
// build before it: only for a change that they could not play with.
// The third number is each release's, and no join looks at it: the original always shows 0.
#pragma once

#include "game/compat_112.h"

constexpr int GAME_VERSION_MAJOR = 1;
constexpr int GAME_VERSION_MINOR = HD2_COMPAT_112 ? 12 : 14;
constexpr int GAME_VERSION_PATCH = HD2_COMPAT_112 ? 1 : 0;

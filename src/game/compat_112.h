// (Port) Which of the two builds of OpenHD2 this is. 0: the full game, on `main`. 1: the 1.12-compatible build, made to play
// with the original's servers and clients. That one's branch, 1.12-compatible, has it at 1, and the code it switches; on
// `main` it chooses the version only (game/game_version.h).
#pragma once

#ifndef HD2_COMPAT_112
#define HD2_COMPAT_112 0
#endif

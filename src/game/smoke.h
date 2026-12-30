// (Port) Smoke that cannot be seen through: effects of Tables\effects.def that have an entry [smoke.<number>] in effects.toml
// (game_tables::Smoke). The original's particles are only drawn, and its soldiers see through them.
//
// Each such effect that a grenade, another projectile or a script starts puts a ball of smoke into the world. The balls are in
// nobody's collision: shots, explosions and people pass. They only count for who sees whom: the soldiers' and dogs' sight
// (game/sight.cpp) and the compass of network games (game/net_compass.cpp).
//
// The server has them, the dedicated one too, though it has no particles. A client notes those whose effects it is told of,
// for its compass. Nothing of them is sent. They go by the mission's clock (C_game::GetMissionTime).
#pragma once

#include "ls3d/math.h"

class C_chunk;
class I3D_frame;

namespace smoke {

// `effect` has started at `pos`, or at `frame`, with which it then moves. Nothing for an effect without smoke.
void Start(int effect, const S_vector &pos);
void Start(int effect, I3D_frame *frame);
// The same for an effect that a script can end: `handle` is the particle module's (-1: it has not started). Returns the handle
// for the script: `handle`, but on a dedicated server, which has no particles, one of the smoke's own, below -1.
int StartIndexed(int effect, I3D_frame *frame, int handle);
// The effect ends: its smoke fades from now on, where it is / is gone at once.
void Finish(int handle);
void Destroy(int handle);

// Whether so much smoke is between the two places that one cannot be seen from the other.
bool Blocks(const S_vector &from, const S_vector &to);

// The sight module's: at the mission's start, end and restart, and in its chunk of a saved game (which is empty without smoke,
// as the original's).
void Clear();
void SaveGame(C_chunk &chunk);
void LoadGame(C_chunk &chunk);

}  // namespace smoke

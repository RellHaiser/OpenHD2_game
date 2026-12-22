// (Port) What stands between the listener and a sound, for the engine, which muffles sounds behind walls and closed
// doors (settings.ini [Sound] WallMuffling; LS3DF's i3d/muffling.h). Only what this machine plays: what the AI hears
// (C_SoundModule::NotifyListeners) does not come from here.
#pragma once

#include "ls3d/math.h"

namespace sound_blocking {

// How much of a sound at `source` the level holds back from `listener`: 0 nothing, 1 a wall with no way round it
// near the sound or the listener. A closed door holds back half as much as a wall. Bodies, vehicles and objects hold
// back nothing, nor does what bullets pass (leaves, fences).
float Between(const S_vector &listener, const S_vector &source);

// Gives Between to the engine (or takes it back) when `on` changes. Returns whether the engine muffles sounds: not
// the original's DLL, nor with a sound device that cannot (DirectSound).
bool Enable(bool on);

}  // namespace sound_blocking

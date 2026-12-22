// (Port) Sounds behind walls and closed doors are muffled: the settings' [Sound] WallMuffling, off by default. The
// engine knows every sound frame, the game knows its level's collision: the game gives the engine a function that
// tells how much stands between the listener and a sound (LS3DF_SetSoundBlocking), and the engine asks it for the
// sounds that play and has the sound device muffle them (audio::Device::SetMuffling). Without the function, or with a
// backend that cannot muffle (DirectSound), nothing here does anything. The sounds' own volumes are not touched: the
// game reads them back.
#pragma once

#include "platform/win_types.h"

class I3D_sound;

namespace ls3d::i3d {

// How much stands between two places (world space, 3 floats each): 0 nothing - 1 a wall. Called while a scene is
// rendered, on the thread that renders: the game's own.
using T_SoundBlocking = float (*)(const float *listener, const float *source);

// Before a sound starts (I3D_sound::Refresh): muffled from its first sample on.
void MuffleStartingSound(const I3D_sound &sound);

// Once a frame, after the sound frames' update: asks again for the sounds that play, each a few times a second (it,
// the listener or a door may have moved), in a limited time a frame.
void UpdateMuffling();

}  // namespace ls3d::i3d

// The game's function (null: none, every sound plays as it is again). Returns whether the sound device muffles; if
// not, the function is not used.
extern "C" LS3D_EXPORT int LS3DF_SetSoundBlocking(ls3d::i3d::T_SoundBlocking blocking);

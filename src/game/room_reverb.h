// (Port) Reverb for the rooms (sectors) a mission sets none for, by their size and what they are made of
// (settings.ini [Sound] RoomReverb, off by default). The original's missions have none, some of Sabre Squadron's have
// it in some rooms: those keep theirs, or get the measured one too (MODE_ALL). The engine plays the reverb of the room the camera is in.
#pragma once

namespace room_reverb {

enum E_Mode {
    MODE_OFF = 0,
    MODE_MISSING = 1,   // the rooms without a reverb of the mission's
    MODE_ALL = 2,       // every room that can be measured, in place of the mission's
};

// The mission starts, its rooms and collision loaded.
void Start(E_Mode mode);

// Gives the mission's rooms their reverb, or takes it back, when the mode changes. Outside a mission it does nothing.
void Set(E_Mode mode);

// The mission ends, its rooms still there: takes it back and forgets them.
void Stop();

}  // namespace room_reverb

// (Port) Reverb for the rooms (sectors) a mission sets none for, by their size and what they are made of
// (settings.ini [Sound] RoomReverb, off by default). The original's missions have none, some of Sabre Squadron's have
// it in some rooms: those keep theirs. The engine plays the reverb of the room the camera is in.
#pragma once

namespace room_reverb {

// The mission starts, its rooms and collision loaded.
void Start(bool on);

// Gives the mission's rooms their reverb, or takes it back, when `on` changes. Outside a mission it does nothing.
void Set(bool on);

// The mission ends, its rooms still there: takes it back and forgets them.
void Stop();

}  // namespace room_reverb

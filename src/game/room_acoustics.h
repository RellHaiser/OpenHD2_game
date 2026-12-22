// (Port) What a room does to sound, from its size and what it is made of: for the rooms (sectors) a mission sets no
// reverb for (settings.ini [Sound] RoomReverb; game/room_reverb.h).
#pragma once

#include "ls3d/math.h"

namespace room_acoustics {

enum E_Band { BAND_LOW, BAND_MIDDLE, BAND_HIGH, BANDS };    // 250 Hz, 1 kHz, 5 kHz (the EAX decay ratios' references)

struct S_Room {
    float path = 0.0f;              // m: a sound's mean way from surface to surface (4 volume / area)
    float absorption[BANDS] = {};   // what the surfaces take off at each bounce (0 - 1)
    float open = 0.0f;              // the part of the surface that opens to the outside
    float decay[BANDS] = {};        // s: how long the sound takes to fall by 60 dB
};

// Whether a place (world space) is in the room, and whether it is in any (this one too).
class C_Shape {
public:
    virtual bool IsInside(const S_vector &pos) const = 0;
    virtual bool IsIndoors(const S_vector &pos) const = 0;

protected:
    ~C_Shape() = default;
};

// Measures the room within `min` - `max` by rays through the level's collision (none of the game's random numbers).
// Sound goes on into the rooms it opens to, so a doorway sounds as the rooms beside it.
// False: too small, or nothing around it.
bool Measure(const C_Shape &shape, const S_vector &min, const S_vector &max, S_Room &room);

// The reverb of a room, in EAX 3's units.
struct S_Reverb {
    int room, roomHF;                               // 1/100 dB: all of it, its high frequencies
    float decayTime, decayHFRatio, decayLFRatio;    // s, and its high and low frequencies' part of that
    int reflections;                                // 1/100 dB
    float reflectionsDelay;                         // s
    int reverb;                                     // 1/100 dB
    float reverbDelay;                              // s
    float modulationTime, modulationDepth;          // s, 0 - 1: its pitch wavers a little
};
S_Reverb ReverbOf(const S_Room &room);

}  // namespace room_acoustics

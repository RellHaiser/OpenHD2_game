// (Port) The strip that feeds a mounted gun (the Breda M37's, the Type 92's): it slides through the gun with the shots, and
// shows the rounds that are left and the empty cases or places of those fired. The original has one fixed mesh, which each
// shot moves on by a round and back again. For players only: nothing of it is sent, saved or counts in play.
//
// The gun's model asks for it with the dummy "STRIP<seat>_<barrel>", below what the feed moves with. Its place is that of
// the strip's first round while the strip is full, and the strip moves along its x axis. Its properties:
//     strip=<model file>,pitch=<metres from a round to the next>
// The file has the visuals "strip" (the bare strip, its first place at its origin, the others along -x), "round" and, if
// the cases stay on the strip, "case", both about the place they are on. The gun's visuals with "fixedbelt" in their
// properties are the original's fixed strip, which is hidden then. Without the dummy or the file all stays as it was.
#pragma once

#include <vector>

#include "game/belt_feed.h"
#include "game/belt_parts.h"

class I3D_frame;

class C_WeaponStrip {
public:
    C_WeaponStrip() = default;
    ~C_WeaponStrip() { Done(); }
    C_WeaponStrip(const C_WeaponStrip &) = delete;
    C_WeaponStrip &operator=(const C_WeaponStrip &) = delete;

    // The strip of `capacity` rounds of barrel `barrel` of seat `seat` of `model`; false: it has none.
    bool Init(I3D_frame *model, int seat, int barrel, int capacity);
    // Takes the strip off, and shows the fixed one again.
    void Done();
    // Every frame: `left` rounds are left, and two shots are `delay` ms apart.
    void Update(int left, bool reloading, int time, float delay);
    // Not while the gun is a wreck.
    void Show(bool on);

private:
    struct S_Place {
        I3D_frame *round;
        I3D_frame *spent;                               // null: the place is empty after the shot
    };

    C_FixedBelt m_fixed;                                // the gun's own strip, hidden
    std::vector<S_Place> m_places;                      // on m_strip, which holds them
    I3D_frame *m_strip = nullptr;
    C_BeltFeed m_feed;
    float m_pitch = 0.0f;
    float m_shownFed = 0.0f;                            // what the frames are at
    int m_shownFired = 0;
    bool m_hidden = false;
};

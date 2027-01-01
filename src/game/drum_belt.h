// (Port) The ammunition belt in the drum of a machine gun, the carried one in the first-person view and a mounted one: what shows of it in the drum's
// opening and between that and the gun. It moves up with the shots and runs out. The original has nothing there. For players only: nothing of it is
// sent, saved or counts in play.
//
// The drum's model asks for it with dummies below the drum (the carried gun's "magazine"), NN_NN being the seat and the barrel, 00_00 for a carried gun:
//     BELTDRUMNN_NN       its z axis is the way the bullets point. Its properties: belt=<model file>,pitch=<metres from a round to the next>,
//                         opening=<the number of the first beltway that is in the drum>
//     beltway1 ...        below that: the belt's way from the round in the chamber, through the drum's opening and on inside it
// The belt's file is that of a belt that hangs (weapon_belt.h). Without the dummies or the file all stays as it was.
#pragma once

#include <vector>

#include "game/belt_drum.h"
#include "game/belt_feed.h"
#include "game/belt_parts.h"

class I3D_frame;

class C_DrumBelt {
public:
    C_DrumBelt() = default;
    ~C_DrumBelt() { Done(); }
    C_DrumBelt(const C_DrumBelt &) = delete;
    C_DrumBelt &operator=(const C_DrumBelt &) = delete;

    // The belt of `capacity` rounds in the drum of barrel `barrel` of seat `seat`, the drum being in `model`; false: it has none.
    bool Init(I3D_frame *model, int seat, int barrel, int capacity);
    void Done();
    bool IsThere() const { return m_place != nullptr; }
    // Every frame, when the gun has its place: `left` rounds are left, and two shots are `delay` ms apart. `there`: there is a belt at all. `atGun`: the
    // drum is at the gun, and the belt goes into it.
    void Update(int left, bool there, bool atGun, int time, float delay);
    // Not while the gun is a wreck.
    void Show(bool on);

private:
    void PlaceRounds(bool atGun);

    I3D_frame *m_place = nullptr;                       // BELTDRUMNN_NN: the rounds are on it, and go along with the drum
    I3D_frame *m_holder = nullptr;
    std::vector<I3D_frame *> m_rounds;
    S_DrumWay m_way;                                    // in the space of m_place
    std::vector<S_BeltRound> m_places;
    C_BeltFeed m_feed;
    float m_pitch = 0.0f;
    int m_capacity = 0;
    float m_shownFed = -1.0f;                           // what the frames are at
    int m_shownFired = -1;
    bool m_shownAtGun = false;
    bool m_hidden = false;
};

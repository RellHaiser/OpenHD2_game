// (Port) The ammunition belt of a mounted gun: it hangs by its weight between the gun and the box, moves up into the gun with the
// shots, and its end leaves the box and swings when there are no more in there. The original has a fixed piece of belt on the gun,
// which each shot moves on by a round and back again. For players only: nothing of it is sent, saved or counts in play.
//
// The gun's model asks for it with dummies, NN_NN being the seat and the barrel:
//     BELTNN_NN           below what the feed moves with. Its z axis is the way the bullets point. Its properties:
//                         belt=<model file>,pitch=<metres from a round to the next>, and if need be roll=<degrees> and fan=<degrees>
//                         (how far two rounds turn against each other, about their own axis and across it) and floor=<metres>
//                         (the height in the model's space that nothing falls below)
//     beltway1 ...        below that: the belt's way in the gun, from the round in the chamber to where the belt is free. What does not
//                         tilt with the gun, such as a guide, has the next ones: beltway3_NN_NN ... The bullets point along their z axes
//     BELTBOXNN_NN        the box's opening. The belt comes out along its y axis, with the bullets along z. slack=<times> in its
//                         properties: how much longer than the straight way the belt is. sinks=<metres>: so far do the rounds in the
//                         box go down until the last has left it. Without the dummy the belt hangs free
//     BELTSTANDNN_NN      below the model itself, the middle of the box's bottom, when the box stands on the ground: the box, BELTBOXNN_NN and the
//                         box's beltlegs are below it, and the game sets it down on what is there (game/belt_stand.h). Its properties:
//                         length=<metres along x>,width=<along z>,away=<how far it may be moved along x, negative to the left>
//     beltleg             anywhere, and as many as are needed: what the belt goes around, a capsule along the dummy's z axis about its
//                         place. Its properties: length=<metres>,radius=<metres>
// The belt's file has the visual "round", a round with its link about its middle, the belt along x. Visuals of the gun with
// "fixedbelt" in their properties are the original's fixed belt, which is hidden then, and those with "beltstore" the rounds
// lying in the box, which are not there when the belt's end is not. With several belts on a model "of=NN_NN" says whose they are. Without
// BELTNN_NN or the file all stays as it was.
#pragma once

#include <vector>

#include "game/belt_chain.h"
#include "game/belt_feed.h"
#include "game/belt_parts.h"

class I3D_frame;

class C_WeaponBelt {
public:
    C_WeaponBelt() = default;
    ~C_WeaponBelt() { Done(); }
    C_WeaponBelt(const C_WeaponBelt &) = delete;
    C_WeaponBelt &operator=(const C_WeaponBelt &) = delete;

    // The belt of `capacity` rounds of barrel `barrel` of seat `seat` of `model`; false: it has none.
    bool Init(I3D_frame *model, int seat, int barrel, int capacity);
    // Takes the belt off, and shows the fixed one again.
    void Done();
    // Every frame, when the gun has its place: `left` rounds are left, and two shots are `delay` ms apart.
    void Update(int left, bool reloading, int time, float delay);
    // Not while the gun is a wreck.
    void Show(bool on);

private:
    struct S_Leg {
        I3D_frame *frame;
        float length, radius;
    };

    struct S_Store {
        I3D_frame *frame;
        S_vector at;                                    // with a full box
    };

    S_BeltEnds GetEnds() const;
    // How far the rounds in the box have gone down.
    float GetSunk() const;
    void Follow(int time);
    // Sets the box down, once the world is there.
    void Stand();
    // How many rounds are in the full box.
    void CountBoxed();
    void PlaceLegs();
    void PlaceRounds();
    void ShowStore(bool on);

    I3D_frame *m_model = nullptr;
    I3D_frame *m_gun = nullptr;                         // BELTNN_NN
    I3D_frame *m_box = nullptr;
    I3D_frame *m_stand = nullptr;                       // BELTSTANDNN_NN
    S_vector m_standAt = S_vector(0.0f, 0.0f, 0.0f);    // as the model has it
    std::vector<I3D_frame *> m_way;
    std::vector<S_Leg> m_legs;
    std::vector<S_Store> m_store;
    C_FixedBelt m_fixed;
    I3D_frame *m_holder = nullptr;                      // on m_model: the rounds are on it
    I3D_frame *m_round = nullptr;                       // the one that the others are copies of
    std::vector<I3D_frame *> m_rounds;
    std::vector<S_BeltRound> m_places;
    C_BeltFeed m_feed;
    C_GunBelt m_chain;
    S_vector m_origin = S_vector(0.0f, 0.0f, 0.0f);     // of the chain's space, in the world: it goes along with the model
    S_vector m_speed = S_vector(0.0f, 0.0f, 0.0f);      // of that, metres a second
    float m_slack = 1.0f;
    float m_pitch = 1.0f;
    float m_sinks = 0.0f;
    float m_boxed = 1.0f;                               // the rounds in the full box
    float m_floor = 0.0f;
    int m_capacity = 0;
    int m_shownFired = -1;                              // what the frames are at
    bool m_hasFloor = false;
    bool m_stands = false;                              // the box has been set down
    bool m_fresh = true;                                // the chain has to find its place first
    bool m_hidden = false;
};

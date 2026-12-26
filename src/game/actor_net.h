// (Port) What the actors that the original left out of network games need to be in them (submersibles, dogs, trains, attacking
// planes): the question whether they are, and an actor's place kept the same on every machine, as the cars' is
// (C_Car::UpdateNetwork).
#pragma once

#include <cstdint>

#include "game/compat_112.h"
#include "game/pending.h"                               // g_gameRole
#include "ls3d/math.h"
#include "net/bitstream.h"                              // S_NetQuantization

class C_NetObject;
class C_NetProperty;

// A network game of the full game (not of the 1.12-compatible build).
inline bool SyncsActors() { return ACTOR_SYNC_114 && (g_gameRole & GAME_ROLE_LOCAL) != GAME_ROLE_LOCAL; }

// An actor's place, direction and roll, replicated by its id. The machine that moves the actor sends them; the others receive.
// They go to each player when they change and once a second, so a late joiner needs nothing else.
class C_ActorPlace {
public:
    struct S_Setup {
        float maxSpeed = 10.0f;                         // m/s along x and z, and along y: a faster rate is sent as this
        float maxClimb = 10.0f;
        // Metres around the level's own bounds that the actor may go to (0: it stays inside them). A place outside what is
        // sent would arrive on the other side of the map.
        float beyondLevel = 0.0f;
        // Between two reads it goes on at its rate: for what is faster than the 3 m a step the replication smooths.
        bool extrapolate = false;
    };

    C_ActorPlace() = default;
    C_ActorPlace(const C_ActorPlace &) = delete;
    C_ActorPlace &operator=(const C_ActorPlace &) = delete;

    // At the mission's start, on each machine once: at this place until something is read.
    void Start(int netId, const S_vector4 &pos, const S_vector4 &dir, const S_Setup &setup);
    void Stop();
    // (Not with an actor whose id the replication has no room for, 511 and up: it stays where it is.)
    bool IsOn() const { return m_object != nullptr; }

    // Moved on this machine. `rate`: m/s; `time`: the ms since the last call.
    void Send(const S_vector4 &pos, const S_vector4 &dir, float roll, const S_vector &rate, int time);
    // Moved on another: the place smoothed towards the one read. The server passes on what a client sends.
    void Receive(int time);
    S_vector4 GetPosition() const;
    S_vector4 GetDirection() const;
    float GetRoll() const;
    S_vector GetRate() const;

private:
    C_NetProperty *Property() const;

    C_NetObject *m_object = nullptr;                    // (the replication's)
    S_Setup m_setup;
    S_NetQuantization m_value = {}, m_rate = {};
};

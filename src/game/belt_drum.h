// (Port) The belt in a gun's drum: where its rounds are, and which drum it is while the gun is reloaded. Without the engine, so that
// tools/tests/test_belt_drum.cpp can have it; game/drum_belt.h moves the models by it.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "game/belt_chain.h"                            // S_BeltRound
#include "ls3d/math.h"

// The belt's way: from the round in the chamber out of the gun, through the drum's opening and along the inside of its wall. Nothing hangs free.
struct S_DrumWay {
    std::vector<S_vector> points;
    std::size_t opening = 0;                            // the first point that is in the drum
    S_vector ahead = S_vector(0.0f, 0.0f, 1.0f);        // where the bullets point

    // From the chamber to point `last`, along the belt.
    float GetLength(std::size_t last) const
    {
        float length = 0.0f;
        for (std::size_t i = 1; i <= last && i < points.size(); ++i)
            length += (points[i] - points[i - 1]).Magnitude();
        return length;
    }

    // The rounds from `fired` on of a belt of `rounds`, a pitch apart, which has moved on by `fed`: those on the way, which ends where nobody looks.
    // `inGun`: the drum is at the gun; without it only the rounds in the drum.
    void GetRounds(std::vector<S_BeltRound> &found, float pitch, float fed, int fired, int rounds, bool inGun) const
    {
        found.clear();
        if (points.size() < 2 || !(pitch > 0.0f))
            return;
        const float from = inGun ? 0.0f : GetLength(opening);
        float passed = 0.0f;                            // up to point i - 1
        std::size_t i = 1;
        for (int k = fired; k < rounds; ++k) {
            const float at = (static_cast<float>(k) - fed) * pitch;
            if (at < from - 1e-5f)
                continue;
            S_vector piece = points[i] - points[i - 1];
            float length = piece.Magnitude();
            while (at > passed + length && i + 1 < points.size()) {
                passed += length;
                ++i;
                piece = points[i] - points[i - 1];
                length = piece.Magnitude();
            }
            if (at > passed + length || !(length > 0.0f))
                return;
            const S_vector out = piece * (1.0f / length);
            found.push_back({points[i - 1] + out * (at - passed), ahead, out});
        }
    }
};

// Farther from its place than this (metres) the drum is off the gun.
constexpr float DRUM_OFF = 0.004f;
// A reload takes it at least so far away, and when it has come back by so much it is the new one.
constexpr float DRUM_AWAY = 0.1f;
constexpr float DRUM_BACK = 0.01f;

// The drum that the first-person reload moves. The weapon has its new rounds from the start of a reload, but the drum that is taken off has the old ones.
class C_DrumChange {
public:
    // `left` rounds are in the weapon, and the drum is `away` metres from its place at the gun.
    void Update(int left, bool reloading, float away)
    {
        m_away = reloading ? away : 0.0f;
        if (!reloading) {
            m_farthest = 0.0f;
            m_left = left;
            return;
        }
        m_farthest = std::max(m_farthest, away);
        if (m_farthest > DRUM_AWAY && away < m_farthest - DRUM_BACK)
            m_left = left;
    }

    // The rounds in the drum that one sees.
    int GetLeft() const { return m_left; }
    bool IsAtGun() const { return m_away < DRUM_OFF; }

private:
    int m_left = 0;
    float m_away = 0.0f;
    float m_farthest = 0.0f;
};

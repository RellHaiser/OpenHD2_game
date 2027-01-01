// (Port) Where the ammunition box of a mounted gun stands (game/weapon_belt.h). The gun's model has it at the height of the tripod's feet,
// but the ground is not level everywhere, and some guns stand over sandbags or beside a wall: then the box is set down next to them.
#pragma once

#include <algorithm>
#include <cmath>

// How far it is moved: along the model's x axis, its z axis, and up.
struct S_BeltStand {
    float aside = 0.0f;
    float ahead = 0.0f;
    float up = 0.0f;
};

// What is as level as this (metres between the lowest and the highest place under the box) is good enough, and nothing worse than that is taken.
constexpr float BELT_STAND_LEVEL = 0.05f, BELT_STAND_WORST = 0.15f;
// It is moved by this much at a time, and so far at most along z.
constexpr float BELT_STAND_STEP = 0.04f, BELT_STAND_AHEAD = 0.24f;

// The level place that is nearest to the model's own, up to `away` along x (negative: to the left), for a box that is `length` long and `width`
// wide; if there is none, the one that is the most level. `height(x, z, y)` says how high the ground is there, all of it from the box's place in
// the model, or false: there is none that it could stand on. Without any place the box stays where it is.
template <class T_Height> S_BeltStand FindBeltStand(float length, float width, float away, T_Height height)
{
    S_BeltStand best;
    float bestUneven = BELT_STAND_WORST;
    const int asides = static_cast<int>(std::fabs(away) / BELT_STAND_STEP + 0.5f), aheads = static_cast<int>(BELT_STAND_AHEAD / BELT_STAND_STEP + 0.5f);
    for (int taken = 0; taken <= asides + aheads; ++taken) {
        for (int turn = 0; turn <= 2 * std::min(taken, aheads); ++turn) {
            // (Along z: 0, -1, 1, -2, 2 ... steps, and the rest along x.)
            const int along = turn % 2 ? -(turn + 1) / 2 : turn / 2, across = taken - std::abs(along);
            if (across > asides)
                continue;
            const float aside = std::copysign(BELT_STAND_STEP, away) * static_cast<float>(across), ahead = BELT_STAND_STEP * static_cast<float>(along);
            float low = 1e9f, high = -1e9f;
            bool there = true;
            for (int place = 0; place < 9 && there; ++place) {
                float y = 0.0f;
                there = height(aside + 0.45f * length * static_cast<float>(place % 3 - 1), ahead + 0.45f * width * static_cast<float>(place / 3 - 1), y);
                low = std::min(low, y);
                high = std::max(high, y);
            }
            if (!there || high - low >= bestUneven)
                continue;
            bestUneven = high - low;
            best = {aside, ahead, 0.5f * (low + high)};
            if (bestUneven <= BELT_STAND_LEVEL)
                return best;
        }
    }
    return best;
}

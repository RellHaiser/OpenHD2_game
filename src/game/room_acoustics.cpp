// What a room does to sound (see game/room_acoustics.h).
#include "game/room_acoustics.h"

#include <algorithm>
#include <cmath>

#include "game/collision.h"
#include "game/collision_internal.h"

namespace room_acoustics {

namespace {

constexpr int POINTS = 16;                      // places in the room
constexpr int LINES = 16;                       // through each, in all directions
constexpr int TRIES = 1000;                     // places tried
constexpr float WALL_DEPTH = 0.5f;              // m: a wall may stand this far outside the rooms' shapes
constexpr float PATH_SHARE = 0.8f;              // (a sphere's is 0.89, a flat box's about 0.7)
constexpr float NEXT_ROOMS = 30.0f;             // m: how far the sound goes on into other rooms
constexpr float AIR[BANDS] = {0.0003f, 0.001f, 0.007f};     // 1 / m: what the air takes on the way

// The bare bunkers of Sabre Squadron's missions, the rooms their authors gave a reverb: its levels, and how much a
// bounce takes off there.
constexpr int BUNKER_ROOM = -390, BUNKER_ROOM_HF = -440, BUNKER_REFLECTIONS = -716, BUNKER_REVERB = 0;
constexpr float BUNKER_LOSS = 0.05f;
// A long reverb between hard walls sounds metallic: its pitch wavers as in those bunkers, from the decay they have on;
// less in a shorter one, not at all in a house's.
constexpr float BUNKER_MODULATION_TIME = 0.25f, BUNKER_MODULATION_DEPTH = 0.211f;
constexpr float MODULATION_FROM = 1.5f, MODULATION_FULL = 2.2f;     // s
constexpr float MAX_DECAY = 5.0f;               // s: the longest they gave indoors (Brest's submarine pens)

struct S_Absorption {
    float band[BANDS];
};

// The surfaces of tables\hdmaterials.def by their numbers (its names are Czech; maps pick from them). The values
// are building acoustics' usual ones; those of houses' walls are higher, for the curtains and furniture the levels
// do not have.
S_Absorption MaterialAbsorption(int material)
{
    switch (material) {
    case 11: case 12:                                   // sheet metal
    case 18: case 78: case 79:                          // pipes, metal stairs
        return {{0.12f, 0.06f, 0.05f}};
    case 13: case 14: case 15: case 16: case 17:        // armour
        return {{0.03f, 0.03f, 0.03f}};
    case 19: case 20: case 90:                          // grates, wire
        return {{0.30f, 0.30f, 0.30f}};
    case 21: case 22:                                   // parquet
        return {{0.05f, 0.06f, 0.08f}};
    case 23: case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 74: case 96:   // wood
        return {{0.15f, 0.09f, 0.08f}};
    case 31: case 32: case 33: case 37: case 70: case 100:      // water, ice
        return {{0.01f, 0.02f, 0.03f}};
    case 34: case 35: case 36: case 91:                 // snow
        return {{0.45f, 0.80f, 0.95f}};
    case 38:                                            // carpet
        return {{0.08f, 0.35f, 0.60f}};
    case 39: case 40: case 51: case 52: case 64: case 65:       // stone, rock
        return {{0.02f, 0.03f, 0.05f}};
    case 41: case 42: case 45: case 94:                 // sand, sandbags
        return {{0.20f, 0.45f, 0.60f}};
    case 43: case 44: case 48: case 68: case 69: case 86: case 93: case 95:     // earth, roads, mud
        return {{0.10f, 0.25f, 0.40f}};
    case 46: case 47: case 49: case 50: case 61: case 92: case 97: case 98: case 99:    // forest floor, gravel, grass, rubble
        return {{0.20f, 0.50f, 0.65f}};
    case 53: case 54: case 55:                          // concrete
        return {{0.02f, 0.03f, 0.05f}};
    case 56: case 57:                                   // houses' walls, to 45 cm
        return {{0.10f, 0.12f, 0.16f}};
    case 58: case 59: case 60:                          // thicker ones
        return {{0.04f, 0.06f, 0.09f}};
    case 62: case 63:                                   // glass
        return {{0.20f, 0.07f, 0.04f}};
    case 66: case 87: case 88: case 89:                 // mattresses, leather, books
        return {{0.35f, 0.60f, 0.70f}};
    case 67: case 85:                                   // canvas, paper
        return {{0.10f, 0.30f, 0.50f}};
    case 80: case 81:                                   // tiled roof
        return {{0.12f, 0.10f, 0.12f}};
    case 82: case 83: case 84:                          // wall tiles
        return {{0.01f, 0.02f, 0.03f}};
    default:
        return {{0.08f, 0.10f, 0.12f}};
    }
}

struct S_End {
    float distance;
    S_Absorption absorption;
    bool open;
};

// What a sound passes: the level's borders (they only stop players), and what lets bullets through.
bool IsBorder(int material) { return material == 76 || material == 77; }

// `pos` moved up to WALL_DEPTH towards `to` on each axis (along a line that grazes the wall it would stay outside).
S_vector Towards(const S_vector &pos, const S_vector &to)
{
    const auto step = [](float d) { return std::clamp(d, -WALL_DEPTH, WALL_DEPTH); };
    return S_vector(pos.x + step(to.x - pos.x), pos.y + step(to.y - pos.y), pos.z + step(to.z - pos.z));
}

// Where a line from `from` along the unit `dir` ends: at a surface of this room or one it opens to, or outside.
S_End FindEnd(const C_Shape &shape, const S_vector &from, const S_vector &dir, float reach)
{
    float distance = 0.0f;
    for (int borders = 0; borders < 4 && distance < reach; ++borders) {
        const S_vector start = from + dir * distance;
        S_vector pos;
        const S_CollisionVolume *hit = g_collisionWorld.RayTest(start, dir * (reach - distance), &pos, nullptr,
                                                                COLLISION_EXCLUDE_ALL, COLLISION_FLAG_BULLETS_PASS);
        if (!hit)
            break;
        distance += (pos - start).Magnitude();
        const int material = GetVolumeMaterial(*hit);
        if (IsBorder(material)) {
            distance += 0.01f;
            continue;
        }
        if (shape.IsIndoors(Towards(pos, from)))
            return {distance, MaterialAbsorption(material), false};
        break;
    }
    // Outside: lost where the line leaves the room.
    float in = 0.0f, out = reach;
    for (int i = 0; i < 14; ++i) {
        const float middle = (in + out) * 0.5f;
        (shape.IsInside(from + dir * middle) ? in : out) = middle;
    }
    return {out, {{1.0f, 1.0f, 1.0f}}, true};
}

// Whether there is a floor under `pos`: the shapes of rooms often reach down into the ground.
bool IsOverFloor(const S_vector &pos, float reach)
{
    S_vector floor;     // (not quite straight down: RayTest is slow there)
    return g_collisionWorld.RayTest(pos, S_vector(0.0005f, -1.0f, 0.0005f) * reach, &floor, nullptr, COLLISION_EXCLUDE_ALL,
                                    COLLISION_FLAG_BULLETS_PASS) != nullptr;
}

float Fraction(float v) { return v - std::floor(v); }

}  // namespace

bool Measure(const C_Shape &shape, const S_vector &min, const S_vector &max, S_Room &room)
{
    room = S_Room();
    const S_vector size = max - min;
    const float reach = size.Magnitude() + NEXT_ROOMS;
    if (!g_collisionWorld.HasMesh() || !(reach < 5000.0f))
        return false;
    // Places spread evenly in the box (Roberts' sequence), and directions evenly over half a sphere.
    double length = 0.0, absorbed[BANDS] = {};
    int points = 0, ends = 0, open = 0;
    for (int i = 1; i <= TRIES && points < POINTS; ++i) {
        const float n = static_cast<float>(i);
        const S_vector from(min.x + size.x * Fraction(n * 0.8191725f), min.y + size.y * Fraction(n * 0.6710436f),
                            min.z + size.z * Fraction(n * 0.5497005f));
        if (!shape.IsInside(from) || !IsOverFloor(from, reach))
            continue;
        ++points;
        for (int k = 0; k < LINES; ++k) {
            const float y = (static_cast<float>(k) + 0.5f) / static_cast<float>(LINES);
            const float angle = 2.3999632f * static_cast<float>(k) + n, flat = std::sqrt(1.0f - y * y);
            const S_vector dir(flat * std::cos(angle), y, flat * std::sin(angle));
            for (const float side : {1.0f, -1.0f}) {
                const S_End end = FindEnd(shape, from, dir * side, reach);
                length += end.distance;
                open += end.open;
                for (int b = 0; b < BANDS; ++b)
                    absorbed[b] += end.absorption.band[b];
                ++ends;
            }
        }
    }
    if (points < POINTS / 2)
        return false;
    // (The lines through evenly spread places are longer than those of sound that fills the room, which meets short
    // ways more often: PATH_SHARE.)
    room.path = static_cast<float>(2.0 * length / ends) * PATH_SHARE;
    room.open = static_cast<float>(open) / static_cast<float>(ends);
    for (int b = 0; b < BANDS; ++b) {
        room.absorption[b] = static_cast<float>(absorbed[b] / ends);
        // Eyring's formula, with the air: 0.161 volume / (area * -ln(1 - absorption) + 4 air * volume).
        const float loss = -std::log(1.0f - std::min(room.absorption[b], 0.99f)) + AIR[b] * room.path;
        room.decay[b] = 0.161f * 0.25f * room.path / loss;
    }
    return true;
}

S_Reverb ReverbOf(const S_Room &room)
{
    // The more the surfaces take, the weaker the sound that fills the room. (Never louder than in the bunkers.)
    const float loss = -std::log(1.0f - std::min(room.absorption[BAND_MIDDLE], 0.99f));
    const int weaker = static_cast<int>(std::lround(1000.0f * std::log10(std::min(BUNKER_LOSS / std::max(loss, 0.001f), 1.0f))));
    const auto decay = [&](E_Band band) { return std::clamp(room.decay[band], 0.1f, MAX_DECAY); };
    S_Reverb r;
    r.room = BUNKER_ROOM;
    r.roomHF = BUNKER_ROOM_HF;
    r.decayTime = decay(BAND_MIDDLE);
    r.decayHFRatio = std::clamp(decay(BAND_HIGH) / r.decayTime, 0.1f, 2.0f);
    r.decayLFRatio = std::clamp(decay(BAND_LOW) / r.decayTime, 0.1f, 2.0f);
    r.reflections = BUNKER_REFLECTIONS + weaker;
    r.reverb = BUNKER_REVERB + weaker;
    // The first surfaces are heard after about one way through the room and back to the ear, the rest after another.
    r.reflectionsDelay = std::min(room.path * 0.004f, 0.3f);
    r.reverbDelay = std::min(room.path * 0.0055f, 0.1f);
    r.modulationTime = BUNKER_MODULATION_TIME;
    r.modulationDepth = BUNKER_MODULATION_DEPTH *
                        std::clamp((r.decayTime - MODULATION_FROM) / (MODULATION_FULL - MODULATION_FROM), 0.0f, 1.0f);
    return r;
}

}  // namespace room_acoustics

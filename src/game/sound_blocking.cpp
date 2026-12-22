// What stands between the listener and a sound (see game/sound_blocking.h).
#include "game/sound_blocking.h"

#include "common/win_shim.h"
#if LS3D_POSIX && !defined(_WIN32)
#include <dlfcn.h>
#endif

#include <cmath>

#include "game/collision.h"
#include "game/collision_internal.h"

namespace sound_blocking {

namespace {

constexpr float SOURCE_HEIGHT = 0.3f;           // m: a sound on the ground (a step, a shell) is taken from above it
constexpr float SOURCE_MARGIN = 0.5f;           // m: what it is on or in (a door, a wall it hits) does not count
constexpr float WAY_ROUND = 1.5f;               // m: how far beside or above the ways round go
constexpr float WAYS_ROUND_SHARE = 0.8f;        // what all of them together take off a wall's 1
constexpr float DOOR = 0.5f;

// (RayTest, which takes the flags as they are: RayTestStatic draws from the game's random numbers for
// COLLISION_FLAG_BULLETS_PASS.)
constexpr uint32_t PASSED_FLAGS = COLLISION_FLAG_WATER | COLLISION_FLAG_BULLETS_PASS;
constexpr uint32_t DOOR_TYPES = COLLISION_TYPE_ACTOR_DOOR | COLLISION_TYPE_DOOR;

// Whether the level's own geometry crosses the segment. (Its triangles are one-sided: both ways.)
bool WallBetween(const S_vector &a, const S_vector &b)
{
    return g_collisionWorld.RayTest(a, b - a, nullptr, nullptr, COLLISION_EXCLUDE_ALL, PASSED_FLAGS) ||
           g_collisionWorld.RayTest(b, a - b, nullptr, nullptr, COLLISION_EXCLUDE_ALL, PASSED_FLAGS);
}

// Whether a door does. (Not one that is turning open, which lets cars through too: COLLISION_TYPE_LIGHT_OBJECT; not a
// barred one that lets bullets through. Volumes without a type pass the filter: not doors.)
bool DoorBetween(const S_vector &a, const S_vector &b)
{
    const S_CollisionVolume *hit =
        g_collisionWorld.RayTestDynamic(a, b - a, nullptr, nullptr, ~DOOR_TYPES, COLLISION_VOLUME_SHOOT_THROUGH);
    return hit && (hit->type & DOOR_TYPES);
}

bool IsOpen(const S_vector &a, const S_vector &b) { return !WallBetween(a, b) && !DoorBetween(a, b); }

#ifndef HD2_DEDICATED
float Blocking(const float *listener, const float *source)
{
    return Between(S_vector(listener[0], listener[1], listener[2]), S_vector(source[0], source[1], source[2]));
}
#endif

}  // namespace

float Between(const S_vector &listener, const S_vector &source)
{
    if (!g_collisionWorld.HasMesh())
        return 0.0f;
    const S_vector raised(source.x, source.y + SOURCE_HEIGHT, source.z);
    const S_vector away = raised - listener;
    const float distance = std::sqrt(away.x * away.x + away.y * away.y + away.z * away.z);
    if (!(distance > 2.0f * SOURCE_MARGIN))
        return 0.0f;
    const S_vector end = listener + away * ((distance - SOURCE_MARGIN) / distance);
    if (!WallBetween(listener, end))
        return DoorBetween(listener, end) ? DOOR : 0.0f;

    // A wall. The ways round it: over it near the sound, and beside the sound or the listener.
    const float flat = std::sqrt(away.x * away.x + away.z * away.z);
    const S_vector side = flat > 0.01f ? S_vector(-away.z, 0.0f, away.x) * (WAY_ROUND / flat) : S_vector(WAY_ROUND, 0.0f, 0.0f);
    const S_vector ways[] = {end + S_vector(0.0f, WAY_ROUND, 0.0f), end + side, end - side, listener + side, listener - side};
    constexpr int COUNT = sizeof(ways) / sizeof(ways[0]);
    int open = 0;
    for (const S_vector &way : ways)
        open += IsOpen(listener, way) && IsOpen(way, end);
    return 1.0f - WAYS_ROUND_SHARE * static_cast<float>(open) / static_cast<float>(COUNT);
}

bool Enable(bool on)
{
#ifdef HD2_DEDICATED
    (void)on;
    return false;   // (no sounds on the server)
#else
    using T_set = int (*)(float (*)(const float *, const float *));
#if !LS3D_POSIX
    static const T_set set = [] {
        const HMODULE engine = GetModuleHandleA("LS3DF.dll");
        return engine ? reinterpret_cast<T_set>(reinterpret_cast<void *>(GetProcAddress(engine, "LS3DF_SetSoundBlocking"))) : nullptr;
    }();
#elif !defined(_WIN32)
    static const T_set set = reinterpret_cast<T_set>(dlsym(RTLD_DEFAULT, "LS3DF_SetSoundBlocking"));
#else
    const T_set set = nullptr;      // (a LS3D_FORCE_POSIX check build on Windows)
#endif
    static bool asked = false, muffles = false;
    if (set && on != asked) {
        asked = on;
        muffles = set(on ? &Blocking : nullptr) != 0;
    }
    return muffles;
#endif
}

}  // namespace sound_blocking

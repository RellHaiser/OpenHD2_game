// (Port) The compass in network games (game/net_compass.h).
#include "game/net_compass.h"

#include <algorithm>
#include <cmath>

#include "common/ms_rand.h"
#include "game/actors_module.h"
#include "game/collision.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/interface.h"
#include "game/profile.h"
#include "game/sound_module.h"
#include "game/sound_table.h"
#include "game/world.h"
#include "ls3d/i3d.h"

namespace net_compass {

namespace {

// Single player's: the reach is the target's visibility times this (player_controller.cpp), 60 degrees to each side.
constexpr float SIGHT_FACTOR = 1.4f;
constexpr float SIGHT_COS = 0.5f;
// What a look passes: single player's (sight.cpp's SIGHT_RAY_TYPES and SIGHT_RAY_FLAGS), and the humans' own volumes.
constexpr uint32_t PASSED_TYPES = 0x2CC100 | 0x10000;
constexpr uint32_t PASSED_FLAGS = 0x100000;
// The heights looked at, over the body's middle (m): itself, the head's.
constexpr float LOOKED_AT[] = {0.0f, 0.5f};
// The radar is off at this difficulty (as in single player).
constexpr int DIFFICULTY_NO_RADAR = 4;
// A soldier who has just made noise himself may miss quieter sounds for so long (ms; C_Human::OnSoundHeard).
constexpr int DEAFENED_TIME = 251;
constexpr float DEAFENED_INTENSITY = 0.7f;

bool IsAwake(const C_Human *human)
{
    return human->GetFrame() && human->GetController() && human->IsAlive() && !human->IsUnconscious();
}

S_vector BodyPlace(const C_Human *human)
{
    return human->GetBodyFrame()->GetWorldPos();
}

}  // namespace

bool IsOn()
{
    return !IsLocalGame() && host_options::IsOn(host_options::COMPASS);
}

bool IsFull()
{
    return IsOn() && g_gameProfile.IsCooperativeGame();
}

bool IsInView(const C_Human *watcher, const C_Human *enemy, float viewDistance)
{
    if (!watcher->GetBodyFrame() || !enemy->GetBodyFrame())
        return false;
    const S_vector way = BodyPlace(enemy) - BodyPlace(watcher);
    const float distance = std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
    if (!(distance <= std::min(enemy->GetVisibility() * SIGHT_FACTOR, viewDistance)))
        return false;
    const S_vector &view = watcher->GetViewDir();
    const float level = std::sqrt((way.x * way.x + way.z * way.z) * (view.x * view.x + view.z * view.z));
    return way.x * view.x + way.z * view.z >= SIGHT_COS * level;
}

bool IsInSight(const C_Human *watcher, const C_Human *enemy)
{
    const S_vector eye = BodyPlace(watcher), body = BodyPlace(enemy);
    for (const float height : LOOKED_AT) {
        const S_vector dir = S_vector(body.x, body.y + height, body.z) - eye;
        const S_CollisionVolume *hit = g_collisionWorld.RayTest(eye, dir, nullptr, nullptr, PASSED_TYPES, PASSED_FLAGS);
        // (The vehicles the two sit in are not in the way.)
        if (!hit || ((hit->flags & COLLISION_FLAG_DYNAMIC) && hit->actor &&
                     (hit->actor == enemy->GetVehicle() || hit->actor == watcher->GetVehicle())))
            return true;
    }
    return false;
}

bool Marks(const C_Human *listener, const S_HeardSound &sound)
{
    if (sound.source == listener || !IsAwake(listener))
        return false;
    if (listener->GetController()->GetQuietTime() < DEAFENED_TIME && sound.intensity < RandFloat() * DEAFENED_INTENSITY)
        return false;
    // (In a network game only humans can be asked.)
    const bool friendly = sound.source && sound.source->GetType() == ACTOR_HUMAN && listener->IsFriendOf(sound.source);
    switch (sound.chapter) {
    case SOUND_CHAPTER_PUPPET_MOVEMENT:
        return !friendly && !(listener->GetVehicle() && listener->GetVehicle()->GetType() == ACTOR_CAR);
    case SOUND_CHAPTER_EXPLOSION:
    case SOUND_CHAPTER_WEAPON_SHOOTING:
        return !friendly;
    default:
        return false;
    }
}

uint32_t *C_Spotter::Find(int enemy, bool add)
{
    for (S_Seen &seen : m_seen) {
        if (seen.enemy == enemy)
            return &seen.by;
    }
    if (!add)
        return nullptr;
    m_seen.push_back({enemy, 0});
    return &m_seen.back().by;
}

void C_Spotter::Clear()
{
    m_seen.clear();
    m_next = 0;
}

void C_Spotter::Update(C_Radar &radar, const C_Human *active, bool carried, float viewDistance)
{
    if (!carried || !active || !IsFull() || g_gameProfile.GetDifficulty() == DIFFICULTY_NO_RADAR) {
        Clear();
        radar.ShowOnly({});
        return;
    }
    std::vector<C_Human *> players, enemies, blips;
    uint32_t slots = 0;
    for (C_Actor *actor : g_actorsModule.GetActors()) {
        if (!actor || actor->GetType() != ACTOR_HUMAN)
            continue;
        C_Human *human = static_cast<C_Human *>(actor);
        // (A frame that is off: out of the world for now. The player's own is off in the first person view.)
        if (!IsAwake(human) || (human != active && !human->GetFrame()->IsOn()))
            continue;
        const int slot = human->GetNetId();
        if (human->GetRole() == HUMAN_ROLE_PLAYER && slot >= 0 && slot < C_ActorsModule::PLAYER_SLOTS) {
            players.push_back(human);
            slots |= 1u << slot;
            if (human != active)
                blips.push_back(human);
        } else if (human->GetRole() == HUMAN_ROLE_ENEMY && !human->IsSurrendered()) {
            enemies.push_back(human);
        }
    }

    // The pairs by turns, as far as the rays go; each at most once.
    const unsigned pairs = static_cast<unsigned>(players.size() * enemies.size());
    int rays = RAYS_A_FRAME;
    for (unsigned i = 0; i < pairs && rays > 0; ++i) {
        m_next = (m_next + 1) % pairs;
        const C_Human *watcher = players[m_next % players.size()];
        const C_Human *enemy = enemies[m_next / players.size()];
        const uint32_t bit = 1u << watcher->GetNetId();
        bool sees = false;
        if (IsInView(watcher, enemy, viewDistance)) {
            rays -= static_cast<int>(sizeof LOOKED_AT / sizeof LOOKED_AT[0]);
            sees = IsInSight(watcher, enemy);
        }
        if (uint32_t *by = Find(enemy->GetNetId(), sees))
            *by = sees ? *by | bit : *by & ~bit;
    }

    // Those gone or seen by nobody left are forgotten.
    std::vector<S_Seen> still;
    for (C_Human *enemy : enemies) {
        const uint32_t *by = Find(enemy->GetNetId(), false);
        if (!by || !(*by & slots))
            continue;
        still.push_back({enemy->GetNetId(), *by & slots});
        blips.push_back(enemy);
    }
    m_seen.swap(still);
    radar.ShowOnly(blips);
}

}  // namespace net_compass

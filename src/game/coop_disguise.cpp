// (Port) Uniforms and disguise in co-op (game/coop_disguise.h).
#include "game/coop_disguise.h"

#include <algorithm>
#include <cmath>

#include "game/actors_module.h"
#include "game/controller_internal.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/soldier_tables.h"
#include "ls3d/i3d.h"

namespace coop_disguise {

namespace {

bool IsEnemys(const C_Human *human)
{
    return human->GetRole() == HUMAN_ROLE_ENEMY || human->GetRole() == HUMAN_ROLE_NPC_TEAM_5;
}

// The soldier's disguise deceives `watcher`, one of the enemy's.
bool Deceives(const C_Human *soldier, const C_Human *watcher)
{
    // (C_Human::IsFriendOf's rules for single player.)
    if (!Counts(soldier) || !GetGame()->IsUniformDisguise() || watcher->IsHostileToPlayers() || !(soldier->GetDisguise() > 0.0f))
        return false;
    const C_Item *uniform = soldier->GetUniformItem();
    const int side = uniform ? uniform->GetDef()->GetTeam() : SIDE_NEUTRAL;
    const int watcherSide = watcher->GetSide();
    return side == SIDE_NEUTRAL || watcherSide == SIDE_NEUTRAL || side == watcherSide;
}

}  // namespace

bool IsOn()
{
    return !IsLocalGame() && host_options::IsOn(host_options::DISGUISE);
}

bool Counts(const C_Human *soldier)
{
    return soldier->GetRole() == HUMAN_ROLE_PLAYER && IsServer() && IsOn();
}

bool IsFriend(const C_Human *watcher, const C_Human *other)
{
    // (The game asks about any actor.)
    return IsOn() && other->GetType() == ACTOR_HUMAN && IsEnemys(watcher) && (IsEnemys(other) || Deceives(other, watcher));
}

bool IsUniformLocked(const C_Human *human)
{
    return human->GetUnknown1A5() && !(human->GetRole() == HUMAN_ROLE_PLAYER && IsOn());
}

bool IsBetweenHumans(const C_Human *human, const C_Actor *from, int container, int otherContainer)
{
    return IsOn() && from && from != human && from->GetType() == ACTOR_HUMAN &&
           (container == ITEM_CONTAINER_UNIFORM || otherContainer == ITEM_CONTAINER_UNIFORM);
}

bool AllowsSwap(const C_Actor *one, const C_Actor *other)
{
    if (!IsOn() || !one || !other || one->GetType() != ACTOR_HUMAN || other->GetType() != ACTOR_HUMAN)
        return false;
    const C_Human *soldier = static_cast<const C_Human *>(one);
    const C_Human *tied = static_cast<const C_Human *>(other);
    // (Either may ask: the uniform is dragged from one to the other.)
    if (soldier->GetRole() != HUMAN_ROLE_PLAYER)
        std::swap(soldier, tied);
    if (soldier->GetRole() != HUMAN_ROLE_PLAYER || tied->GetRole() == HUMAN_ROLE_PLAYER)
        return false;
    if (!soldier->IsAlive() || soldier->IsUnconscious() || soldier->GetVehicle())
        return false;
    if (!tied->IsAlive() || !tied->IsUnconscious() || IsUniformLocked(tied) || tied->GetGroup() != soldier->GetGroup())
        return false;
    if (!soldier->GetFrame() || !tied->GetFrame())
        return false;
    const S_vector way = tied->GetFrame()->GetWorldPos() - soldier->GetFrame()->GetWorldPos();
    return std::sqrt(way.x * way.x + way.z * way.z) <= LATE_REACH && std::fabs(way.y) <= LATE_HEIGHT;
}

void OnAction(C_Human *soldier, int action)
{
    if (!Counts(soldier))
        return;
    // (As C_PlayerController::RequestAction on the player's own machine.)
    switch (action) {
    case CONTROLLER_ACTION_FIRE:
        soldier->SetDisguise(soldier_tables::Soldiers().disguise.shot);
        break;
    case CONTROLLER_ACTION_8:
    case CONTROLLER_ACTION_MELEE_2:
    case CONTROLLER_ACTION_START_THROW:
    case CONTROLLER_ACTION_START_THROW_2:
    case CONTROLLER_ACTION_START_BELT_THROW:
        soldier->SetDisguise(soldier_tables::Soldiers().disguise.action);
        break;
    default:
        break;
    }
}

int LevelOf(const C_Human *soldier)
{
    if (!Counts(soldier) || !(soldier->GetDisguise() > 0.0f))
        return 0;
    const float part = std::min(soldier->GetDisguise(), 100.0f) * 0.01f * static_cast<float>(LEVELS - 1);
    return std::clamp(static_cast<int>(std::ceil(part)), 1, LEVELS - 1);
}

float FromLevel(int level)
{
    return static_cast<float>(std::clamp(level, 0, LEVELS - 1)) * 100.0f / static_cast<float>(LEVELS - 1);
}

}  // namespace coop_disguise

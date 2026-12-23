// (Port) The knife's takedown (game/knife_takedown.h).
#include "game/knife_takedown.h"

#include <cmath>

#include "game/actors_module.h"
#include "game/collision.h"
#include "game/controller_internal.h"
#include "game/human.h"
#include "game/human_controller.h"
#include "game/human_internal.h"
#include "game/human_movement.h"
#include "game/improved_options.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/profile.h"
#include "game/world.h"
#include "ls3d/i3d.h"

namespace knife_takedown {

namespace {

// "Empty hands": the third item of the knives' behaviour.
constexpr int ITEM_EMPTY_HANDS = 65;

// Too near each other to tell a direction (m).
constexpr float NO_DISTANCE = 0.01f;

// The heights over the feet at which nothing may be between the two (m): a low wall's, the chest's.
constexpr float CLEAR_HEIGHTS[] = {0.5f, 1.2f};

// Not in the way: humans' volumes (standing and hit ones, bodies), and what does not stop a walking player's soldier
// (human_locomotion.cpp's TEST_TYPES and TEST_FLAGS: a door while it opens, a mine's trigger, leaves, the water).
constexpr uint32_t HUMAN_VOLUMES = 0x100 | 0x10000;
constexpr uint32_t PASSED_TYPES = HUMAN_VOLUMES | 0xC8002;
constexpr uint32_t PASSED_FLAGS = 0x230000;

// The rule's value of a host with the option (the original's games have 1 there).
constexpr int RULE_ORIGINAL = 1;
constexpr int RULE_TAKEDOWNS = 0x4B54;
bool g_hostHasIt = false;           // the last rules read

// `dir`'s part on the ground, of length 1 (false: none).
bool Level(const S_vector &dir, float &x, float &z)
{
    const float length = std::sqrt(dir.x * dir.x + dir.z * dir.z);
    if (!(length > 1e-4f))
        return false;
    x = dir.x / length;
    z = dir.z / length;
    return true;
}

// Where `victim` is turned. A client knows only where it looks: the server sends no more, and turns its model there.
const S_vector &TurnedTo(const C_Human *victim)
{
    return IsServer() ? victim->GetFacingDir() : victim->GetViewDir();
}

}  // namespace

bool IsOn()
{
    if (IsLocalGame())
        return improved::KnifeTakedown();
    if (!g_gameProfile.IsCooperativeGame())
        return false;
    return IsServer() ? improved::KnifeTakedown() : g_hostHasIt;
}

int WriteHostRule(int value, bool cooperative)
{
    return cooperative && improved::KnifeTakedown() ? RULE_TAKEDOWNS : value;
}

int ReadHostRule(int value)
{
    g_hostHasIt = value == RULE_TAKEDOWNS;
    return g_hostHasIt ? RULE_ORIGINAL : value;
}

bool ReachesBack(const S_vector &from, const S_vector &aim, const S_vector &victim, const S_vector &facing, S_Fit *fit,
                 bool late)
{
    if (!(std::fabs(victim.y - from.y) <= HEIGHT + (late ? LATE_HEIGHT : 0.0f)))
        return false;
    const S_vector way = victim - from;
    const float distance = std::sqrt(way.x * way.x + way.z * way.z);
    if (!(distance >= NO_DISTANCE && distance <= REACH + (late ? LATE_REACH : 0.0f)))
        return false;
    float wayX, wayZ, aimX, aimZ, facingX, facingZ;
    if (!Level(way, wayX, wayZ) || !Level(aim, aimX, aimZ) || !Level(facing, facingX, facingZ))
        return false;
    if (!(wayX * facingX + wayZ * facingZ > (late ? LATE_COS : REAR_COS)))
        return false;
    const float along = wayX * aimX + wayZ * aimZ;
    if (!(along > (late ? LATE_COS : AIM_COS)))
        return false;
    if (fit)
        *fit = {along, distance};
    return true;
}

bool IsBetter(const S_Fit &fit, const S_Fit &than)
{
    return fit.aim != than.aim ? fit.aim > than.aim : fit.distance < than.distance;
}

bool IsBlocked(const S_vector &from, const S_vector &victim, bool late)
{
    for (const float height : CLEAR_HEIGHTS) {
        if (late && height < LATE_CLEAR_HEIGHT)
            continue;
        const S_vector here(from.x, from.y + height, from.z), there(victim.x, victim.y + height, victim.z);
        // (Both ways: a triangle stops a ray only from its front.)
        if (g_collisionWorld.RayTest(here, there - here, nullptr, nullptr, PASSED_TYPES, PASSED_FLAGS) ||
            g_collisionWorld.RayTest(there, here - there, nullptr, nullptr, PASSED_TYPES, PASSED_FLAGS))
            return true;
    }
    return false;
}

bool IsKnife(const C_Item *item)
{
    return item && item->GetKind() == ITEM_KIND_WEAPON && item->GetDef()->GetBehaviour() == ITEM_BEHAVIOUR_MELEE &&
           item->GetTypeId() != ITEM_EMPTY_HANDS;
}

bool CanAttack(const C_Human *attacker)
{
    const C_HumanController *controller = attacker->GetController();
    return controller && !controller->HasOrder() && !(controller->GetMoveFlags() & (MOVE_LYING | MOVE_SWIMMING)) &&
           attacker->IsAlive() && !attacker->IsUnconscious() && !attacker->GetVehicle() && !attacker->GetCarried() &&
           attacker->GetBodyClimbState() == 0 && !attacker->IsBodyWorkState5() && !attacker->IsHandsItemPutAway();
}

bool CanBeVictim(const C_Human *attacker, const C_Human *victim)
{
    // (Its frame off: out of the world for now.)
    if (victim == attacker || victim->GetRole() == HUMAN_ROLE_PLAYER || !victim->GetFrame() || !victim->GetFrame()->IsOn() ||
        !victim->IsAlive() || !victim->GetController() || victim->IsUnconscious() ||
        victim->IsSurrendered() || victim->GetVehicle() || victim->GetStance() > HUMAN_STANCE_CROUCH ||
        victim->GetBodyClimbState() != 0 || victim->IsInWater())
        return false;
    // (A soldier in disguise is still the enemy's enemy. A neutral one the mission made hostile is only so from its side.)
    return attacker->IsHostileTo(victim) ||
           (victim->GetRole() == HUMAN_ROLE_NEUTRAL && victim->IsHostileTo(attacker));
}

bool IsLow(const C_Human *victim)
{
    return IsOn() && victim->GetStance() == HUMAN_STANCE_CROUCH;
}

C_Human *FindVictim(const C_Human *attacker, const S_vector &aim)
{
    if (!CanAttack(attacker) || !IsKnife(attacker->GetHandsItem()))
        return nullptr;
    const S_vector from = XYZ(attacker->GetPosition4());
    C_Human *best = nullptr;
    S_Fit bestFit;
    for (C_Actor *actor : g_actorsModule.GetActors()) {
        if (!actor || actor->GetType() != ACTOR_HUMAN)
            continue;
        C_Human *victim = static_cast<C_Human *>(actor);
        const S_vector pos = XYZ(victim->GetPosition4());
        S_Fit fit;
        if (!victim->GetController() || !ReachesBack(from, aim, pos, TurnedTo(victim), &fit) ||
            (best && !IsBetter(fit, bestFit)) || !CanBeVictim(attacker, victim) || IsBlocked(from, pos))
            continue;
        best = victim;
        bestFit = fit;
    }
    return best;
}

bool Allows(const C_Human *attacker, int victimId, int &low)
{
    // (Its own clock of the attacker's spawn protection: it runs ahead of the client's.)
    if (!IsOn() || !CanAttack(attacker) || !IsKnife(attacker->GetHandsItem()) ||
        attacker->GetAliveTime() < g_mpSettings->spawnProtection * 1000)
        return false;
    const C_Actor *actor = g_actorsModule.GetActorById(victimId);
    if (!actor || actor->GetType() != ACTOR_HUMAN)
        return false;
    const C_Human *victim = static_cast<const C_Human *>(actor);
    const S_vector from = XYZ(attacker->GetPosition4()), pos = XYZ(victim->GetPosition4());
    // (Its back as this machine has it, or as the clients see it: TurnedTo.)
    const S_vector &aim = attacker->GetViewDir();
    if (!CanBeVictim(attacker, victim) ||
        !(ReachesBack(from, aim, pos, victim->GetFacingDir(), nullptr, true) ||
          ReachesBack(from, aim, pos, victim->GetViewDir(), nullptr, true)) ||
        IsBlocked(from, pos, true))
        return false;
    // Not when someone else has begun it (the victim dies only at its next update).
    for (const C_Actor *other : g_actorsModule.GetActors()) {
        if (!other || other->GetType() != ACTOR_HUMAN)
            continue;
        const C_HumanController *controller = static_cast<const C_Human *>(other)->GetController();
        if (controller && controller->IsStabbing(victim))
            return false;
    }
    low = IsLow(victim) ? 1 : 0;
    return true;
}

}  // namespace knife_takedown

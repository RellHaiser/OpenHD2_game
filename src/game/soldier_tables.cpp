// OpenHD2's tables of the soldiers: what they can do, how the AI and the squad behave (see soldier_tables.h).
#include "game/soldier_tables.h"

#include <cmath>

#include "game/table_fields.h"

namespace soldier_tables {

namespace {

using namespace table_check;
using namespace table_fields;

constexpr float MANY = 60000.0f;                        // ms
constexpr float RANDOM = 32767.0f;                      // the largest of the dogs' random times (MsRand's)
constexpr double DEGREE = 3.14159265358979323846 / 180.0;

// --- the keys --------------------------------------------------------------------------------------

// The names of the weapons in squad.toml: C_SquadController::BuildWeaponPrefs has a bit for each, in this order.
const std::vector<std::string> &WeaponKinds()
{
    static const std::vector<std::string> kinds = {"sidearm", "smg", "rifle", "lmg", "launcher", "grenade",
                                                   "rifle_scoped", "rifle_silenced", "smg_silenced", "sidearm_silenced"};
    return kinds;
}

const Fields<S_Hits> &HitsFields()
{
    using T = S_Hits;
    static const Fields<T> fields = {
        Field("body", &T::body, 0.0f, 1000.0f, USE_RULE),
        Field("head", &T::head, 0.0f, 1000.0f, USE_RULE),
        Field("arms", &T::arms, 0.0f, 1000.0f, USE_RULE),
        Field("legs", &T::legs, 0.0f, 1000.0f, USE_RULE),
        Field("crippling_leg_hits", &T::cripplingLegHits, 0.0f, 1000.0f, USE_RULE),
        Field("weapon_drop", &T::weaponDrop, 1.0f, 32767.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Falls> &FallsFields()
{
    using T = S_Falls;
    static const Fields<T> fields = {
        Field("safe_height", &T::safeHeight, 0.0f, 1000.0f, USE_RULE),
        Field("damage", &T::damage, 0.0f, 100000.0f, USE_RULE),
        Field("water_height", &T::waterHeight, 0.0f, 1000.0f, USE_RULE),
        Field("water_damage", &T::waterDamage, 0.0f, 100000.0f, USE_RULE),
        Field("most_damage", &T::mostDamage, 0.0f, 100000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Landings> &LandingsFields()
{
    using T = S_Landings;
    static const Fields<T> fields = {
        Field("low", &T::low, 0.0f, 1000.0f, USE_RULE),
        Field("high", &T::high, 0.0f, 1000.0f, USE_RULE),
        Field("long", &T::longFall, 0.0f, 1000.0f, USE_RULE),
        Field("low_ahead", &T::lowAhead, 0.0f, 100.0f, USE_RULE),
        Field("high_ahead", &T::highAhead, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Climbs> &ClimbsFields()
{
    using T = S_Climbs;
    // (From a step on, to where the search for the obstacle's top ends: C_HumanSpecialMoves::TryClimbOver.)
    constexpr float STEP = 0.25f, TOP = 2.5f;
    static const Fields<T> fields = {
        Field("lowest", &T::lowest, STEP, TOP, USE_RULE),
        Field("step", &T::step, STEP, TOP, USE_RULE),
        Field("low", &T::low, STEP, TOP, USE_RULE),
        Field("medium", &T::medium, STEP, TOP, USE_RULE),
        Field("highest", &T::highest, STEP, TOP, USE_RULE),
    };
    return fields;
}

const Fields<S_Breath> &BreathFields()
{
    using T = S_Breath;
    static const Fields<T> fields = {
        Field("gasp_after", &T::gaspAfter, 0.0f, MANY, USE_RULE),
        Field("drown_after", &T::drownAfter, 0.0f, MANY, USE_RULE),
        Field("drown_damage", &T::drownDamage, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Stamina> &StaminaFields()
{
    using T = S_Stamina;
    static const Fields<T> fields = {
        Field("slow", &T::slow, 0.0f, 1000.0f, USE_RULE),
        Field("walk", &T::walk, 0.0f, 1000.0f, USE_RULE),
        Field("run", &T::run, 0.0f, 1000.0f, USE_RULE),
        Field("sprint", &T::sprint, 0.0f, 1000.0f, USE_RULE),
        Field("standing", &T::standing, 0.0f, 1000.0f, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 1000.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 1000.0f, USE_RULE),
        Field("dive", &T::dive, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_ActionTimes> &ActionTimesFields()
{
    using T = S_ActionTimes;
    static const Fields<T> fields = {
        Field("photo", &T::photo, 1.0f, MANY, USE_RULE),
        Field("defuse_mine", &T::defuseMine, 1.0f, MANY, USE_RULE),
        Field("lay_mine", &T::layMine, 1.0f, MANY, USE_RULE),
        Field("plant_explosive", &T::plantExplosive, 1.0f, MANY, USE_RULE),
        Field("disarm_explosive", &T::disarmExplosive, 1.0f, MANY, USE_RULE),
        Field("pick_up_body", &T::pickUpBody, 1.0f, MANY, USE_RULE),
        Field("pick_lock", &T::pickLock, 1.0f, MANY, USE_RULE),
        Field("cut_wire", &T::cutWire, 1.0f, MANY, USE_RULE),
        Field("heal", &T::heal, 1.0f, MANY, USE_RULE),
        Field("heal_self", &T::healSelf, 1.0f, MANY, USE_RULE),
        Field("tie_up", &T::tieUp, 1.0f, MANY, USE_RULE),
        Field("backstab", &T::backstab, 1.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Disguise> &DisguiseFields()
{
    using T = S_Disguise;
    static const Fields<T> fields = {
        Field("shot", &T::shot, -10000.0f, 100.0f, USE_RULE),
        Field("vehicle_shot", &T::vehicleShot, -10000.0f, 100.0f, USE_RULE),
        Field("action", &T::action, -10000.0f, 100.0f, USE_RULE),
        Field("run_over", &T::runOver, -10000.0f, 100.0f, USE_RULE),
        Field("gain", &T::gain, 0.0f, 100.0f, USE_RULE),
        Field("watched", &T::watched, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Experience> &ExperienceFields()
{
    using T = S_Experience;
    static const Fields<T> fields = {
        Field("kill", &T::kill, -100000.0f, 100000.0f),
        Field("unnoticed_kill", &T::unnoticedKill, -100000.0f, 100000.0f),
        Field("unnoticed_time", &T::unnoticedTime, 0.0f, 10000000.0f),
        Field("guard_kill", &T::guardKill, -100000.0f, 100000.0f),
        Field("friend_kill", &T::friendKill, -100000.0f, 100000.0f),
        Field("surrendered_kill", &T::surrenderedKill, -100000.0f, 100000.0f),
        Field("knock_out", &T::knockOut, -100000.0f, 100000.0f),
        Field("vehicle", &T::vehicle, -100000.0f, 100000.0f),
        Field("objective", &T::objective, -100000.0f, 100000.0f),
        Field("bonus_objective", &T::bonusObjective, -100000.0f, 100000.0f),
    };
    return fields;
}

const Fields<S_Training> &TrainingFields()
{
    using T = S_Training;
    static const Fields<T> fields = {
        Field("shooting_kill", &T::shootingKill, 0.0f, 100.0f),
        Field("shooting_most", &T::shootingMost, 0.0f, 100.0f),
        Field("stealth_unnoticed", &T::stealthUnnoticed, 0.0f, 100.0f),
        Field("stealth_guard", &T::stealthGuard, 0.0f, 100.0f),
        Field("stealth_sneaking", &T::stealthSneaking, 0.0f, 100.0f),
        Field("sneaking_time", &T::sneakingTime, 1.0f, 10000000.0f),
        Field("stealth_most", &T::stealthMost, 0.0f, 100.0f),
        Field("endurance_sprinting", &T::enduranceSprinting, 0.0f, 100.0f),
        Field("sprinting_time", &T::sprintingTime, 1.0f, 10000000.0f),
        Field("endurance_most", &T::enduranceMost, 0.0f, 100.0f),
        Field("first_aid_use", &T::firstAidUse, 0.0f, 100.0f),
        Field("first_aid_most", &T::firstAidMost, 0.0f, 100.0f),
        Field("lockpick_use", &T::lockpickUse, 0.0f, 100.0f),
        Field("lockpick_most", &T::lockpickMost, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_Ranks> &RanksFields()
{
    using T = S_Ranks;
    static const Fields<T> fields = {
        Field("experience", &T::experience, 0.0f, 100000000.0f),
        Field("others_least", &T::othersLeast, 0.0f, 100.0f),
        Field("others_more", &T::othersMore, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_MedalRules> &MedalRulesFields()
{
    using T = S_MedalRules;
    static const Fields<T> fields = {
        Field("victoria_cross", &T::victoriaCross, 0.0f, 100000000.0f),
        Field("military_cross", &T::militaryCross, 0.0f, 100000000.0f),
        Field("military_medal", &T::militaryMedal, 0.0f, 100000000.0f),
        Field("service_order", &T::serviceOrder, 0.0f, 100000000.0f),
        Field("conduct_medal", &T::conductMedal, 0.0f, 100000000.0f),
        Field("war_medal_missions", &T::warMedalMissions, 0.0f, 100000.0f),
        Field("war_medal_ranks", &T::warMedalRanks, 0.0f, 100.0f),
        Field("service_medal_missions", &T::serviceMedalMissions, 0.0f, 100000.0f),
        Field("service_medal_ranks", &T::serviceMedalRanks, 0.0f, 100.0f),
        Field("africa_medal_missions", &T::africaMedalMissions, 0.0f, 100000.0f),
        Field("africa_medal_ranks", &T::africaMedalRanks, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_Sight> &SightFields()
{
    using T = S_Sight;
    static const Fields<T> fields = {
        Field("half_angle", &T::halfAngle, 1.0f, 80.0f, USE_RULE),
        Field("player_half_angle", &T::playerHalfAngle, 1.0f, 80.0f, USE_RULE),
        Field("player_range", &T::playerRange, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Visibility> &VisibilityFields()
{
    using T = S_Visibility;
    static const Fields<T> fields = {
        Field("standing", &T::standing, 0.0f, 10000.0f, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 10000.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 10000.0f, USE_RULE),
        Field("noisy_standing", &T::noisyStanding, 0.0f, 10000.0f, USE_RULE),
        Field("noisy_crouching", &T::noisyCrouching, 0.0f, 10000.0f, USE_RULE),
        Field("noisy_lying", &T::noisyLying, 0.0f, 10000.0f, USE_RULE),
        Field("noisy_time", &T::noisyTime, 0.0f, 10000000.0f, USE_RULE),
        Field("noisy_time_squad", &T::noisyTimeSquad, 0.0f, 10000000.0f, USE_RULE),
        Field("enemy_least", &T::enemyLeast, 0.0f, 10000.0f, USE_RULE),
        Field("body", &T::body, 0.0f, 10000.0f, USE_RULE),
        Field("slow", &T::slow, 0.0f, 1000.0f, USE_RULE),
        Field("guard", &T::guard, 0.0f, 1000.0f, USE_RULE),
        Field("walk", &T::walk, 0.0f, 1000.0f, USE_RULE),
        Field("run", &T::run, 0.0f, 1000.0f, USE_RULE),
        Field("sprint", &T::sprint, 0.0f, 1000.0f, USE_RULE),
        Field("crouching_cover", &T::crouchingCover, 0.0f, 1.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Hearing> &HearingFields()
{
    using T = S_Hearing;
    static const Fields<T> fields = {
        Field("memory", &T::memory, 0.0f, MANY, USE_RULE),
        Field("deafened_time", &T::deafenedTime, 0.0f, MANY, USE_RULE),
        Field("deafened_share", &T::deafenedShare, 0.0f, 100.0f, USE_RULE),
        Field("bullet_hit", &T::bulletHit, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Targets> &TargetsFields()
{
    using T = S_Targets;
    static const Fields<T> fields = {
        Field("fires_back", &T::firesBack, -10000.0f, 10000.0f, USE_RULE),
        Field("player", &T::player, -10000.0f, 10000.0f, USE_RULE),
        Field("body_seen", &T::bodySeen, -10000.0f, 10000.0f, USE_RULE),
        Field("head_seen", &T::headSeen, -10000.0f, 10000.0f, USE_RULE),
        Field("legs_seen", &T::legsSeen, -10000.0f, 10000.0f, USE_RULE),
        Field("arm_seen", &T::armSeen, -10000.0f, 10000.0f, USE_RULE),
        Field("noisy", &T::noisy, -10000.0f, 10000.0f, USE_RULE),
        Field("standing", &T::standing, -10000.0f, 10000.0f, USE_RULE),
        Field("crouching", &T::crouching, -10000.0f, 10000.0f, USE_RULE),
        Field("ahead", &T::ahead, -10000.0f, 10000.0f, USE_RULE),
        Field("taken", &T::taken, -10000.0f, 10000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_GunTargets> &GunTargetsFields()
{
    using T = S_GunTargets;
    static const Fields<T> fields = {
        Field("nearness", &T::nearness, -10000.0f, 10000.0f, USE_RULE),
        Field("fires_back", &T::firesBack, -10000.0f, 10000.0f, USE_RULE),
        Field("in_reach", &T::inReach, -10000.0f, 10000.0f, USE_RULE),
        Field("noisy", &T::noisy, -10000.0f, 10000.0f, USE_RULE),
        Field("standing", &T::standing, -10000.0f, 10000.0f, USE_RULE),
        Field("crouching", &T::crouching, -10000.0f, 10000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Aim> &AimFields()
{
    using T = S_Aim;
    static const Fields<T> fields = {
        Field("skill", &T::skill, 0.0f, 1000.0f, USE_RULE),
        Field("standing", &T::standing, 0.0f, 1000.0f, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 1000.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 1000.0f, USE_RULE),
        Field("still", &T::still, 0.0f, 1000.0f, USE_RULE),
        Field("slow", &T::slow, 0.0f, 1000.0f, USE_RULE),
        Field("walk", &T::walk, 0.0f, 1000.0f, USE_RULE),
        Field("run", &T::run, 0.0f, 1000.0f, USE_RULE),
        Field("sprint", &T::sprint, 0.0f, 1000.0f, USE_RULE),
        Field("noisy", &T::noisy, 0.0f, 1000.0f, USE_RULE),
        Field("noisy_time", &T::noisyTime, 0.0f, MANY, USE_RULE),
        Field("automatic", &T::automatic, 0.0f, 1000.0f, USE_RULE),
        Field("sidearm", &T::sidearm, 0.0f, 1000.0f, USE_RULE),
        Field("squad", &T::squad, 0.0f, 100.0f),
        Field("launcher", &T::launcher, 0.0f, 1000.0f, USE_RULE),
        Field("launcher_skill", &T::launcherSkill, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_FireWait> &FireWaitFields()
{
    using T = S_FireWait;
    static const Fields<T> fields = {
        Field("near_range", &T::nearRange, 0.0f, 10000.0f, USE_RULE),
        Field("middle_range", &T::middleRange, 0.0f, 10000.0f, USE_RULE),
        Field("middle_wait", &T::middleWait, 0.0f, MANY, USE_RULE),
        Field("walking_wait", &T::walkingWait, 0.0f, MANY, USE_RULE),
        Field("far_wait", &T::farWait, 0.0f, 1000.0f, USE_RULE),
        Field("gun_wait", &T::gunWait, 0.0f, 1000.0f, USE_RULE),
        Field("gun_wait_unseen", &T::gunWaitUnseen, 0.0f, MANY, USE_RULE),
        Field("hit", &T::hit, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_GrenadeRules> &GrenadeRulesFields()
{
    using T = S_GrenadeRules;
    static const Fields<T> fields = {
        Field("wait", &T::wait, 0.0f, MANY, USE_RULE),
        Field("wait_alone", &T::waitAlone, 0.0f, 10000000.0f, USE_RULE),
        Field("first_wait", &T::firstWait, 0.0f, MANY, USE_RULE),
        Field("nearest", &T::nearest, 0.0f, 1000.0f, USE_RULE),
        Field("farthest", &T::farthest, 0.0f, 1000.0f, USE_RULE),
        Field("group", &T::group, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Aggressive> &AggressiveFields()
{
    using T = S_Aggressive;
    static const Fields<T> fields = {
        Field("alert_range", &T::alertRange, 0.0f, 1000000.0f, USE_RULE),
        Field("alert_time", &T::alertTime, 0.0f, 10000000.0f, USE_RULE),
        Field("least_health", &T::leastHealth, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Post> &PostFields()
{
    using T = S_Post;
    static const Fields<T> fields = {
        Field("post", &T::post, 0.0f, 1000.0f, USE_RULE),
        Field("alert_sight", &T::alertSight, 0.0f, 100.0f, USE_RULE),
        Field("alert_least", &T::alertLeast, 0.0f, 10000.0f, USE_RULE),
        Field("alert_time", &T::alertTime, 0.0f, 10000000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Memory> &MemoryFields()
{
    using T = S_Memory;
    static const Fields<T> fields = {
        Field("lost_enemy", &T::lostEnemy, 0.0f, 10000000.0f, USE_RULE),
        Field("sound", &T::sound, 0.0f, 10000000.0f, USE_RULE),
        Field("shot_at", &T::shotAt, 0.0f, 10000000.0f, USE_RULE),
        Field("hit", &T::hit, 0.0f, 10000000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Search> &SearchFields()
{
    using T = S_Search;
    static const Fields<T> fields = {
        Field("look", &T::look, 0.0f, MANY, USE_RULE),
        Field("look_aggressive", &T::lookAggressive, 0.0f, MANY, USE_RULE),
        Field("cover_range", &T::coverRange, 0.0f, 10000.0f, USE_RULE),
        Field("cover_reach", &T::coverReach, 0.0f, 1000.0f, USE_RULE),
        Field("run_range", &T::runRange, 0.0f, 10000.0f, USE_RULE),
        Field("walk_range", &T::walkRange, 0.0f, 10000.0f, USE_RULE),
        Field("slow_down", &T::slowDown, 0.0f, 1000.0f, USE_RULE),
        Field("sneak", &T::sneak, 0.0f, 1000.0f, USE_RULE),
        Field("near", &T::nearRange, 0.0f, 1000.0f, USE_RULE),
        Field("near_look", &T::nearLook, 0.0f, MANY, USE_RULE),
        Field("moved", &T::moved, 0.0f, 1000.0f, USE_RULE),
        Field("other_range", &T::otherRange, 0.0f, 10000.0f, USE_RULE),
        Field("other_look", &T::otherLook, 0.0f, MANY, USE_RULE),
        Field("aim_time", &T::aimTime, 0.0f, MANY, USE_RULE),
        Field("around", &T::around, 0.0f, 1000.0f, USE_RULE),
        Field("around_chance", &T::aroundChance, 0.0f, 100.0f, USE_RULE),
        Field("again_chance", &T::againChance, 0.0f, 100.0f, USE_RULE),
        Field("wait", &T::wait, 0.0f, 10000000.0f, USE_RULE),
        Field("wait_nothing", &T::waitNothing, 0.0f, 10000000.0f, USE_RULE),
        Field("home_time", &T::homeTime, 0.0f, 10000000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Fight> &FightFields()
{
    using T = S_Fight;
    static const Fields<T> fields = {
        Field("search_after", &T::searchAfter, 0.0f, MANY, USE_RULE),
        Field("lying_range", &T::lyingRange, 0.0f, 10000.0f, USE_RULE),
        Field("target_least", &T::targetLeast, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Attack> &AttackFields()
{
    using T = S_Attack;
    static const Fields<T> fields = {
        Field("stay_time", &T::stayTime, 0.0f, 10000000.0f, USE_RULE),
        Field("cover_time", &T::coverTime, 0.0f, 10000000.0f, USE_RULE),
        Field("fire_time", &T::fireTime, 0.0f, MANY, USE_RULE),
        Field("cover_reach", &T::coverReach, 0.0f, 1000.0f, USE_RULE),
        Field("retreat_reach", &T::retreatReach, 0.0f, 1000.0f, USE_RULE),
        Field("retreat_least", &T::retreatLeast, 0.0f, 1000.0f, USE_RULE),
        Field("approach_reach", &T::approachReach, 0.0f, 1000.0f, USE_RULE),
        Field("run_time", &T::runTime, 0.0f, MANY, USE_RULE),
        Field("run_stop", &T::runStop, 0.0f, 1000.0f, USE_RULE),
        Field("run_cover_reach", &T::runCoverReach, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Guard> &GuardFields()
{
    using T = S_Guard;
    static const Fields<T> fields = {
        Field("fire_time", &T::fireTime, 0.0f, MANY, USE_RULE),
        Field("near", &T::nearRange, 0.0f, 1000.0f, USE_RULE),
        Field("fire_time_near", &T::fireTimeNear, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_LauncherRules> &LauncherRulesFields()
{
    using T = S_LauncherRules;
    static const Fields<T> fields = {
        Field("take_time", &T::takeTime, 0.0f, MANY, USE_RULE),
        Field("range", &T::range, 0.0f, 1000.0f, USE_RULE),
        Field("front_range", &T::frontRange, 0.0f, 1000.0f, USE_RULE),
        Field("reach", &T::reach, 0.0f, 1000.0f, USE_RULE),
        Field("give_up", &T::giveUp, 0.0f, 1000.0f, USE_RULE),
        Field("fire_time", &T::fireTime, 0.0f, MANY, USE_RULE),
        Field("fire_time_moved", &T::fireTimeMoved, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Hide> &HideFields()
{
    using T = S_Hide;
    static const Fields<T> fields = {
        Field("least", &T::least, 0.0f, 1000.0f, USE_RULE),
        Field("reach", &T::reach, 0.0f, 1000.0f, USE_RULE),
        Field("cover_range", &T::coverRange, 0.0f, 1000.0f, USE_RULE),
        Field("flee", &T::flee, 0.0f, 1000.0f, USE_RULE),
        Field("flee_post", &T::fleePost, 0.0f, 1000.0f, USE_RULE),
        Field("run_range", &T::runRange, 0.0f, 1000.0f, USE_RULE),
        Field("near", &T::nearRange, 0.0f, 1000.0f, USE_RULE),
        Field("time", &T::time, 0.0f, MANY, USE_RULE),
        Field("time_moved", &T::timeMoved, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Gunner> &GunnerFields()
{
    using T = S_Gunner;
    static const Fields<T> fields = {
        Field("fire_time", &T::fireTime, 0.0f, MANY, USE_RULE),
        Field("fire_time_sound", &T::fireTimeSound, 0.0f, MANY, USE_RULE),
        Field("fire_time_body", &T::fireTimeBody, 0.0f, MANY, USE_RULE),
        Field("watch", &T::watch, 0.0f, 10000000.0f, USE_RULE),
        Field("leave_range", &T::leaveRange, 0.0f, 1000.0f, USE_RULE),
        Field("leave_range_aside", &T::leaveRangeAside, 0.0f, 1000.0f, USE_RULE),
        Field("scatter", &T::scatter, 0.0f, 10.0f, USE_RULE),
        Field("cannon_scatter", &T::cannonScatter, 0.0f, 10.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_FixedGun> &FixedGunFields()
{
    using T = S_FixedGun;
    static const Fields<T> fields = {
        Field("reach", &T::reach, 0.0f, 1000.0f, USE_RULE),
        Field("enemy_least", &T::enemyLeast, 0.0f, 1000.0f, USE_RULE),
        Field("enemy_aside", &T::enemyAside, 0.0f, 1000.0f, USE_RULE),
        Field("reach_calm", &T::reachCalm, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Sniper> &SniperFields()
{
    using T = S_Sniper;
    static const Fields<T> fields = {
        Field("fire_time", &T::fireTime, 0.0f, MANY, USE_RULE),
        Field("turn_time", &T::turnTime, 0.0f, MANY, USE_RULE),
        Field("wait", &T::wait, 0.0f, 10000000.0f, USE_RULE),
        Field("wait_passive", &T::waitPassive, 0.0f, 10000000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Morale> &MoraleFields()
{
    using T = S_Morale;
    static const Fields<T> fields = {
        Field("brave", &T::brave, 0.0f, 101.0f, USE_RULE),
        Field("steady", &T::steady, 0.0f, 101.0f, USE_RULE),
        Field("broken", &T::broken, 0.0f, 101.0f, USE_RULE),
        Field("recovered", &T::recovered, 0.0f, 101.0f, USE_RULE),
        Field("time", &T::time, 1.0f, MANY, USE_RULE),
        Field("gain", &T::gain, -100.0f, 100.0f, USE_RULE),
        Field("body", &T::body, -100.0f, 100.0f, USE_RULE),
        Field("killed_enemy", &T::killedEnemy, -100.0f, 100.0f, USE_RULE),
        Field("shot_at", &T::shotAt, -100.0f, 100.0f, USE_RULE),
        Field("hit", &T::hit, -100.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Broken> &BrokenFields()
{
    using T = S_Broken;
    static const Fields<T> fields = {
        Field("surrender_range", &T::surrenderRange, 0.0f, 1000.0f, USE_RULE),
        Field("flee_distance", &T::fleeDistance, 1.0f, 1000.0f, USE_RULE),
        Field("run_range", &T::runRange, 0.0f, 1000.0f, USE_RULE),
        Field("calm_time", &T::calmTime, 0.0f, MANY, USE_RULE),
        Field("fight_range", &T::fightRange, 0.0f, 1000.0f, USE_RULE),
        Field("fight_time", &T::fightTime, 0.0f, MANY, USE_RULE),
        Field("unarmed_time", &T::unarmedTime, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Dog> &DogFields()
{
    using T = S_Dog;
    static const Fields<T> fields = {
        Field("attack_wait", &T::attackWait, 0.0f, MANY, USE_RULE),
        Field("lunge_range", &T::lungeRange, 0.1f, 1000.0f, USE_RULE),
        Field("bite_range", &T::biteRange, 0.0f, 100.0f, USE_RULE),
        Field("bite_range_running", &T::biteRangeRunning, 0.0f, 100.0f, USE_RULE),
        Field("bite_reach", &T::biteReach, 0.0f, 100.0f, USE_RULE),
        Field("near", &T::nearRange, 0.0f, 100.0f, USE_RULE),
        Field("defensive_range", &T::defensiveRange, 0.0f, 1000.0f, USE_RULE),
        Field("bark", &T::bark, 0.0f, RANDOM, USE_RULE),
        Field("notice_bark", &T::noticeBark, 0.0f, RANDOM, USE_RULE),
        Field("idle_bark", &T::idleBark, 0.0f, RANDOM, USE_RULE),
        Field("memory", &T::memory, 0.0f, MANY, USE_RULE),
        Field("run_distance", &T::runDistance, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_DogSight> &DogSightFields()
{
    using T = S_DogSight;
    static const Fields<T> fields = {
        Field("half_angle", &T::halfAngle, 1.0f, 80.0f, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 100.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 100.0f, USE_RULE),
        Field("slow", &T::slow, 0.0f, 100.0f, USE_RULE),
        Field("walk", &T::walk, 0.0f, 100.0f, USE_RULE),
        Field("run", &T::run, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_DogHearing> &DogHearingFields()
{
    using T = S_DogHearing;
    static const Fields<T> fields = {
        Field("steps_slow", &T::stepsSlow, 0.0f, 1000.0f, USE_RULE),
        Field("steps_walk", &T::stepsWalk, 0.0f, 1000.0f, USE_RULE),
        Field("steps_run", &T::stepsRun, 0.0f, 1000.0f, USE_RULE),
        Field("steps_sprint", &T::stepsSprint, 0.0f, 1000.0f, USE_RULE),
        Field("speech", &T::speech, 0.0f, 1000.0f, USE_RULE),
        Field("things", &T::things, 0.0f, 1000.0f, USE_RULE),
        Field("weapon", &T::weapon, 0.0f, 1000.0f, USE_RULE),
        Field("shot", &T::shot, 0.0f, 1000.0f, USE_RULE),
        Field("notice", &T::notice, 0.0f, 1000000.0f, USE_RULE),
        Field("alarm", &T::alarm, 0.0f, 1000000.0f, USE_RULE),
        Field("attack", &T::attack, 0.0f, 1000000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_SquadSight> &SquadSightFields()
{
    using T = S_SquadSight;
    static const Fields<T> fields = {
        Field("half_angle", &T::halfAngle, 1.0f, 80.0f),
        Field("range", &T::range, 0.0f, 100.0f),
        Field("dog_half_angle", &T::dogHalfAngle, 1.0f, 80.0f),
        Field("dog_range", &T::dogRange, 0.0f, 10000.0f),
    };
    return fields;
}

const Fields<S_SquadWeapons> &SquadWeaponsFields()
{
    using T = S_SquadWeapons;
    static const Fields<T> fields = {
        Names("silent", &T::silent, WeaponKinds()),
        Names("indoors", &T::indoors, WeaponKinds()),
        Names("no_target", &T::noTarget, WeaponKinds()),
        Names("soldier_near", &T::soldierNear, WeaponKinds()),
        Names("soldier_middle", &T::soldierMiddle, WeaponKinds()),
        Names("soldier_far", &T::soldierFar, WeaponKinds()),
        Names("vehicle_near", &T::vehicleNear, WeaponKinds()),
        Names("vehicle_middle", &T::vehicleMiddle, WeaponKinds()),
        Names("vehicle_far", &T::vehicleFar, WeaponKinds()),
        Field("near_range", &T::nearRange, 0.0f, 10000.0f),
        Field("far_range", &T::farRange, 0.0f, 10000.0f),
        Field("smg_range", &T::smgRange, 0.0f, 10000.0f),
        Field("sidearm_range", &T::sidearmRange, 0.0f, 10000.0f),
        Field("launcher_range", &T::launcherRange, 0.0f, 10000.0f),
        Field("grenade_range", &T::grenadeRange, 0.0f, 10000.0f),
        Field("check_time", &T::checkTime, 0.0f, MANY),
        Field("check_time_enemies", &T::checkTimeEnemies, 0.0f, MANY),
        Field("switch_time", &T::switchTime, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_SquadAlerts> &SquadAlertsFields()
{
    using T = S_SquadAlerts;
    static const Fields<T> fields = {
        Field("enemy_seen", &T::enemySeen, 0.0f, MANY),
        Field("enemy_lost", &T::enemyLost, 0.0f, MANY),
        Field("enemy_killed", &T::enemyKilled, 0.0f, MANY),
        Field("body", &T::body, 0.0f, MANY),
        Field("shot_at", &T::shotAt, 0.0f, MANY),
        Field("hit", &T::hit, 0.0f, MANY),
        Field("steps", &T::steps, 0.0f, MANY),
        Field("gunfire", &T::gunfire, 0.0f, MANY),
        Field("bullet_hit", &T::bulletHit, 0.0f, MANY),
        Field("threat_range", &T::threatRange, 0.0f, 10000.0f),
        Field("friendly_fire", &T::friendlyFire, 0.0f, 1000000.0f),
    };
    return fields;
}

const Fields<S_SquadHealing> &SquadHealingFields()
{
    using T = S_SquadHealing;
    static const Fields<T> fields = {
        Field("least_skill", &T::leastSkill, 0.0f, 100.0f),
        Field("below_health", &T::belowHealth, 0.0f, 100.0f),
        Field("calm_time", &T::calmTime, 0.0f, MANY),
        Field("wait", &T::wait, 0.0f, 10000.0f),
        Field("wait_more", &T::waitMore, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_SquadFollowing> &SquadFollowingFields()
{
    using T = S_SquadFollowing;
    static const Fields<T> fields = {
        Field("delay", &T::delay, 0.0f, MANY),
        Field("run_distance", &T::runDistance, 0.0f, 10000.0f),
        Field("catch_up", &T::catchUp, 0.0f, 10000.0f),
        Field("slow_down", &T::slowDown, 0.0f, 10000.0f),
        Field("catch_up_waiting", &T::catchUpWaiting, 0.0f, 10000.0f),
        Field("slow_down_waiting", &T::slowDownWaiting, 0.0f, 10000.0f),
        Field("room_standing", &T::roomStanding, 0.0f, 100.0f),
        Field("room_crouching", &T::roomCrouching, 0.0f, 100.0f),
        Field("room_lying", &T::roomLying, 0.0f, 100.0f),
        Field("release_range", &T::releaseRange, 0.0f, 10000.0f),
        Field("grenade_range", &T::grenadeRange, 0.0f, 10000.0f),
    };
    return fields;
}

// The places place_1 and so on: `at(object, i)` is the first of the numbers of one.
template <class T, class F> void AddPlaces(Fields<T> &fields, int count, size_t numbers, E_Use use, F at)
{
    static const char *const KEYS[] = {"place_1", "place_2",  "place_3",  "place_4",  "place_5",  "place_6",  "place_7",  "place_8",
                                       "place_9", "place_10", "place_11", "place_12", "place_13", "place_14", "place_15", "place_16"};
    static_assert(sizeof KEYS / sizeof *KEYS >= SQUAD_PLACES && SQUAD_PLACES >= FORMATION_PLACES && SQUAD_PLACES >= COVER_PLACES);
    for (int i = 0; i < count; ++i) {
        S_Field<T> field;
        field.key = KEYS[i];
        field.kind = FIELD_FLOAT;
        field.count = numbers;
        field.smallest = -100.0f;
        field.largest = 100.0f;
        field.use = use;
        field.place = [at, i](T &object) -> void * { return at(object, i); };
        fields.push_back(field);
    }
}

const Fields<S_SquadPlaces> &SquadPlacesFields()
{
    static const Fields<S_SquadPlaces> fields = [] {
        Fields<S_SquadPlaces> places;
        AddPlaces(places, SQUAD_PLACES, 2, USE_LOOK, [](S_SquadPlaces &object, int i) { return object.places[i]; });
        return places;
    }();
    return fields;
}

const Fields<S_SquadCommands> &SquadCommandsFields()
{
    using T = S_SquadCommands;
    static const Fields<T> fields = {
        Field("range", &T::range, 0.0f, 10000.0f),
        Field("idle_gap", &T::idleGap, 0.0f, MANY),
        Field("traitor_time", &T::traitorTime, 1.0f, MANY),
        Field("formation_wait", &T::formationWait, 0.0f, MANY),
        Field("throw_least", &T::throwLeast, 0.0f, 100.0f),
        Field("engage", &T::engage, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_SquadSpeech> &SquadSpeechFields()
{
    using T = S_SquadSpeech;
    static const Fields<T> fields = {
        Field("enemy_seen", &T::enemySeen, 0.0f, MANY),
        Field("enemy_lost", &T::enemyLost, 0.0f, MANY),
        Field("under_fire", &T::underFire, 0.0f, MANY),
        Field("noise", &T::noise, 0.0f, MANY),
        Field("enemy_hit", &T::enemyHit, 0.0f, MANY),
        Field("in_the_way", &T::inTheWay, 0.0f, MANY),
        Field("weapon_lost", &T::weaponLost, 0.0f, MANY),
        Field("other", &T::other, 0.0f, MANY),
        Field("leader", &T::leader, 0.0f, MANY),
        Field("far_enemy", &T::farEnemy, 0.0f, 10000.0f),
    };
    return fields;
}

const Fields<S_SquadCover> &SquadCoverFields()
{
    using T = S_SquadCover;
    static const Fields<T> fields = [] {
        Fields<T> all = {
            Field("ahead", &T::ahead, 0.0f, 100.0f),
            Field("range", &T::range, 0.0f, 99.0f),
            Field("rise", &T::rise, 0.0f, 100.0f),
            Field("apart", &T::apart, 0.0f, 100.0f),
            Field("walk_range", &T::walkRange, 0.0f, 99.0f),
            Field("aim", &T::aim, 1.0f, 1000.0f),
            Field("crouch_one_in", &T::crouchOneIn, 1.0f, 32767.0f),
        };
        AddPlaces(all, COVER_PLACES, 2, USE_LOOK, [](T &object, int i) { return object.places[i]; });
        return all;
    }();
    return fields;
}

const Fields<S_SquadBounds> &SquadBoundsFields()
{
    using T = S_SquadBounds;
    static const Fields<T> fields = {
        Field("distance", &T::distance, 1.0f, 1000.0f),
        Field("hops", &T::hops, 1.0f, 100.0f),
        Field("least", &T::least, 0.0f, 100.0f),
        Field("apart", &T::apart, 0.0f, MANY),
        Field("wait", &T::wait, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_SquadDoors> &SquadDoorsFields()
{
    using T = S_SquadDoors;
    static const Fields<T> fields = {
        Field("first", &T::first, 0.0f, 10.0f),
        Field("second", &T::second, 0.0f, 10.0f),
        Field("through", &T::through, 0.0f, 10.0f),
        Field("second_after", &T::secondAfter, 0.0f, MANY),
        Field("thrower_before", &T::throwerBefore, 0.0f, 10.0f),
        Field("thrower_beside", &T::throwerBeside, 0.0f, 10.0f),
        Field("thrower_near", &T::throwerNear, 0.05f, 10.0f),
        Field("throw_ahead", &T::throwAhead, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_SquadLadders> &SquadLaddersFields()
{
    using T = S_SquadLadders;
    static const Fields<T> fields = {
        Field("first_before", &T::firstBefore, 0.0f, 10.0f),
        Field("first_beside", &T::firstBeside, 0.0f, 10.0f),
        Field("second", &T::second, 0.0f, 10.0f),
        Field("third", &T::third, 0.0f, 10.0f),
        Field("beyond", &T::beyond, 0.0f, 10.0f),
        Field("second_after", &T::secondAfter, 0.0f, MANY),
        Field("third_after", &T::thirdAfter, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_SquadAttention> &SquadAttentionFields()
{
    using T = S_SquadAttention;
    static const Fields<T> fields = {
        Field("enemy_lost", &T::enemyLost, 0.0f, MANY),
        Field("enemy_killed", &T::enemyKilled, 0.0f, MANY),
        Field("shot_at", &T::shotAt, 0.0f, MANY),
        Field("sound", &T::sound, 0.0f, MANY),
        Field("hit", &T::hit, 0.0f, MANY),
        Field("head", &T::head, 0.0f, MANY),
        Field("body", &T::body, 0.0f, MANY),
    };
    return fields;
}

const Fields<S_MoveSpeeds> &SpeedFields()
{
    using T = S_MoveSpeeds;
    static const Fields<T> fields = {
        Field("standing", &T::standing, 0.0f, 20.0f, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 20.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 20.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_FormationRules> &FormationRulesFields()
{
    static const Fields<S_FormationRules> fields = {Field("apart", &S_FormationRules::apart, 0.0f, 100.0f, USE_RULE)};
    return fields;
}

const Fields<S_FormationSpread> &FormationSpreadFields()
{
    using T = S_FormationSpread;
    static const Fields<T> fields = {
        Field("start", &T::start, 0.0f, 100.0f),
        Field("most", &T::most, 0.0f, 100.0f),
        Field("nearest", &T::nearest, 0.1f, 100.0f),
        Field("step", &T::step, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_Formation> &FormationFields()
{
    static const Fields<S_Formation> fields = [] {
        Fields<S_Formation> places;
        AddPlaces(places, FORMATION_PLACES, 4, USE_RULE, [](S_Formation &object, int i) { return object.places[i]; });
        return places;
    }();
    return fields;
}

}  // namespace

// --- the files' tables (see table_fields.h) -------------------------------------------------------

template <class F> static void ForEach(S_Soldiers &table, F section)
{
    section("hits", table.hits, HitsFields());
    section("falls", table.falls, FallsFields());
    section("landings", table.landings, LandingsFields());
    section("climbs", table.climbs, ClimbsFields());
    section("breath", table.breath, BreathFields());
    section("stamina", table.stamina, StaminaFields());
    section("actions", table.actions, ActionTimesFields());
    section("disguise", table.disguise, DisguiseFields());
    section("experience", table.experience, ExperienceFields());
    section("training", table.training, TrainingFields());
    section("ranks", table.ranks, RanksFields());
    section("medals", table.medals, MedalRulesFields());
    static const char *const WAYS[MOVE_WAYS] = {"forward", "back", "left", "right", "forward_left", "forward_right", "back_left", "back_right",
                                                "jump", "jump_up", "jump_crouched", "swim", "dive"};
    for (int i = 0; i < MOVE_WAYS; ++i)
        section(std::string("speeds.") + WAYS[i], table.speeds[i], SpeedFields());
}
template <class F> static void ForEach(S_Ai &table, F section)
{
    section("sight", table.sight, SightFields());
    section("visibility", table.visibility, VisibilityFields());
    section("hearing", table.hearing, HearingFields());
    section("targets", table.targets, TargetsFields());
    section("gun_targets", table.gunTargets, GunTargetsFields());
    section("aim", table.aim, AimFields());
    section("fire_wait", table.fireWait, FireWaitFields());
    section("grenades", table.grenades, GrenadeRulesFields());
    section("aggressive", table.aggressive, AggressiveFields());
    section("defensive", table.defensive, PostFields());
    section("passive", table.passive, PostFields());
    section("memory", table.memory, MemoryFields());
    section("search", table.search, SearchFields());
    section("fight", table.fight, FightFields());
    section("attack", table.attack, AttackFields());
    section("guard", table.guard, GuardFields());
    section("launcher", table.launcher, LauncherRulesFields());
    section("hide", table.hide, HideFields());
    section("gunner", table.gunner, GunnerFields());
    section("fixed_gun", table.fixedGun, FixedGunFields());
    section("sniper", table.sniper, SniperFields());
    section("morale", table.morale, MoraleFields());
    section("broken", table.broken, BrokenFields());
    section("dog", table.dog, DogFields());
    section("dog_sight", table.dogSight, DogSightFields());
    section("dog_hearing", table.dogHearing, DogHearingFields());
}
template <class F> static void ForEach(S_Squad &table, F section)
{
    section("sight", table.sight, SquadSightFields());
    section("weapons", table.weapons, SquadWeaponsFields());
    section("alerts", table.alerts, SquadAlertsFields());
    section("healing", table.healing, SquadHealingFields());
    section("following", table.following, SquadFollowingFields());
    section("attention", table.attention, SquadAttentionFields());
    section("commands", table.commands, SquadCommandsFields());
    section("speech", table.speech, SquadSpeechFields());
    section("move_to", table.moveTo, SquadPlacesFields());
    section("cover", table.cover, SquadCoverFields());
    section("bounds", table.bounds, SquadBoundsFields());
    section("doors", table.doors, SquadDoorsFields());
    section("ladders", table.ladders, SquadLaddersFields());
}
template <class F> static void ForEach(S_Formations &table, F section)
{
    section("rules", table.rules, FormationRulesFields());
    section("squad", table.squad, FormationSpreadFields());
    for (int i = 0; i < FORMATIONS; ++i)
        section("formations." + std::to_string(i), table.types[i], FormationFields());
}

namespace {

float Radians(float degrees) { return static_cast<float>(static_cast<double>(degrees) * DEGREE); }

void ReadSoldiers(S_Soldiers &soldiers, Problems &problems) { ReadFile("soldiers", soldiers, problems); }

void ReadAi(S_Ai &ai, Problems &problems)
{
    ReadFile("ai", ai, problems);
    ai.sight.playerCosine = static_cast<float>(std::cos(static_cast<double>(ai.sight.playerHalfAngle) * DEGREE));
    ai.sight.playerHalfAngle = Radians(ai.sight.playerHalfAngle);
    ai.dogSight.halfAngle = Radians(ai.dogSight.halfAngle);
}

void ReadSquad(S_Squad &squad, Problems &problems)
{
    ReadFile("squad", squad, problems);
    squad.sight.dogHalfAngle = Radians(squad.sight.dogHalfAngle);
    squad.bounds.part = 1.0f / static_cast<float>(squad.bounds.hops);
}

void ReadFormations(S_Formations &formations, Problems &problems) { ReadFile("formations", formations, problems); }

using SoldierTable = C_Table<S_Soldiers, &ReadSoldiers>;
using AiTable = C_Table<S_Ai, &ReadAi>;
using SquadTable = C_Table<S_Squad, &ReadSquad>;
using FormationTable = C_Table<S_Formations, &ReadFormations>;

}  // namespace

const S_Soldiers &Soldiers() { return SoldierTable::Get(); }
const S_Ai &Ai() { return AiTable::Get(); }
const S_Squad &Squad() { return SquadTable::Get(); }
const S_Formations &Formations() { return FormationTable::Get(); }

float MoveSpeed(int way, int pace, int stance)
{
    const S_MoveSpeeds &speeds = Soldiers().speeds[way];
    return (stance == 2 ? speeds.lying : stance == 1 ? speeds.crouching : speeds.standing)[pace];
}

float MedkitUse(int firstAid, int health)
{
    return ((100.0f - static_cast<float>(firstAid)) * 0.01f + 1.0f) * static_cast<float>(health);
}

void AddTo(C_Fnv &sum)
{
    AddRules(sum, Soldiers());
    AddRules(sum, Ai());
    AddRules(sum, Squad());
    AddRules(sum, Formations());
}

void Forget()
{
    SoldierTable::Forget();
    AiTable::Forget();
    SquadTable::Forget();
    FormationTable::Forget();
}

void Describe(table_schema::S_Schema &schema)
{
    table_fields::DescribeFile<S_Soldiers>("soldiers", schema);
    table_fields::DescribeFile<S_Ai>("ai", schema);
    table_fields::DescribeFile<S_Squad>("squad", schema);
    table_fields::DescribeFile<S_Formations>("formations", schema);
}

}  // namespace soldier_tables

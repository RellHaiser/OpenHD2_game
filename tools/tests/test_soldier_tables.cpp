// The tables of the soldiers (src/game/soldier_tables.h): that data/tables' files have the original's numbers, what a file of
// the game's folder changes, what a wrong one does, and what is in the checksum. The numbers here are those that the
// original's code has.
#include "game/soldier_tables.h"

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "../harness/script_module/formation_tables.inc"
#include "ls3d/rw_data.h"
#include "game/table_fields.h"
#include "table_files.h"

using namespace soldier_tables;

// (No Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

// Whether the span has the original's two numbers: `r * more + least`.
bool Is(const S_Span &span, float more, float least) { return span.more == more && span.least == least; }
bool Is(const float (&pair)[2], float first, float second) { return pair[0] == first && pair[1] == second; }
bool Is(const int (&pair)[2], int first, int second) { return pair[0] == first && pair[1] == second; }
// Whether a distance's square is the original's (in memory, not in an x87 register).
bool Squared(float distance, float square)
{
    const volatile float product = distance * distance;
    return product == square;
}

// --- soldiers.toml

void TestSoldiers()
{
    const S_Soldiers &table = Soldiers();
    const S_Hits &hits = table.hits;
    CHECK(hits.body == 1.0f && hits.head == 5.0f && hits.arms == 0.2 && hits.legs == 0.33 && hits.cripplingLegHits == 3 && hits.weaponDrop == 20);
    const S_Falls &falls = table.falls;
    CHECK(falls.safeHeight == 3.0f && falls.damage == 240.0f && falls.waterHeight == 6.0f && falls.waterDamage == 60.0f && falls.mostDamage == 1000.0f);
    // The original writes the water's damage in two ways.
    for (float fall = 6.0f; fall < 60.0f; fall += 0.037f) {
        const volatile float original = (fall - 6.0f) * 240.0f * 0.25f, ours = (fall - falls.waterHeight) * falls.waterDamage;
        CHECK(original == ours);
    }
    CHECK(table.breath.gaspAfter == 7499 + 1 && table.breath.drownAfter == 30000 && table.breath.drownDamage == 0.08f);
    const S_Stamina &stamina = table.stamina;
    CHECK(stamina.slow == 1.5f && stamina.walk == 1.0f && stamina.run == 1.0f && stamina.sprint == 20.0f && stamina.standing == 2.0f &&
          stamina.crouching == 4.0f && stamina.lying == 6.0f && stamina.dive == 10.0f);
    const S_ActionTimes &actions = table.actions;
    CHECK(actions.photo == 2000 && actions.defuseMine == 4000 && actions.layMine == 2000 && actions.plantExplosive == 3000);
    CHECK(actions.disarmExplosive == 4000 && actions.pickUpBody == 1500 && actions.cutWire == 3900 && actions.heal == 3000);
    CHECK(actions.healSelf == 3000 && actions.tieUp == 5000 && actions.backstab == 1000 && Is(actions.pickLock, 5000.0f, 500.0f));
    const S_Disguise &disguise = table.disguise;
    CHECK(disguise.shot == -30.0f && disguise.vehicleShot == -10.0f && disguise.action == -10.0f && disguise.runOver == -30.0f &&
          disguise.gain == 0.5f && -disguise.watched == -1.0f);
    const S_Experience &points = table.experience;
    CHECK(points.kill == 100 && points.unnoticedKill == 300 && points.unnoticedTime == 60000.0f && points.guardKill == 300);
    CHECK(points.friendKill == -1000 && points.surrenderedKill == -500 && points.knockOut == 500 && points.vehicle == 600);
    CHECK(points.objective == 1000 && points.bonusObjective == 1500);
    const S_Training &training = table.training;
    CHECK(training.shootingKill == 0.04f && training.shootingMost == 2.0f && training.stealthUnnoticed == 0.02f && training.stealthGuard == 0.03f);
    CHECK(training.stealthSneaking == 0.05f && training.sneakingTime == 20000 && training.stealthMost == 2.0f);
    CHECK(training.enduranceSprinting == 0.1f && training.sprintingTime == 25001 - 1 && training.enduranceMost == 5.0f);
    CHECK(training.firstAidUse == 0.1f && training.firstAidMost == 5.0f && training.lockpickUse == 0.5f && training.lockpickMost == 5.0f);
    const int RANKS[7] = {10000, 25000, 50000, 80000, 115000, 160000, 210000};
    for (int i = 0; i < 7; ++i)
        CHECK(table.ranks.experience[i] == RANKS[i]);
    CHECK(table.ranks.othersLeast == 0.6 && table.ranks.othersMore == 0.8f);
    const S_MedalRules &medals = table.medals;
    CHECK(medals.victoriaCross == 14999 + 1 && medals.militaryCross == 11999 + 1 && medals.militaryMedal == 10999 + 1);
    CHECK(medals.serviceOrder == 9999 + 1 && medals.conductMedal == 8999 + 1);
    CHECK(medals.africaMedalMissions == 2 && medals.warMedalMissions == 1 && medals.serviceMedalMissions == 5);
    for (int i = 0; i < 4; ++i)
        CHECK(medals.africaMedalRanks[i] == 3 - i && medals.warMedalRanks[i] == 3 - i && medals.serviceMedalRanks[i] == 3 - i);
    for (int firstAid = 0; firstAid <= 100; firstAid += 7) {
        const volatile float original = ((100.0f - static_cast<float>(firstAid)) * 0.01f + 1.0f) * 13.0f, ours = MedkitUse(firstAid, 13);
        CHECK(original == ours);
    }
}

const float MOVE_SPEEDS[13][18] = {
    {0.63f, 1.3f, 2.8f, 0.781f, 0.457f, 4.1f, 0.32f, 0.65f, 2.0f, 0.32f, 0.65f, 2.0f, 0.2f, 0.476f, 0.8f, 0.2f, 0.476f, 0.8f},
    {0.63f, 0.85f, 0.85f, 0.536f, 0.85f, 0.85f, 0.29f, 0.62f, 0.62f, 0.29f, 0.62f, 0.62f, 0.2f, 0.3f, 0.3f, 0.2f, 0.3f, 0.3f},
    {0.6f, 1.3f, 2.5f, 0.568f, 1.3f, 2.5f, 0.33f, 0.72f, 1.8f, 0.33f, 0.72f, 1.8f, 0.2f, 0.3f, 0.55f, 0.2f, 0.3f, 0.55f},
    {0.6f, 1.3f, 2.5f, 0.568f, 1.3f, 2.5f, 0.33f, 0.72f, 1.8f, 0.33f, 0.72f, 1.8f, 0.2f, 0.3f, 0.55f, 0.2f, 0.3f, 0.55f},
    {0.63f, 1.3f, 2.8f, 0.781f, 0.457f, 4.1f, 0.32f, 0.65f, 2.0f, 0.32f, 0.65f, 2.0f, 0.2f, 0.476f, 0.8f, 0.2f, 0.476f, 0.8f},
    {0.63f, 1.3f, 2.8f, 0.781f, 0.457f, 4.1f, 0.32f, 0.65f, 2.0f, 0.32f, 0.65f, 2.0f, 0.2f, 0.476f, 0.8f, 0.2f, 0.476f, 0.8f},
    {0.673f, 0.85f, 0.85f, 0.536f, 0.85f, 0.85f, 0.29f, 0.62f, 0.62f, 0.29f, 0.62f, 0.62f, 0.2f, 0.3f, 0.3f, 0.2f, 0.3f, 0.3f},
    {0.673f, 0.85f, 0.85f, 0.536f, 0.85f, 0.85f, 0.29f, 0.62f, 0.62f, 0.29f, 0.62f, 0.62f, 0.2f, 0.3f, 0.3f, 0.2f, 0.3f, 0.3f},
    {0.0f, 1.8f, 3.5f, 0.0f, 5.0f, 6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 2.5f, 0.0f, 1.5f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {0.7f, 0.7f, 1.4f, 0.7f, 0.7f, 1.4f, 0.7f, 0.7f, 1.4f, 0.7f, 0.7f, 1.4f, 0.7f, 0.7f, 1.4f, 0.7f, 0.7f, 1.4f},
    {1.05f, 1.05f, 2.1f, 1.05f, 1.05f, 2.1f, 1.05f, 1.05f, 2.1f, 1.05f, 1.05f, 2.1f, 1.05f, 1.05f, 2.1f, 1.05f, 1.05f, 2.1f},
};

void TestSpeeds()
{
    for (int way = 0; way < MOVE_WAYS; ++way)
        for (int stance = 0; stance < 3; ++stance)
            for (int pace = 0; pace < 6; ++pace)
                CHECK(MoveSpeed(way, pace, stance) == MOVE_SPEEDS[way][pace + stance * 6]);
    CHECK(MOVE_WAYS == 13 && MOVE_WAY_JUMP == 8 && MOVE_WAY_JUMP_UP == 9 && MOVE_WAY_JUMP_CROUCHED == 10 && MOVE_WAY_SWIM == 11 && MOVE_WAY_DIVE == 12);
    Use("soldiers", "[speeds.back]\ncrouching = [1, 2, 3, 4, 5, 6]\n[speeds.dive]\nstanding = [0, 7, 8, 0, 0, 0]\n");
    CHECK(MoveSpeed(MOVE_WAY_BACK, 2, 1) == 3.0f && MoveSpeed(MOVE_WAY_BACK, 2, 0) == 0.85f && MoveSpeed(MOVE_WAY_FORWARD, 2, 1) == 2.0f);
    CHECK(Soldiers().speeds[MOVE_WAY_DIVE].standing[2] == 8.0f && Soldiers().speeds[MOVE_WAY_SWIM].standing[2] == 1.4f);
    Use();
}

// --- ai.toml

void TestAi()
{
    const S_Ai &table = Ai();
    CHECK(table.sight.halfAngle == 50.0f && table.sight.playerRange == 1.4f && table.sight.playerCosine == 0.5f);
    CHECK(static_cast<double>(table.sight.playerHalfAngle) == 1.0471975803375244);
    const S_Visibility &seen = table.visibility;
    CHECK(seen.standing == 100.0f && seen.crouching == 70.0f && seen.lying == 50.0f && seen.body == 50.0f && seen.enemyLeast == 30.0f);
    CHECK(seen.noisyStanding == 450.0f && seen.noisyCrouching == 380.0f && seen.noisyLying == 300.0f);
    CHECK(seen.noisyTime == 8000.0f && seen.noisyTimeSquad == 7000.0f && seen.crouchingCover == 0.5f);
    CHECK(Is(seen.slow, 1.05f, 2.0f) && Is(seen.guard, 1.2f, 4.0f) && Is(seen.walk, 1.3f, 5.0f) && Is(seen.run, 1.6f, 10.0f) && Is(seen.sprint, 1.8f, 15.0f));
    CHECK(table.hearing.memory == 3000 && table.hearing.deafenedTime == 251 - 1 && table.hearing.deafenedShare == 0.7f && table.hearing.bulletHit == 0.95f);
    const S_Targets &targets = table.targets;
    CHECK(targets.firesBack == 50.0f && targets.player == 30.0f && targets.bodySeen == 30.0f && targets.headSeen == 10.0f && targets.legsSeen == 10.0f);
    CHECK(targets.armSeen == 5.0f && targets.noisy == 20.0f && targets.standing == 10.0f && targets.crouching == 5.0f && targets.ahead == 5.0f && targets.taken == 20.0f);
    const S_GunTargets &gun = table.gunTargets;
    CHECK(gun.nearness == 0.25f && gun.firesBack == 50.0f && gun.inReach == 20.0f && gun.noisy == 20.0f && gun.standing == 10.0f && gun.crouching == 5.0f);
    const S_Aim &aim = table.aim;
    CHECK(aim.skill == 2.0f && aim.noisyTime == 2500 && aim.squad == 0.4f && aim.launcher == 10.0f && aim.launcherSkill == 0.1f);
    CHECK(Is(aim.standing, 0.3f, 0.7f) && Is(aim.crouching, 0.6f, 0.3f) && Is(aim.lying, 0.4f, 0.0f) && Is(aim.still, 0.5f, 0.0f));
    CHECK(Is(aim.slow, 0.3f, 0.2f) && Is(aim.walk, 0.2f, 0.3f) && Is(aim.run, 0.1f, 0.4f) && Is(aim.sprint, 0.3f, 0.5f));
    CHECK(Is(aim.noisy, 0.6f, 0.4f) && Is(aim.automatic, 0.2f, 0.3f) && Is(aim.sidearm, 0.4f, 1.0f));
    const S_FireWait &wait = table.fireWait;
    CHECK(Is(wait.nearRange, 4.0f, 6.0f) && Is(wait.middleRange, 5.0f, 15.0f) && Is(wait.middleWait, 500.0f, 300.0f));
    CHECK(Is(wait.walkingWait, 1100.0f, 700.0f) && Is(wait.farWait, 20.0f, 60.0f));
    // At a gun the original has twice these for each half a metre.
    for (int random = 0; random <= 32767; random += 97) {
        const float r = static_cast<float>(random) * (1.0f / 32767.0f), distance = 3.7f + static_cast<float>(random) * 0.01f, half = distance * 0.5f;
        CHECK(static_cast<int>((r * 130.0f + 70.0f) * half) == static_cast<int>((r * wait.gunWait.more + wait.gunWait.least) * distance));
    }
    const S_GrenadeRules &grenades = table.grenades;
    CHECK(grenades.wait == 10000 && static_cast<float>(grenades.waitAlone) / 1000.0f == 40.0f && grenades.firstWait == 8000.0f);
    CHECK(Squared(grenades.farthest, 2500.0f) && Squared(grenades.nearest, 100.0f) && Squared(grenades.group, 100.0f));
    CHECK(table.aggressive.alertRange == 100000 && table.aggressive.alertTime == 10000 && table.aggressive.leastHealth == 50);
    CHECK(Is(table.defensive.post, 10.0f, 20.0f) && table.defensive.alertSight == 0.5f && table.defensive.alertLeast == 50.0f && Is(table.defensive.alertTime, 5000.0f, 7000.0f));
    CHECK(Is(table.passive.post, 5.0f, 7.0f) && table.passive.alertSight == 0.33333334f && table.passive.alertLeast == 25.0f && Is(table.passive.alertTime, 4000.0f, 5000.0f));
    const S_Morale &morale = table.morale;
    CHECK(morale.brave == 90 && morale.steady == 75 && morale.broken == 20 && morale.recovered == 40 && morale.time == 5000 && morale.gain == 2);
    CHECK(morale.body == -5 && morale.killedEnemy == 10 && morale.shotAt == -2 && morale.hit == -15);
    const S_Broken &broken = table.broken;
    CHECK(broken.surrenderRange == 15.0f && broken.fleeDistance == 40 && broken.runRange == 20.0f && broken.calmTime == 6000 && broken.fightRange == 10.0f);

    // The angles are in degrees in the file.
    Use("ai", "[sight]\nplayer_half_angle = 45\nhalf_angle = 45\n[aim]\nwalk = [1, 3]\n[passive]\npost = [0, 0]\n");
    CHECK(Ai().sight.halfAngle == 45.0f && std::fabs(Ai().sight.playerHalfAngle - 0.785398f) < 1e-5f && std::fabs(Ai().sight.playerCosine - 0.707107f) < 1e-5f);
    CHECK(Is(Ai().aim.walk, 2.0f, 1.0f) && Is(Ai().aim.run, 0.1f, 0.4f) && Is(Ai().passive.post, 0.0f, 0.0f) && Is(Ai().defensive.post, 10.0f, 20.0f));
    Use();
}

void TestTasks()
{
    const S_Ai &table = Ai();
    CHECK(table.fireWait.gunWaitUnseen == 500 && Is(table.fireWait.hit, 300.0f, 100.0f));
    CHECK(table.memory.lostEnemy == 30000 && table.memory.sound == 20000 && table.memory.shotAt == 10000 && table.memory.hit == 10000);
    const S_Search &search = table.search;
    CHECK(Is(search.look, 2000.0f, 500.0f) && Is(search.lookAggressive, 600.0f, 200.0f) && Squared(search.coverRange, 400.0f) && search.coverReach == 10.0f);
    CHECK(Is(search.runRange, 20.0f, 60.0f) && search.walkRange == 20.0f && Squared(search.slowDown, 100.0f) && Squared(search.slowDown, 150.0f / 1.5f));
    CHECK(Squared(search.sneak.least, 25.0f) && Squared(search.sneak.least + search.sneak.more, 25.0f + 24.0f));
    CHECK(Squared(search.nearRange, 36.0f) && search.nearLook == 1500.0f && Squared(search.moved, 100.0f) && search.otherRange == 20.0f);
    CHECK(Is(search.otherLook, 6000.0f, 4000.0f) && Is(search.aimTime, 2000.0f, 1500.0f) && Squared(search.around[0], 100.0f) && search.around[1] == 20.0f);
    CHECK(search.aroundChance == 80.0f && search.againChance == 60.0f && Is(search.wait, 10000.0f, 15000.0f) && search.waitNothing == 5000);
    CHECK(Is(search.homeTime, 3000.0f, 2000.0f));
    CHECK(table.fight.searchAfter == 200 && table.fight.lyingRange == 20.0f && table.fight.targetLeast == 6.0f);
    const S_Attack &attack = table.attack;
    CHECK(attack.stayTime == 2000 && attack.coverTime == 7001 - 1 && attack.fireTime == 3000 && attack.coverReach == 15.0f);
    CHECK(attack.retreatReach == 20.0f && attack.retreatLeast == 12.0f && Is(attack.approachReach, 10.0f, 15.0f));
    CHECK(Is(attack.runTime, 3000.0f, 4000.0f) && attack.runStop == 10.0f && attack.runCoverReach == 10.0f);
    CHECK(table.guard.fireTime == 6000 && table.guard.nearRange == 10.0f && table.guard.fireTimeNear == 3000);
    const S_LauncherRules &launcher = table.launcher;
    CHECK(launcher.takeTime == 1000 && Squared(launcher.range[0], 225.0f) && Squared(launcher.range[1], 1600.0f) && Squared(launcher.frontRange, 900.0f));
    CHECK(launcher.reach == 15.0f && launcher.giveUp == 8.0f && launcher.fireTime == 4000 && launcher.fireTimeMoved == 3000);
    const S_Hide &hide = table.hide;
    CHECK(Squared(hide.least, 25.0f) && hide.reach == 25.0f && Squared(hide.coverRange, 100.0f) && Is(hide.flee, 6, 40) && Is(hide.fleePost, 3, 20));
    CHECK(hide.runRange == 20.0f && hide.nearRange == 10.0f && hide.time == 1000 && hide.timeMoved == 2000);
    const S_Gunner &gunner = table.gunner;
    CHECK(Is(gunner.fireTime, 3000.0f, 500.0f) && Is(gunner.fireTimeSound, 2500.0f, 1000.0f) && Is(gunner.fireTimeBody, 2000.0f, 1500.0f));
    CHECK(Is(gunner.watch, 10000.0f, 15000.0f) && gunner.leaveRange == 8.0f && gunner.leaveRangeAside == 20.0f);
    CHECK(Is(gunner.scatter, 0.04f, 0.06f) && Is(gunner.cannonScatter, 0.04f, 0.04f));
    const S_FixedGun &gun = table.fixedGun;
    CHECK(Squared(gun.reach, 36.0f) && gun.enemyLeast == 12.0f && gun.enemyAside == 30.0f && Squared(gun.reachCalm, 100.0f));
    // The original has the sniper's as how much they can differ, and the middle.
    const S_Sniper &sniper = table.sniper;
    const auto around = [](const S_Span &span, float spread, float middle) { return span.more == spread && span.least + span.more * 0.5f == middle; };
    CHECK(around(sniper.fireTime, 2000.0f, 4000.0f) && sniper.turnTime == 1000);
    CHECK(around(sniper.wait, 8000.0f, 16000.0f) && around(sniper.waitPassive, 6000.0f, 8000.0f));
    CHECK(table.broken.fightTime == 6000 && table.broken.unarmedTime == 1000);
}

void TestDogs()
{
    const S_Dog &dog = Ai().dog;
    CHECK(dog.attackWait == 1200 && dog.lungeRange == 4.5f && dog.biteRange == 1.3f && dog.biteRangeRunning == 2.1f && dog.biteReach == 2.1f);
    CHECK(dog.nearRange == 1.4f && dog.defensiveRange == 4.2f && dog.runDistance == 5.0f && static_cast<uint32_t>(dog.memory) * 1000u == 2500000u);
    CHECK(Is(dog.bark, 0x708, 100.0f) && Is(dog.noticeBark, 300.0f, 800.0f) && Is(dog.idleBark, 25000.0f, 1000.0f));
    const S_DogSight &sight = Ai().dogSight;
    CHECK(sight.halfAngle == 0.6981317f && sight.lying == 0.6f && sight.crouching == 0.8f && sight.slow == 1.05f && sight.walk == 1.2f && sight.run == 1.4f);
    const S_DogHearing &hearing = Ai().dogHearing;
    CHECK(hearing.stepsSlow == 10.0f && hearing.stepsWalk == 12.0f && hearing.stepsRun == 14.0f && hearing.stepsSprint == 16.0f && hearing.speech == 15.0f);
    CHECK(hearing.things == 3.0f && hearing.weapon == 2.0f && hearing.shot == 1.0f && hearing.notice == 9 + 1 && hearing.alarm == 10 + 1 && hearing.attack == 19 + 1);

    Use("ai", "[dog]\nbark = [5, 5]\n[dog_sight]\nhalf_angle = 45\n[hide]\nflee = [0, 10]\n[attack]\nrun_time = [1, 3]\n");
    CHECK(Is(Ai().dog.bark, 0.0f, 5.0f) && std::fabs(Ai().dogSight.halfAngle - 0.785398f) < 1e-5f && Is(Ai().hide.flee, 0, 10) && Is(Ai().hide.fleePost, 3, 20));
    CHECK(Is(Ai().attack.runTime, 2.0f, 1.0f) && g_reported.empty());
    Use();
}

// --- squad.toml

// The original's lists have bits (C_SquadController::BuildWeaponPrefs).
enum : uint32_t {
    SIDEARM = 0x001,
    SMG = 0x002,
    RIFLE = 0x004,
    LMG = 0x008,
    LAUNCHER = 0x010,
    GRENADE = 0x020,
    RIFLE_SCOPED = 0x040,
    RIFLE_SILENCED = 0x080,
    SMG_SILENCED = 0x100,
    SIDEARM_SILENCED = 0x200,
};
bool Lists(const std::vector<int> &kinds, const std::vector<uint32_t> &bits)
{
    std::vector<uint32_t> own;
    for (const int kind : kinds)
        own.push_back(1u << kind);
    return own == bits;
}

void TestSquad()
{
    const S_Squad &table = Squad();
    CHECK(table.sight.halfAngle == 60.0f && table.sight.range == 1.3f && table.sight.dogRange == 100.0f && table.sight.dogHalfAngle == 1.0471975803375244f);
    const S_SquadWeapons &weapons = table.weapons;
    CHECK(Lists(weapons.silent, {SMG_SILENCED, RIFLE_SILENCED, SIDEARM_SILENCED}));
    CHECK(Lists(weapons.indoors, {SMG_SILENCED, SIDEARM_SILENCED, RIFLE_SILENCED, SMG, RIFLE, SIDEARM, RIFLE_SCOPED, LMG, LAUNCHER, GRENADE}));
    CHECK(Lists(weapons.noTarget, {RIFLE_SCOPED, LMG, RIFLE_SILENCED, SMG_SILENCED, SIDEARM_SILENCED, RIFLE, SMG, SIDEARM, LAUNCHER, GRENADE}));
    CHECK(Lists(weapons.vehicleFar, {LMG, RIFLE, LAUNCHER, RIFLE_SCOPED, RIFLE_SILENCED, SMG, SMG_SILENCED, SIDEARM_SILENCED, SIDEARM, GRENADE}));
    CHECK(Lists(weapons.soldierFar, {RIFLE_SCOPED, LMG, RIFLE, RIFLE_SILENCED, SMG_SILENCED, SMG, LAUNCHER, SIDEARM_SILENCED, SIDEARM, GRENADE}));
    CHECK(Lists(weapons.soldierNear, {SIDEARM_SILENCED, SMG_SILENCED, RIFLE_SILENCED, SMG, SIDEARM, RIFLE, RIFLE_SCOPED, LMG, LAUNCHER, GRENADE}));
    CHECK(Lists(weapons.vehicleNear, {SMG, RIFLE, LMG, SMG_SILENCED, RIFLE_SILENCED, RIFLE_SCOPED, SIDEARM_SILENCED, SIDEARM, LAUNCHER, GRENADE}));
    CHECK(Lists(weapons.vehicleMiddle, {LMG, SMG, SMG_SILENCED, RIFLE, RIFLE_SILENCED, RIFLE_SCOPED, LAUNCHER, GRENADE, SIDEARM_SILENCED, SIDEARM}));
    CHECK(Lists(weapons.soldierMiddle, {SMG_SILENCED, SIDEARM_SILENCED, RIFLE_SILENCED, SMG, RIFLE, RIFLE_SCOPED, LMG, LAUNCHER, SIDEARM, GRENADE}));
    CHECK(Squared(weapons.nearRange, 400.0f) && Squared(weapons.farRange, 1600.0f) && Squared(weapons.smgRange, 1600.0f) && Squared(weapons.sidearmRange, 100.0f));
    CHECK(Squared(weapons.launcherRange[0], 100.0f) && Squared(weapons.launcherRange[1], 2500.0f));
    CHECK(Squared(weapons.grenadeRange[0], 225.0f) && Squared(weapons.grenadeRange[1], 1600.0f));
    CHECK(weapons.checkTime == 5000 && weapons.checkTimeEnemies == 400 && weapons.switchTime == 4000);
    const S_SquadAlerts &alerts = table.alerts;
    CHECK(alerts.enemySeen == 16000 && alerts.enemyLost == 10000 && alerts.enemyKilled == 5000 && alerts.body == 10000 && alerts.shotAt == 15000);
    CHECK(alerts.hit == 15000 && alerts.steps == 5000 && alerts.gunfire == 10000 && alerts.bulletHit == 15000);
    CHECK(Squared(alerts.threatRange, 900.0f) && alerts.friendlyFire == 400.0f);
    const S_SquadHealing &healing = table.healing;
    CHECK(healing.leastSkill == 10 && healing.belowHealth == 94 + 1 && healing.calmTime == 4999 + 1 && healing.wait == 200 && healing.waitMore == 4000.0f);
    const S_SquadFollowing &following = table.following;
    CHECK(following.delay == 4500 && Squared(following.runDistance, 100.0f) && Squared(following.catchUp, 36.0f) && Squared(following.slowDown, 9.0f));
    CHECK(Squared(following.catchUpWaiting, 2.25f) && Squared(following.slowDownWaiting, 0.25f));
    CHECK(Squared(following.roomStanding, 0.36f) && Squared(following.roomCrouching, 1.0f) && Squared(following.roomLying, 2.25f));
    CHECK(Squared(following.releaseRange, 30.0f * 30.0f) && Squared(following.grenadeRange, 900.0f));

    Use("squad", "[weapons]\nindoors = [\"lmg\", \"sidearm\"]\nsilent = []\n[sight]\ndog_half_angle = 45\n");
    CHECK(Lists(Squad().weapons.indoors, {LMG, SIDEARM}) && Squad().weapons.silent.empty() && Squad().weapons.noTarget.size() == 10);
    CHECK(std::fabs(Squad().sight.dogHalfAngle - 0.785398f) < 1e-5f);
    Use();
}

// (C_HumanLocomotion's falls, C_Human::FindObstacle.)
void TestLandings()
{
    const S_Landings &landings = Soldiers().landings;
    CHECK(landings.low == 1.3f && landings.high == 2.5f && landings.longFall == 5.0f && landings.lowAhead == 1.6f && landings.highAhead == 2.9f);
    const S_Climbs &climbs = Soldiers().climbs;
    CHECK(climbs.lowest == 0.45f && climbs.step == 0.6f && climbs.low == 1.078f && climbs.medium == 1.55f && climbs.highest == 2.5f);
}

// The squad's commander, and what the soldiers notice and say.
void TestCommander()
{
    // MoveNear's places (0x0089ac30) and TakeCover's (0x0089ace0): m to the right and ahead.
    static const float PLACES[SQUAD_PLACES][2] = {{0.0f, 0.0f}, {-4.0f, -2.0f}, {4.0f, -2.0f}, {-2.0f, -8.0f}, {2.0f, -8.0f}, {0.0f, 0.0f}, {-7.0f, 10.0f}, {7.0f, 10.0f},
                                                  {4.0f, 3.0f}, {-7.0f, -6.0f}, {7.0f, -6.0f}, {-10.0f, 15.0f}, {10.0f, 15.0f}, {4.0f, 3.0f}, {-10.0f, -6.0f}, {10.0f, -6.0f}};
    const S_Squad &table = Squad();
    for (int i = 0; i < SQUAD_PLACES; ++i)
        CHECK(Is(table.moveTo.places[i], PLACES[i][0], PLACES[i][1]));
    const S_SquadCover &cover = table.cover;
    for (int i = 0; i < COVER_PLACES; ++i)
        CHECK(Is(cover.places[i], PLACES[11 + i][0], PLACES[11 + i][1]));
    CHECK(cover.ahead == 2.0f && cover.range == 20.0f && cover.rise == 2.0f && Squared(cover.apart, 4.0f) && cover.walkRange == 10.0f && cover.aim == 30.0f && cover.crouchOneIn == 3);
    const S_SquadAttention &attention = table.attention;
    CHECK(attention.enemyLost == 3000 && attention.enemyKilled == 2000 && attention.shotAt == 1000 && attention.sound == 10000 && attention.hit == 6000);
    CHECK(Is(attention.head, 1000.0f, 2500.0f) && Is(attention.body, 1000.0f, 3000.0f));
    const S_SquadCommands &commands = table.commands;
    CHECK(commands.range == 40.0f && Squared(commands.range, 1600.0f) && Is(commands.idleGap, 200.0f, 300.0f) && commands.traitorTime == 4000);
    CHECK(commands.formationWait == 2200 && Squared(commands.throwLeast, 36.0f) && Is(commands.engage, 2000.0f, 8000.0f));
    const S_SquadSpeech &speech = table.speech;
    CHECK(speech.enemySeen == 2000 && speech.enemyLost == 2000 && speech.underFire == 5000 && speech.noise == 5000 && speech.enemyHit == 2000);
    CHECK(speech.inTheWay == 7000 && speech.weaponLost == 500 && speech.other == 300 && speech.leader == 5000 && Squared(speech.farEnemy, 400.0f));
    const S_SquadBounds &bounds = table.bounds;
    CHECK(bounds.distance == 24.0f && bounds.part == 0.33333334f && bounds.hops == 3 && Squared(bounds.least, 4.0f) && bounds.apart == 800 && bounds.wait == 500);
    const S_SquadDoors &doors = table.doors;
    CHECK(doors.first == 1.0f && doors.second == 1.5f && doors.through == 1.5f && doors.secondAfter == 3000);
    CHECK(doors.throwerBefore == 0.5f && doors.throwerBeside == 0.6f && doors.throwerNear == 0.2f && doors.throwAhead == 7.0f);
    const S_SquadLadders &ladders = table.ladders;
    CHECK(ladders.firstBefore == 1.5f && ladders.firstBeside == 1.6f && ladders.second == 2.5f && ladders.third == 2.5f && ladders.beyond == 2.0f);
    CHECK(ladders.secondAfter == 4000 && ladders.thirdAfter == 8000);

    Use("squad", "[bounds]\nhops = 4\n[move_to]\nplace_2 = [1, 2]\n[cover]\nplace_5 = [3, 4]\n[commands]\nidle_gap = [10, 20]\n");
    CHECK(Squad().bounds.part == 0.25f && Is(Squad().moveTo.places[1], 1.0f, 2.0f) && Is(Squad().cover.places[4], 3.0f, 4.0f) && Is(Squad().commands.idleGap, 10.0f, 10.0f));
    CHECK(Is(Squad().moveTo.places[2], 4.0f, -2.0f) && Is(Squad().moveTo.places[15], 10.0f, -6.0f) && g_reported.empty());
    Use();
}

// --- formations.toml

void TestFormations()
{
    CHECK(Formations().rules.apart == 1.2f);
    // C_SquadCommander's spacing
    CHECK(Formations().squad.start == 3 && Formations().squad.most == 7 && Formations().squad.nearest == 1.5f && Formations().squad.step == 0.75f);
    for (int type = 0; type < FORMATIONS; ++type) {
        for (int i = 0; i < FORMATION_PLACES; ++i) {
            const float *const original = FORMATION_TABLE[type][i];
            const float (&place)[4] = Formations().types[type].places[i];
            CHECK(original[1] == 0.0f && original[4] == 0.0f);
            CHECK(place[0] == original[0] && place[1] == original[2] && place[2] == original[3] && place[3] == original[5]);
        }
    }
    Use("formations", "[rules]\napart = 2\n[formations.10]\nplace_6 = [1, 2, 0.5, -1]\n");
    const float (&place)[4] = Formations().types[10].places[5];
    CHECK(Formations().rules.apart == 2.0f && place[0] == 1.0f && place[1] == 2.0f && place[2] == 0.5f && place[3] == -1.0f);
    CHECK(Formations().types[10].places[4][0] == FORMATION_TABLE[10][4][0]);
    Use();
}

// --- the checksum, and wrong files

void TestChecksum()
{
    Use();
    const uint32_t original = game_tables::Checksum();
    const auto differs = [&](const char *name, const std::string &text) {
        Use(name, text);
        const uint32_t sum = game_tables::Checksum();
        CHECK(g_reported.empty());
        return sum != original;
    };
    for (const char *rule : {"[hits]\nhead = 4", "[hits]\nlegs = 0.34", "[hits]\nweapon_drop = 21", "[falls]\ndamage = 239", "[breath]\ndrown_after = 1",
                             "[stamina]\ndive = 11", "[actions]\npick_lock = [500, 5000]", "[actions]\ntie_up = 1", "[disguise]\ngain = 1",
                             "[speeds.swim]\nstanding = [1, 1, 1, 1, 1, 1]", "[landings]\nlow = 1.4", "[climbs]\nhighest = 2.4", "[speeds.forward]\nlying = [0.2, 0.476, 0.8, 0.2, 0.476, 0.9]"})
        CHECK(differs("soldiers", rule));
    for (const char *look : {"[experience]\nkill = 1", "[training]\nshooting_most = 9", "[ranks]\nothers_more = 0", "[medals]\nvictoria_cross = 1", "[hits]\nhead = 5"})
        CHECK(!differs("soldiers", look));
    for (const char *rule : {"[sight]\nhalf_angle = 51", "[sight]\nplayer_half_angle = 61", "[visibility]\nrun = [1.6, 11]", "[hearing]\nmemory = 1", "[targets]\ntaken = 0",
                             "[gun_targets]\nnearness = 0", "[aim]\nrun = [0.4, 0.6]", "[fire_wait]\ngun_wait = [35, 101]", "[grenades]\ngroup = 11",
                             "[aggressive]\nleast_health = 0", "[defensive]\nalert_least = 0", "[passive]\nalert_least = 0", "[morale]\ngain = 3", "[broken]\ncalm_time = 1",
                             "[fire_wait]\nhit = [100, 401]", "[memory]\nsound = 1", "[search]\nwait_nothing = 1", "[fight]\nsearch_after = 1", "[attack]\nstay_time = 1",
                             "[guard]\nnear = 1", "[launcher]\nrange = [15, 41]", "[hide]\nflee_post = [3, 21]", "[gunner]\nscatter = [0.06, 0.2]",
                             "[fixed_gun]\nreach = 1", "[sniper]\nwait = [1, 2]", "[dog]\nnear = 1", "[dog_sight]\nrun = 1", "[dog_hearing]\nattack = 1"})
        CHECK(differs("ai", rule));
    CHECK(!differs("ai", "[aim]\nsquad = 1\n"));
    CHECK(!differs("squad", "[sight]\nrange = 2\n[weapons]\nindoors = []\n[following]\ndelay = 1\n[commands]\nrange = 50\n[bounds]\nhops = 2\n"));
    CHECK(!differs("formations", "[squad]\nmost = 9\n"));
    CHECK(differs("formations", "[rules]\napart = 1\n") && differs("formations", "[formations.6]\nplace_2 = [0, 0, 0, 1]\n"));
    Use();
}

void TestProblems()
{
    const struct {
        const char *table, *text, *problem;
    } wrong[] = {
        {"soldiers", "[hits]\nhead = \"5\"\n", "test.toml, line 2: hits.head has to be a number from 0 to 1000"},
        {"soldiers", "[hits]\nweapon_drop = 0\n", "test.toml, line 2: hits.weapon_drop has to be a whole number from 1 to 32767"},
        {"soldiers", "[hit]\n", "test.toml, line 1: hit is not known"},
        {"soldiers", "[speed.forward]\n", "test.toml, line 1: speed is not known"},
        {"soldiers", "[speeds.up]\n", "test.toml, line 1: speeds.up is not known"},
        {"soldiers", "[speeds]\nswim = 1\n", "test.toml, line 2: speeds.swim is not a table"},
        {"soldiers", "speeds = 1\n", "test.toml, line 1: speeds is not a table"},
        {"soldiers", "[speeds.back]\nlying = [1, 2, 3]\n",
         "test.toml, line 2: speeds.back.lying has to be six numbers from 0 to 20, as [1, 2, 3, 4, 5, 6]"},
        {"ai", "[aim]\nwalk = 1\n", "test.toml, line 2: aim.walk has to be two numbers from 0 to 1000, the second no smaller, as [1, 2]"},
        {"ai", "[aim]\nwalk = [2, 1]\n", "test.toml, line 2: aim.walk has to be two numbers from 0 to 1000, the second no smaller, as [1, 2]"},
        {"ai", "[sight]\nplayer_half_angle = 90\n", "test.toml, line 2: sight.player_half_angle has to be a number from 1 to 80"},
        {"ai", "[hide]\nflee = 40\n", "test.toml, line 2: hide.flee has to be two whole numbers from 0 to 1000, as [1, 2]"},
        {"ai", "[dog]\nbark = [1, 40000]\n", "test.toml, line 2: dog.bark has to be two numbers from 0 to 32767, the second no smaller, as [1, 2]"},
        {"squad", "[weapons]\nindoors = [\"smg\", \"knife\"]\n",
         "test.toml, line 2: weapons.indoors has to be some of these, each once: \"sidearm\", \"smg\", \"rifle\", \"lmg\", \"launcher\", "
         "\"grenade\", \"rifle_scoped\", \"rifle_silenced\", \"smg_silenced\", \"sidearm_silenced\""},
        {"formations", "[formations.11]\n", "test.toml, line 1: formations.11 is not known"},
        {"formations", "[formations.2]\nplace_7 = [0, 0, 0, 0]\n", "test.toml, line 2: formations.2.place_7 is not known"},
    };
    for (const auto &one : wrong) {
        Use(one.table, one.text);
        Soldiers(), Ai(), Squad(), Formations();
        if (!CHECK(g_reported == Problems{one.problem}))
            std::printf("  %s\n  not %s\n", g_reported.empty() ? "nothing" : g_reported[0].c_str(), one.problem);
    }
    // The rest of the file counts.
    Use("soldiers", "[speeds.up]\n[speeds.back]\nlying = 1\nstanding = [1, 1, 1, 1, 1, 1]\n[hits]\nhead = 6\nneck = 7\n");
    CHECK(Soldiers().hits.head == 6.0f && MoveSpeed(MOVE_WAY_BACK, 0, 0) == 1.0f && MoveSpeed(MOVE_WAY_BACK, 0, 2) == 0.2f && g_reported.size() == 3);
    Use();
}

// --- read at either precision

#if defined(_MSC_VER) && defined(_M_IX86)
unsigned int Precision()
{
    unsigned int now;
    _controlfp_s(&now, 0, 0);
    return now & _MCW_PC;
}
void SetPrecision(unsigned int precision)
{
    unsigned int now;
    _controlfp_s(&now, precision, _MCW_PC);
}

// A dedicated server reads the tables before the main loop, a joining client in it, where the x87 has single precision.
void TestPrecision()
{
    const unsigned int before = Precision();
    // (The built-in values, then some whose last bits single precision would lose.)
    for (const char *text : {"", "[hits]\narms = 0.7\nlegs = 1.1\n[actions]\npick_lock = [1.1, 5000.3]\n"}) {
        uint32_t sums[2];
        double arms[2];
        for (int i = 0; i < 2; ++i) {
            const unsigned int precision = i == 0 ? _PC_53 : _PC_24;
            SetPrecision(precision);
            Use("soldiers", text);
            sums[i] = game_tables::Checksum();
            arms[i] = Soldiers().hits.arms;
            CHECK(Precision() == precision && g_reported.empty());
        }
        SetPrecision(before);
        CHECK(sums[0] == sums[1]);
        CHECK(arms[0] == arms[1] && arms[0] == (*text ? 0.7 : 0.2));
    }
    Use();
}
#else
void TestPrecision() {}
#endif

// The tables read again while the game runs (table_reload.h): new values at once, and what has a reference keeps the old ones.
void TestReload()
{
    Use("soldiers", "[hits]\narms = 0.7\n");
    const S_Soldiers &before = Soldiers();
    const S_Squad &squad = Squad();
    CHECK(before.hits.arms == 0.7f || before.hits.arms == 0.7);
    g_layers["soldiers"] = "[hits]\narms = 0.9\nfoo = 1\n";
    CHECK(&Soldiers() == &before);
    const size_t count = table_fields::ReadTables().size();
    for (size_t i = 0; i < count; ++i)
        table_fields::ReadTables()[i]();
    CHECK(static_cast<float>(Soldiers().hits.arms) == 0.9f && static_cast<float>(before.hits.arms) == 0.7f);
    CHECK(&Squad() != &squad && g_reported.size() == 1);
    CHECK(table_fields::ReadTables().size() == count);  // (each once)
    // One that nobody has asked for yet is not read for this.
    Use();
    for (size_t i = 0; i < count; ++i)
        table_fields::ReadTables()[i]();
    CHECK(g_reported.empty() && static_cast<float>(Soldiers().hits.arms) != 0.9f);
}

}  // namespace

int main()
{
    Use();
    TestSoldiers();
    TestSpeeds();
    TestAi();
    TestTasks();
    TestDogs();
    TestSquad();
    TestLandings();
    TestCommander();
    TestFormations();
    TestChecksum();
    TestPrecision();
    TestProblems();
    TestReload();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

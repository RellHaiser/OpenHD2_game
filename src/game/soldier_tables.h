// (Port) What the original has in its code about its soldiers, as tables: the files of data/tables, and those of
// Tables\OpenHD2 over them (data_tables.h). docs/Data_Tables.md describes the files. Each table is read when it is first
// asked for. The structs' values without a word here are said in the files.
#pragma once

#include <string>
#include <vector>

#include "game/table_values.h"

class C_Fnv;

namespace table_schema {
struct S_Schema;
}

namespace soldier_tables {

// --- soldiers.toml ------------------------------------------------------------------------------
// How fast the animations with root motion move a soldier (0x00816878; m/s at weight 1, times MOVE_TIME_SCALE), by his
// stance and his pace (S_HumanAnim::sub): slow, walk, run, crippled, guard, sprint.
struct S_MoveSpeeds {
    float standing[6] = {};
    float crouching[6] = {};
    float lying[6] = {};
};
// (C_HumanLocomotion::UpdateVelocity)
enum E_MoveWay {
    MOVE_WAY_FORWARD,
    MOVE_WAY_BACK,
    MOVE_WAY_LEFT,
    MOVE_WAY_RIGHT,
    MOVE_WAY_FORWARD_LEFT,
    MOVE_WAY_FORWARD_RIGHT,
    MOVE_WAY_BACK_LEFT,
    MOVE_WAY_BACK_RIGHT,
    MOVE_WAY_JUMP,                                      // the jump 0x18
    MOVE_WAY_JUMP_UP,                                   // 0x12
    MOVE_WAY_JUMP_CROUCHED,                             // 0x17
    MOVE_WAY_SWIM,                                      // the standing ones alone, as the next
    MOVE_WAY_DIVE,                                      // with diving gear
    MOVE_WAYS,
};
// What a hit does by where it lands. (A helmet's own rules: items.toml.)
struct S_Hits {
    float body = 0.0f;                                  // the damage, times this
    float head = 0.0f;
    double arms = 0.0;
    double legs = 0.0;
    int cripplingLegHits = 0;                           // after so many a soldier limps, but for the players; 0: never
    int weaponDrop = 0;                                 // one in so many hits on the lower left arm knocks a long gun away
};
struct S_Falls {
    float safeHeight = 0.0f;                            // m
    float damage = 0.0f;                                // health for each metre more
    float waterHeight = 0.0f;                           // into water
    float waterDamage = 0.0f;
    float mostDamage = 0.0f;
};
// What is seen of a landing (m).
struct S_Landings {
    float low = 0.0f;                                   // falls from there on bend the knees (HUMAN_ANIM_LAND_LOW)
    float high = 0.0f;                                  // LAND_HIGH
    float longFall = 0.0f;                              // FALLING
    float lowAhead = 0.0f;                              // the animation starts so far over the ground
    float highAhead = 0.0f;
};
// How high the obstacles are that can be climbed, and that each way of it is for (m): up to its height.
struct S_Climbs {
    float lowest = 0.0f;
    float step = 0.0f;                                  // HUMAN_ANIM_STEP_UP
    float low = 0.0f;                                   // CLIMB_LOW
    float medium = 0.0f;                                // CLIMB_MEDIUM
    float highest = 0.0f;                               // CLIMB_HIGH
};
// Under water. The times are in ms.
struct S_Breath {
    int gaspAfter = 0;                                  // gasps for air when he comes up
    int drownAfter = 0;
    float drownDamage = 0.0f;                           // health in each ms from then on
};
// How the stamina changes in a second: what is gained is multiplied with how little he carries, what is lost with how much.
struct S_Stamina {
    float slow = 0.0f;                                  // gained: walking slowly
    float walk = 0.0f;
    float run = 0.0f;                                   // lost
    float sprint = 0.0f;
    float standing = 0.0f;                              // gained: without walking
    float crouching = 0.0f;
    float lying = 0.0f;
    float dive = 0.0f;                                  // a dive costs this, and needs more
};
// How long an action takes (ms).
struct S_ActionTimes {
    int photo = 0;
    int defuseMine = 0;
    int layMine = 0;
    int plantExplosive = 0;
    int disarmExplosive = 0;
    int pickUpBody = 0;
    S_Span pickLock;                                    // with all of the skill, and with none
    int cutWire = 0;
    int heal = 0;                                       // another
    int healSelf = 0;
    int tieUp = 0;
    int backstab = 0;
};
// What an enemy's uniform is worth: up to 100; it hides from 0 on. (The first four: what it is then.)
struct S_Disguise {
    float shot = 0.0f;                                  // after a shot or a grenade
    float vehicleShot = 0.0f;
    float action = 0.0f;                                // after a stab, a photo, a lock ...
    float runOver = 0.0f;                               // for all in a car that runs somebody over
    float gain = 0.0f;                                  // gained in every tenth of a second
    float watched = 0.0f;                               // lost in it for each enemy who sees him
};
// Single player: the points for what a soldier does.
struct S_Experience {
    int kill = 0;                                       // an enemy
    int unnoticedKill = 0;
    float unnoticedTime = 0.0f;                         // who does not see him and has been quiet so long (ms)
    int guardKill = 0;                                  // who still does what the script says
    int friendKill = 0;                                 // or an unconscious one
    int surrenderedKill = 0;
    int knockOut = 0;
    int vehicle = 0;
    int objective = 0;                                  // for every living one of the squad
    int bonusObjective = 0;
};
// Single player: what the skills gain, and the most in one mission.
struct S_Training {
    float shootingKill = 0.0f;                          // for an enemy shot
    float shootingMost = 0.0f;
    float stealthUnnoticed = 0.0f;
    float stealthGuard = 0.0f;
    float stealthSneaking = 0.0f;                       // for sneaking so long (ms)
    int sneakingTime = 0;
    float stealthMost = 0.0f;
    float enduranceSprinting = 0.0f;                    // for sprinting so long (ms)
    int sprintingTime = 0;
    float enduranceMost = 0.0f;
    float firstAidUse = 0.0f;
    float firstAidMost = 0.0f;
    float lockpickUse = 0.0f;
    float lockpickMost = 0.0f;
};
// Single player's campaigns.
struct S_Ranks {
    int experience[7] = {};                             // more than this for the next rank, by the present one
    double othersLeast = 0.0;                           // what the soldiers at home gain: this share of the squad's average
    float othersMore = 0.0f;                            // and up to so much more, by chance
};
// Single player's campaigns: the experience of one mission that brings a medal, and the medals for missions and rank.
struct S_MedalRules {
    int victoriaCross = 0;
    int militaryCross = 0;
    int militaryMedal = 0;
    int serviceOrder = 0;
    int conductMedal = 0;
    int warMedalMissions = 0;                           // after so many missions with the first rank, after one more the second ..
    int warMedalRanks[4] = {};
    int serviceMedalMissions = 0;
    int serviceMedalRanks[4] = {};
    int africaMedalMissions = 0;                        // (for the operations with this medal: campaigns.toml)
    int africaMedalRanks[4] = {};
};
struct S_Soldiers {
    S_Hits hits;
    S_Falls falls;
    S_Landings landings;
    S_Climbs climbs;
    S_Breath breath;
    S_Stamina stamina;
    S_ActionTimes actions;
    S_Disguise disguise;
    S_Experience experience;
    S_Training training;
    S_Ranks ranks;
    S_MedalRules medals;
    S_MoveSpeeds speeds[MOVE_WAYS];
};
const S_Soldiers &Soldiers();
// The speed of a way (E_MoveWay) by the pace (0 .. 5) and the stance (HUMAN_STANCE_*).
float MoveSpeed(int way, int pace, int stance);
// What a use of a medkit takes out of it for `health` points: the less skilled need more.
float MedkitUse(int firstAid, int health);

// --- ai.toml ------------------------------------------------------------------------------------
// How far to each side a soldier sees. (Degrees in the file, the player's in radians here.)
struct S_Sight {
    float halfAngle = 0.0f;                             // degrees
    float playerHalfAngle = 0.0f;                       // radians
    float playerRange = 0.0f;                           // how much farther, times this
    float playerCosine = 0.0f;                          // (of playerHalfAngle)
};
// From how far a soldier is seen (m).
struct S_Visibility {
    float standing = 0.0f;
    float crouching = 0.0f;
    float lying = 0.0f;
    float noisyStanding = 0.0f;                         // after a noise of his own
    float noisyCrouching = 0.0f;
    float noisyLying = 0.0f;
    float noisyTime = 0.0f;                             // ms
    float noisyTimeSquad = 0.0f;                        // the player and the squad
    float enemyLeast = 0.0f;
    float body = 0.0f;                                  // a dead one
    float slow[2] = {};                                 // moving: times the first, and the second at least
    float guard[2] = {};                                // scripts' guards, and limping
    float walk[2] = {};
    float run[2] = {};
    float sprint[2] = {};
    float crouchingCover = 0.0f;                        // how much less the ground's cover hides a crouching one than a lying one
};
// What a soldier hears.
struct S_Hearing {
    int memory = 0;                                     // ms
    int deafenedTime = 0;                               // ms after a noise of his own in which he may miss others
    float deafenedShare = 0.0f;                         // those fainter than a random part of this
    float bulletHit = 0.0f;                             // a bullet's hit is noticed when louder
};
// Which enemy a soldier fires at: the one with the most points, from 100 for one before him to 0 at 100 m, and these.
struct S_Targets {
    float firesBack = 0.0f;                             // he fires at the soldier; a player looks at him
    float player = 0.0f;                                // a player who does not
    float bodySeen = 0.0f;                              // parts in view
    float headSeen = 0.0f;
    float legsSeen = 0.0f;
    float armSeen = 0.0f;                               // each
    float noisy = 0.0f;                                 // in the last 0.4 s
    float standing = 0.0f;
    float crouching = 0.0f;
    float ahead = 0.0f;                                 // where the soldier looks
    float taken = 0.0f;                                 // less, for each friend who fires at him
};
// The same at a vehicle's or fixed gun.
struct S_GunTargets {
    float nearness = 0.0f;                              // for each metre nearer than 100
    float firesBack = 0.0f;
    float inReach = 0.0f;                               // where the gun can be turned to
    float noisy = 0.0f;
    float standing = 0.0f;
    float crouching = 0.0f;
};
// How far the shots scatter: the sum of these (m to each side at 100 m).
struct S_Aim {
    float skill = 0.0f;                                 // without any shooting skill, none with all of it
    S_Span standing;
    S_Span crouching;
    S_Span lying;
    S_Span still;
    S_Span slow;
    S_Span walk;
    S_Span run;
    S_Span sprint;
    S_Span noisy;                                       // after a noise of his own
    int noisyTime = 0;                                  // ms
    S_Span automatic;                                   // submachine and light machine guns
    S_Span sidearm;
    float squad = 0.0f;                                 // the squad's, times this
    float launcher = 0.0f;                              // m a rocket misses by without any shooting skill
    float launcherSkill = 0.0f;                         // and less for each point of it
};
// How long an enemy waits between two bursts (ms).
struct S_FireWait {
    S_Span nearRange;                                   // m: up to here not at all
    S_Span middleRange;                                 // m: up to here
    S_Span middleWait;
    S_Span walkingWait;                                 // farther, walking
    float farWait[2] = {};                              // and not walking, for each metre
    S_Span gunWait;                                     // at a gun, for each metre
    int gunWaitUnseen = 0;                              // and without an enemy in view
    S_Span hit;                                         // a hit makes his burst longer by this
};
// When an enemy throws a grenade.
struct S_GrenadeRules {
    int wait = 0;                                       // ms between two throws at least
    int waitAlone = 0;                                  // and this, divided by the enemies he sees
    float firstWait = 0.0f;                             // the first can come up to so much earlier
    float nearest = 0.0f;                               // m
    float farthest = 0.0f;
    float group = 0.0f;                                 // several no farther from their middle: he throws between them
};
// The enemies' ways to fight.
struct S_Aggressive {
    int alertRange = 0;                                 // m in which an enemy in view alerts him
    int alertTime = 0;                                  // ms
    int leastHealth = 0;                                // percent; with less he is defensive
};
// One who stays at his post, and one who hardly leaves it.
struct S_Post {
    S_Span post;                                        // m he goes from his post
    float alertSight = 0.0f;                            // the part of his sight in which an enemy alerts him,
    float alertLeast = 0.0f;                            // and at least (m)
    S_Span alertTime;                                   // ms
};
// How long an enemy keeps in mind what he noticed (ms).
struct S_Memory {
    int lostEnemy = 0;
    int sound = 0;
    int shotAt = 0;
    int hit = 0;
};
// An enemy who searches for what he noticed (m, ms).
struct S_Search {
    S_Span look;                                        // before he goes there
    S_Span lookAggressive;
    float coverRange = 0.0f;                            // from here on he can run to cover first,
    float coverReach = 0.0f;                            // so far
    S_Span runRange;                                    // an aggressive one runs from here on,
    float walkRange = 0.0f;                             // and walks from here on, times 1 .. 2
    float slowDown = 0.0f;                              // has his weapon ready: about here
    S_Span sneak;
    float nearRange = 0.0f;                             // at the place
    float nearLook = 0.0f;                              // times 1 .. 2
    float moved = 0.0f;                                 // a new place this far from the old one: a new way
    float otherRange = 0.0f;                            // looks only toward another's noise from here on,
    S_Span otherLook;                                   // for so long
    S_Span aimTime;
    float around[2] = {};                               // the points he goes to then: the least, and the way
    float aroundChance = 0.0f;                          // percent
    float againChance = 0.0f;                           // percent
    S_Span wait;                                        // at the end
    int waitNothing = 0;
    S_Span homeTime;
};
// An enemy in a fight (m, ms).
struct S_Fight {
    int searchAfter = 0;                                // without an enemy in view
    float lyingRange = 0.0f;                            // can lie down to fire from here on
    float targetLeast = 0.0f;                           // his cover from the target
};
// An aggressive one.
struct S_Attack {
    int stayTime = 0;                                   // after an enemy came into view
    int coverTime = 0;                                  // in cover
    int fireTime = 0;
    float coverReach = 0.0f;                            // in range
    float retreatReach = 0.0f;                          // back from a target too near,
    float retreatLeast = 0.0f;                          // but not from one nearer than this
    S_Span approachReach;                               // to cover toward one too far
    S_Span runTime;                                     // none: at him; fires after so long
    float runStop = 0.0f;                               // or so far before his weapon's least distance
    float runCoverReach = 0.0f;                         // cover on the way
};
// One who holds his post.
struct S_Guard {
    int fireTime = 0;
    float nearRange = 0.0f;                             // with an enemy so near:
    int fireTimeNear = 0;
};
// An enemy with a launcher against a vehicle.
struct S_LauncherRules {
    int takeTime = 0;
    float range[2] = {};                                // from the vehicle
    float frontRange = 0.0f;                            // not before it, nearer than this
    float reach = 0.0f;                                 // an aggressive one's way there
    float giveUp = 0.0f;                                // so near
    int fireTime = 0;
    int fireTimeMoved = 0;
};
// An enemy without one hides from a vehicle.
struct S_Hide {
    float least = 0.0f;                                 // from the vehicle
    float reach = 0.0f;                                 // an aggressive one's way there
    float coverRange = 0.0f;                            // crouching or lying cover will do from here on
    int flee[2] = {};                                   // (S_AIMoveOrder::SetFlee) an aggressive one
    int fleePost[2] = {};                               // one who holds his post
    float runRange = 0.0f;                              // runs from an enemy so near
    float nearRange = 0.0f;                             // the vehicle so near: decides again
    int time = 0;
    int timeMoved = 0;                                  // at a place he went to
};
// An enemy at a vehicle's or fixed gun.
struct S_Gunner {
    S_Span fireTime;                                    // at one in view
    S_Span fireTimeSound;                               // at one heard
    S_Span fireTimeBody;                                // at a friend's killer
    S_Span watch;
    float leaveRange = 0.0f;                            // leaves a fixed gun with an enemy so near,
    float leaveRangeAside = 0.0f;                       // or here, out of the gun's reach
    S_Span scatter;                                     // of the distance: with all of the shooting skill, and without
    S_Span cannonScatter;
};
// Who goes to a fixed gun of his post.
struct S_FixedGun {
    float reach = 0.0f;
    float enemyLeast = 0.0f;                            // no enemy nearer than this,
    float enemyAside = 0.0f;                            // nor than this out of the gun's reach
    float reachCalm = 0.0f;                             // while no enemy is nearer than enemyAside
};
struct S_Sniper {
    S_Span fireTime;
    int turnTime = 0;                                   // to one he heard
    S_Span wait;                                        // with nothing to do
    S_Span waitPassive;
};
// The enemies' morale, up to 100 (the mission has it).
struct S_Morale {
    int brave = 0;                                      // who begins with this never breaks
    int steady = 0;                                     // who begins with this fights on when he breaks
    int broken = 0;                                     // breaks below this
    int recovered = 0;                                  // fights again above this
    int time = 0;                                       // every so many ms,
    int gain = 0;                                       // less one for each enemy in view
    int body = 0;                                       // a body found
    int killedEnemy = 0;
    int shotAt = 0;
    int hit = 0;
};
// An enemy whose morale is broken.
struct S_Broken {
    float surrenderRange = 0.0f;                        // m: surrenders to an enemy so near
    int fleeDistance = 0;                               // m
    float runRange = 0.0f;                              // m: runs from one so near
    int calmTime = 0;                                   // ms
    float fightRange = 0.0f;                            // m: a steady one goes so near to his target
    int fightTime = 0;                                  // ms he fires at him
    int unarmedTime = 0;                                // ms without a weapon in the hands: breaks
};
// The dogs (m, ms).
struct S_Dog {
    int attackWait = 0;                                 // between two decisions
    float lungeRange = 0.0f;                            // straight at the target
    float biteRange = 0.0f;                             // begins to bite
    float biteRangeRunning = 0.0f;
    float biteReach = 0.0f;                             // a bite hits
    float nearRange = 0.0f;                             // stops at one who stands still
    float defensiveRange = 0.0f;                        // a defensive one keeps away
    S_Span bark;                                        // between two barks: at the target,
    S_Span noticeBark;                                  // at something noticed,
    S_Span idleBark;                                    // at nothing
    int memory = 0;                                     // of a sound
    float runDistance = 0.0f;                           // runs after his master
};
// How a dog sees: how much farther, times these. (Degrees in the file, radians here.)
struct S_DogSight {
    float halfAngle = 0.0f;                             // radians
    float crouching = 0.0f;
    float lying = 0.0f;
    float slow = 0.0f;
    float walk = 0.0f;
    float run = 0.0f;
};
// How loud things are to a dog.
struct S_DogHearing {
    float stepsSlow = 0.0f;
    float stepsWalk = 0.0f;
    float stepsRun = 0.0f;
    float stepsSprint = 0.0f;
    float speech = 0.0f;
    float things = 0.0f;
    float weapon = 0.0f;
    float shot = 0.0f;
    int notice = 0;                                     // barks at this or more
    int alarm = 0;                                      // tells the script
    int attack = 0;                                     // goes for the one who was so loud
};
struct S_Ai {
    S_Sight sight;
    S_Visibility visibility;
    S_Hearing hearing;
    S_Targets targets;
    S_GunTargets gunTargets;
    S_Aim aim;
    S_FireWait fireWait;
    S_GrenadeRules grenades;
    S_Aggressive aggressive;
    S_Post defensive, passive;
    S_Memory memory;
    S_Search search;
    S_Fight fight;
    S_Attack attack;
    S_Guard guard;
    S_LauncherRules launcher;
    S_Hide hide;
    S_Gunner gunner;
    S_FixedGun fixedGun;
    S_Sniper sniper;
    S_Morale morale;
    S_Broken broken;
    S_Dog dog;
    S_DogSight dogSight;
    S_DogHearing dogHearing;
};
const S_Ai &Ai();

// --- squad.toml ---------------------------------------------------------------------------------
// How the squad sees. (Degrees in the file, the dogs' in radians here.)
struct S_SquadSight {
    float halfAngle = 0.0f;                             // degrees
    float range = 0.0f;                                 // how much farther than others, times this
    float dogHalfAngle = 0.0f;                          // a dog: radians
    float dogRange = 0.0f;                              // m
};
// Which weapon a soldier of the squad takes: the first he has of a list, places in WeaponKinds().
struct S_SquadWeapons {
    std::vector<int> silent;                            // told to be silent; then the others
    std::vector<int> indoors;
    std::vector<int> noTarget;
    std::vector<int> soldierNear;
    std::vector<int> soldierMiddle;
    std::vector<int> soldierFar;
    std::vector<int> vehicleNear;
    std::vector<int> vehicleMiddle;
    std::vector<int> vehicleFar;
    float nearRange = 0.0f;                             // m
    float farRange = 0.0f;                              // m
    float smgRange = 0.0f;                              // m: he keeps what he has up to here
    float sidearmRange = 0.0f;
    float launcherRange[2] = {};                        // from and to
    float grenadeRange[2] = {};
    int checkTime = 0;                                  // ms between two looks for a better one
    int checkTimeEnemies = 0;                           // with enemies in view
    int switchTime = 0;                                 // and after a change
};
// How long something keeps the squad alert (ms).
struct S_SquadAlerts {
    int enemySeen = 0;
    int enemyLost = 0;
    int enemyKilled = 0;
    int body = 0;
    int shotAt = 0;
    int hit = 0;
    int steps = 0;
    int gunfire = 0;
    int bulletHit = 0;
    float threatRange = 0.0f;                           // m to one who is shot at: the others fire
    float friendlyFire = 0.0f;                          // the player's damage after which they turn on him
};
// When a soldier of the squad heals himself.
struct S_SquadHealing {
    int leastSkill = 0;                                 // first aid
    int belowHealth = 0;                                // percent
    int calmTime = 0;                                   // ms without a noise of his own
    int wait = 0;                                       // ms until the next time, for each point of first aid that is missing
    float waitMore = 0.0f;                              // and up to so many more
};
// How the squad follows.
struct S_SquadFollowing {
    int delay = 0;                                      // ms
    float runDistance = 0.0f;                           // m behind the leader
    float catchUp = 0.0f;                               // m to his place: hurries beyond,
    float slowDown = 0.0f;                              // goes slowly within
    float catchUpWaiting = 0.0f;                        // within the delay
    float slowDownWaiting = 0.0f;
    float roomStanding = 0.0f;                          // m he leaves the selected one who walks by
    float roomCrouching = 0.0f;
    float roomLying = 0.0f;
    float releaseRange = 0.0f;                          // m to one who is hit: those who hold their fire fight
    float grenadeRange = 0.0f;                          // m to a grenade thrown at him: he runs
};
// Where the soldiers go who are sent to a place, one after the other: m to its right and beyond it.
constexpr int SQUAD_PLACES = 16;
struct S_SquadPlaces {
    float places[SQUAD_PLACES][2] = {};
};
// The orders of the squad's commander.
struct S_SquadCommands {
    float range = 0.0f;                                 // m to the selected soldier
    S_Span idleGap;                                     // ms between two who say that they are done
    int traitorTime = 0;                                // ms the squad fires at the player's soldier who has hit it
    int formationWait = 0;                              // ms until they go back to their places
    float throwLeast = 0.0f;                            // m to the place a grenade is thrown at
    S_Span engage;                                      // ms they fire at a place
};
// How long until one with the same voice says the same sentence again (ms).
struct S_SquadSpeech {
    int enemySeen = 0;
    int enemyLost = 0;
    int underFire = 0;
    int noise = 0;
    int enemyHit = 0;
    int inTheWay = 0;                                   // a friend in the line of fire
    int weaponLost = 0;
    int other = 0;                                      // answers to orders and the like
    int leader = 0;                                     // the player's own soldier: an enemy seen or lost
    float farEnemy = 0.0f;                              // m from which on a new enemy is said to be far
};
// Taking cover in a direction: five places in a wedge, for each the cover nearest to it.
constexpr int COVER_PLACES = 5;
struct S_SquadCover {
    float places[COVER_PLACES][2] = {};                 // m to the right and ahead
    float ahead = 0.0f;                                 // m from the selected soldier to the wedge
    float range = 0.0f;                                 // m from the wedge to a cover
    float rise = 0.0f;                                  // m up or down
    float apart = 0.0f;                                 // m between two covers
    float walkRange = 0.0f;                             // m to the walking point taken for a missing one
    float aim = 0.0f;                                   // m ahead: what they look at
    int crouchOneIn = 0;                                // of those who find none
};
// Going on in bounds.
struct S_SquadBounds {
    float distance = 0.0f;                              // m
    int hops = 0;
    float least = 0.0f;                                 // m that are worth a hop
    int apart = 0;                                      // ms between two soldiers
    int wait = 0;                                       // ms before each hop but the first, for each soldier but two
    float part = 0.0f;                                  // (of the distance, a hop's)
};
// Doors: the first of two soldiers waits right before it, the second beside him. (m, ms)
struct S_SquadDoors {
    float first = 0.0f;
    float second = 0.0f;                                // back and to the side
    float through = 0.0f;                               // beyond it: the second to the side too
    int secondAfter = 0;
    float throwerBefore = 0.0f, throwerBeside = 0.0f;   // who throws a grenade into the room
    float throwerNear = 0.0f;                           // m to that place
    float throwAhead = 0.0f;
};
// Ladders: up to three. (m, ms)
struct S_SquadLadders {
    float firstBefore = 0.0f, firstBeside = 0.0f;
    float second = 0.0f;                                // before it
    float third = 0.0f;                                 // before and beside it
    float beyond = 0.0f;                                // the top
    int secondAfter = 0, thirdAfter = 0;
};
// How long a soldier can still look for what he noticed (ms), and how long he then looks there.
struct S_SquadAttention {
    int enemyLost = 0;
    int enemyKilled = 0;
    int shotAt = 0;
    int sound = 0;
    int hit = 0;
    S_Span head, body;                                  // who walks turns the head alone
};
struct S_Squad {
    S_SquadSight sight;
    S_SquadWeapons weapons;
    S_SquadAlerts alerts;
    S_SquadHealing healing;
    S_SquadFollowing following;
    S_SquadAttention attention;
    S_SquadCommands commands;
    S_SquadSpeech speech;
    S_SquadPlaces moveTo;
    S_SquadCover cover;
    S_SquadBounds bounds;
    S_SquadDoors doors;
    S_SquadLadders ladders;
};
const S_Squad &Squad();

// --- formations.toml -------------------------------------------------------------------------------
constexpr int FORMATIONS = 11, FORMATION_PLACES = 6;
// By E_FormationType: the first place is the leader's.
struct S_Formation {
    // To the right of the leader and before him (m), and the direction he faces there, to the right and ahead.
    float places[FORMATION_PLACES][4] = {};
};
struct S_FormationRules {
    float apart = 0.0f;                                 // m: two are no nearer to each other
};
// How far apart the squad's formation is: its places times `nearest` and `step` for each of the player's steps.
struct S_FormationSpread {
    int start = 0;
    int most = 0;
    float nearest = 0.0f;
    float step = 0.0f;
};
struct S_Formations {
    S_FormationRules rules;
    S_FormationSpread squad;
    S_Formation types[FORMATIONS];
};
const S_Formations &Formations();

// ---------------------------------------------------------------------------------------------------
// Adds what the machines of a network game have to have alike (game_tables::Checksum).
void AddTo(C_Fnv &sum);
// (The test: the tables are read again.)
void Forget();

// What the tables can have (table_schema.h), for hd2mod.
void Describe(table_schema::S_Schema &schema);

}  // namespace soldier_tables

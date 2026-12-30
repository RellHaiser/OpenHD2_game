// (Port) Values that the original has in its code, from OpenHD2's own tables (data/tables, docs/Data_Tables.md): the
// difficulty levels, what is special about missions and campaigns, the fire support, the effects that the code starts by
// their number and the cameras. (Vehicles, shots and planes: combat_tables.h; the soldiers: soldier_tables.h; the rules of
// network games: mp_table.h.) Each table is read when it is first asked for, so not before the archives are open, and stays
// as it is until the program ends.
//
// What a struct has here is of an entry that no file says anything about; where it is 0 or empty, the built-in file has the
// value. test_game_tables compares them all with the original's code.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "common/toml_file.h"

struct S_CameraSettings;

namespace game_tables {

// --- difficulty.toml -------------------------------------------------------------------------------
// A level: 1 easy .. 4 very hard. (Network games: 3, cooperative ones the server's.)
struct S_Difficulty {
    // An enemy's health, morale and skills (from STAT_SHOOTING on), times this, rounded down.
    float enemyHealth = 1.0f;
    float enemyMorale = 1.0f;
    float enemySkills = 1.0f;
    bool enemyExperts = false;                          // all skills 100, STAT_ENDURANCE and the morale too
    float enemySpread = 1.0f;                           // how far an enemy's shots scatter, times this
    float damageTaken = 1.0f;                           // a bullet's damage to the player and the squad, times this
    float damageDealt = 1.0f;                           // and of the player's bullets to others
    bool helmetHeadshots = true;                        // a bullet through a player's helmet does more damage
    bool radar = true;                                  // the compass shows the soldiers near
    // Single player alone:
    float recoil = 1.0f;                                // times this
    float vehicleDamage = 1.0f;                         // a direct hit of the player's projectiles on a vehicle, times this
    bool steadyView = false;                            // a hit moves the player's view little, whatever his endurance
    int saves = -1;                                     // how often a mission can be saved; -1 always
    bool healing = true;                                // the squad is healed where a script does it
    bool cheats = true;
};
const S_Difficulty &Difficulty(int level);

// --- missions.toml ---------------------------------------------------------------------------------
// By the name of the mission's folder.
struct S_MissionLook {
    bool cold = false;                                  // the soldiers' breath is seen
    int camouflage = 0;                                 // their painted faces: 0 none, 1, 2
    float soldierLight = 0.0f;                          // 0..1: how far soldiers in the dark are lit up
    float footprintLight = 1.0f;                        // the brightest a footprint gets
    bool wheelEffects = true;                           // wheels raise dust (single player alone)
    int endWait = 4000;                                 // ms it goes on after its objectives are decided (single player alone)
};
S_MissionLook MissionLook(const char *folder);

// --- campaigns.toml --------------------------------------------------------------------------------
// By the campaign's number, its Gamedata<nn>.gdt's, and the mission's in it (C_Campaign::GetMissionRules).
struct S_CampaignMission {
    bool solo = false;                                  // one soldier goes
    bool saves = true;                                  // it can be saved
    bool medals = true;                                 // it brings medals
    bool singleMission = true;                          // it is among the missions to play on their own
    bool equipmentScreen = true;                        // the soldiers are equipped when it is played on its own
};
const S_CampaignMission &CampaignMission(int campaign, int mission);
struct S_CampaignOperation {
    bool selectionScreen = false;                       // the squad is chosen on the selection screen
    std::vector<int> medalSoldiers;                     // who has the defence medal at its start (HumanStore.def's order)
    std::vector<int> medals;                            // who does not have them yet gets one of these, the first before
    std::vector<int> withoutMedals;                     // nobody gets these in it, whatever he has done
    std::string endModel;                               // the screen at its end (empty: none)
    int endText = -1;                                   // and its text, the operation's history (-1: none)
};
const S_CampaignOperation &CampaignOperation(int campaign, int operation);
// All that the files say of a campaign, for what changes the original's (campaign_table.h); null: nothing.
const toml_file::S_Value *CampaignValues(int campaign);
// The operation whose end screen is shown at the end of this one: itself, but the first campaign's first for one that the
// original's table (0x00841670) has no place for and that has no screen here either: a campaign after the game's two (-1 for a
// custom one) or an operation after the eighth.
const S_CampaignOperation &OperationEnd(int campaign, int operation);

// --- fire_support.toml, and Tables\airsupport.tbl --------------------------------------------------
// The planes of a kind.
struct S_Planes {
    std::string model;
    float speed = 0.0f;                                 // m/s
    int sound = 0;                                      // the engine's group (SOUND_CHAPTER_VEHICLE_NOT_CAR)
    int bombs = 0;                                      // the blasts each plane adds (clients)
    float damage = 0.0f;                                // the explosion's (server)
    float range = 0.0f;                                 // m: the explosion's; the blasts fall within it
};
struct S_AirAttack {
    float height = 0.0f;                                // m above the target
    int arrival = 0;                                    // ms until the planes are over the target
    int aftermath = 0;                                  // ms from then until the team can call again
};
struct S_Artillery {
    float height = 0.0f;                                // m: the shells fall from there
    int arrival = 0;                                    // ms until the first shell hits
    int aftermath = 0;                                  // ms from then until the team can call again
    int shells = 0;
    int gap = 0;                                        // ms: a shell follows the one before it after less than this
    float spread = 0.0f;                                // m: how far from the target the others hit, to each side
    float damage = 0.0f;
    float firstRange = 0.0f;                            // m: the first shell's explosion
    float range = 0.0f;                                 // m: the others'
};
struct S_FireSupport {
    static constexpr int KINDS = 16;

    S_AirAttack airAttack;
    S_Planes planes[KINDS];                             // by S_AirAttackRequest::kind
    S_Artillery artillery;
};
const S_FireSupport &FireSupport();

// --- effects.toml ----------------------------------------------------------------------------------
// The entries of Tables\effects.def that the code starts (-1: none).
struct S_Effects {
    int explosions[3] = {};                             // one of them, by chance
    int rainDrop = 0, rainRing = 0;                     // a drop on something, and on water
    int splash = 0;                                     // a body falling into water
    int stepDust = 0;
    int breath = 0, breathMoving = 0;                   // in cold missions
    int cigarette = 0;
    int wreckFire = 0, wreckSmoke = 0;
    int planeSmoke = 0;                                 // a plane shot down
    int planeCrash = 0, planeCrashFire = 0;
    int planeShot = 0, planeDust = 0;                   // an attacking plane's shot landing, and the dust under it
    int flare = 0;
    std::vector<int> whilePaused;                       // these go on while the game is paused
};
const S_Effects &Effects();
// [smoke.<number>]: an effect that the computer's soldiers cannot see through (game/smoke.h), a ball. Only the server asks for
// it, and a client's compass.
struct S_Smoke {
    float radius = 5.0f;                                // m
    float height = 0.0f;                                // m: its centre above the effect's place
    int grow = 3000;                                    // ms until it has that radius
    int hold = 20000;                                   // ms from then until it fades; -1 until a script ends the effect
    int fade = 5000;                                    // ms
    float seeThrough = 2.0f;                            // m of it, not faded, hide what is behind them
};
// Null: an effect without smoke.
const S_Smoke *Smoke(int effect);

// --- cameras.toml ----------------------------------------------------------------------------------
struct S_Camera {
    float lookTurn = 0.0f;                              // radians for one unit of a look action
    float turnSpeed = 0.0f, slowTurnSpeed = 0.0f;       // how fast it turns to where it should look; the slow one: view 7
    // In degrees in the file, here in radians: how far one can look aside and up or down in a vehicle, and the highest
    // and lowest view then; the field of view of the weapon in the hands.
    float vehicleYaw = 0.0f, vehiclePitch = 0.0f, vehicleElevation = 0.0f;
    float weaponFov = 0.0f;
    int shakeTime = 0;                                  // ms: after an explosion near it
    float cutsceneShake = 0.0f;                         // how much farther away that can be in a cutscene, times
};
const S_Camera &Camera();
// Changes the views of Tables\gamecam.set.
void ChangeCameraViews(S_CameraSettings *views, int count);

// ---------------------------------------------------------------------------------------------------
// A number for what the machines of a network game have to have alike: of the difficulty and the fire support, and of
// combat_tables.h and soldier_tables.h.
uint32_t Checksum();
// (The test: the tables are read again.)
void Forget();

}  // namespace game_tables

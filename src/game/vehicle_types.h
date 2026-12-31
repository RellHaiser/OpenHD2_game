// (Port) How the vehicles drive, take damage and sound, and how their headlights look, as a table:
// data/tables/vehicle_types.toml, and the files of Tables\OpenHD2 over it (data_tables.h). docs/Data_Tables.md describes it.
//
// The original has these values in the missions: each vehicle of each actors.bin has a block of its own (S_VehicleParams). The
// table has every set of values that its missions use, by a name. A mission's vehicle is recognised by its block, which is that
// of one of these types as the built-in table has it, and takes the type's values. So without changes of the table nothing
// changes; a vehicle with other values (a mission that somebody made) keeps them.
//
// The structs' members without a word here are said in the file. What the original's code does not use of the block is in
// neither: its first set of sounds, which nothing switches on, and some single values.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "game/vehicle_params.h"

class C_Fnv;

namespace vehicle_types {

constexpr int GEARS = 10;                               // forward ones, at most

// --- types -----------------------------------------------------------------------------------------
struct S_Body {
    std::string sounds, damage, headlights;             // the names of these
    float mass = 0.0f;
    float inertia[3] = {};
    float centre[3] = {};
    float gravity = 0.0f;
    bool roof = false;
    float cameraHeight = 0.0f;
    bool ownFriction = false;
    float friction = 0.0f, bounce = 0.0f;
};
struct S_Engine {
    float power = 0.0f, efficiency = 0.0f;
    float torque = 0.0f, idleTorque = 0.0f, limitTorque = 0.0f;
    float torqueRevs[2] = {};
    float powerRevs = 0.0f, limitRevs = 0.0f, idleRevs = 0.0f;
    float braking = 0.0f, flywheel = 0.0f;
    float tank = 0.0f, fuelUse = 0.0f;
};
struct S_Gears {
    float reverse = 0.0f;
    std::vector<float> forward, shiftUp, shiftDown;
    float clutchTorque = 0.0f;
    float clutchTime[2] = {};
    float clutchRevs[2] = {};
};
struct S_Steering {
    float angle = 0.0f, fastAngle = 0.0f, split = 0.0f;
    float rate[2] = {}, fastRate[2] = {};
    float wheel = 0.0f;
    bool withTracks = false;
};
struct S_Brakes {
    float torque = 0.0f, time = 0.0f;
    float handbrake = 0.0f, handbrakeTime = 0.0f;
    bool antilock = false, stability = false;
};
struct S_Traction {
    float mostAcceleration = 0.0f, easing = 0.0f;
    int fromGear = 0;
};
struct S_Air {
    float drag[2] = {}, frontDownforce[2] = {}, rearDownforce[2] = {};
};
struct S_Axles {
    std::vector<int> driven, steered, handbrake, effects;   // the axles' numbers, from 1
    std::vector<int> tyre;
    std::vector<float> spring, travel, bump, rebound;
    std::vector<float> toe, camber, caster, inclination;
    std::vector<float> steerShare, brakeShare;
    std::vector<float> skidAngle, squealFrom, squealTo;
};
// (As tyre_table::S_Surface, for wheels of the tyre type 0.)
struct S_OwnTyre {
    std::vector<float> mostGrip, peakSlip, fullSlip, slideGrip, tiltGrip, gripAlong, gripAcross, rolling;
    std::vector<float> rimMostGrip, rimGripAlong, rimGripAcross, rimRolling;
};
struct S_Exhaust {
    int effect = 0;
    float speed = 0.0f;
    float blow[2] = {};
};
struct S_Bumps {
    bool own = false;
    float smooth[2] = {}, rough[2] = {};
    float height = 0.0f;
};
struct S_Tracks {
    float scroll = 0.0f;
};
struct S_Type {
    S_Body body;                                        // (its values stand in the type itself)
    S_Engine engine;
    S_Gears gears;
    S_Steering steering;
    S_Brakes brakes;
    S_Traction traction;
    S_Air air;
    S_Axles axles;
    S_OwnTyre ownTyre;
    S_Exhaust exhaust;
    S_Bumps bumps;
    S_Tracks tracks;
};

// --- damage ----------------------------------------------------------------------------------------
struct S_EngineDamage {
    float hit[2] = {};
    float health = 0.0f, absorbed = 0.0f;
    float powerLeft = 0.0f;
    float smokeHealth = 0.0f, heavySmokeHealth = 0.0f, smokeSpeed = 0.0f;
    int smokeEffect = 0, heavySmokeEffect = 0;
};
struct S_GearboxDamage {
    float hit[2] = {};
    float health = 0.0f, absorbed = 0.0f;
};
struct S_WheelDamage {
    float hit[2] = {};
    float health = 0.0f, absorbed = 0.0f;
    float bend = 0.0f, bendHealth = 0.0f;
};
struct S_BodyDamage {
    float hit[2] = {};
    float absorbed = 0.0f;
    float dent[3] = {};
};
struct S_PartDamage {
    float hit[2] = {};
    float health = 0.0f, absorbed = 0.0f;
    float dent[3] = {};
    float crackHealth = 0.0f;                           // (of the glass and the lamps alone)
};
struct S_Glass {
    std::string texture, textureAlpha;
};
struct S_Damage {
    S_Glass cracked;                                    // (in the damage itself)
    S_EngineDamage engine;
    S_GearboxDamage gearbox;
    S_WheelDamage wheels;
    S_BodyDamage body;
    S_PartDamage glass, lamps;
    S_PartDamage bumper, mirror, wing, plate, door, spareWheel, roof;
};

// --- sounds ----------------------------------------------------------------------------------------
struct S_Layer {
    std::string sound;
    float pitch[2] = {}, revs[2] = {}, full[2] = {};
    float volume[2] = {};
    bool notInNeutral = false;
};
struct S_CrashSound {
    std::string sound, sound2;
    float speed = 0.0f;
    bool onlyInAir = false;
};
struct S_OneSounds {
    std::string start, stop, fail;
    std::string idle;
    float idleUntil = 0.0f, idleVolume = 0.0f;
    std::string simple;
    float simplePitch[2] = {}, simpleFull = 0.0f, simpleVolume = 0.0f;
    float range[2] = {}, rangeVolume[2] = {};
    float load[2] = {}, loadRise = 0.0f, loadFall = 0.0f;
    std::string rolling;
    float rollingPitch[2] = {}, rollingFrom = 0.0f, rollingFull = 0.0f;
    float rollingRange[2] = {}, rollingRangeVolume[2] = {};
    std::string gear, gear2, handbrake, squeal, bump, burst, glass, doorOpen, doorShut;
    float squealSpin[2] = {}, squealRise = 0.0f;
    float otherRange[2] = {}, otherRangeVolume[2] = {};
};
struct S_Sounds {
    S_OneSounds one;                                    // (in the sounds themselves)
    S_Layer pull[VEHICLE_SOUND_LAYERS], coast[VEHICLE_SOUND_LAYERS], reverse[VEHICLE_SOUND_LAYERS];
    S_CrashSound crash[VEHICLE_CRASH_SOUNDS];
};

// --- headlights ------------------------------------------------------------------------------------
// (Not in the missions: the original has them in its code, the same for all. C_Vehicle::SetHeadlightLook uses them.)
struct S_Beam {
    float color[3] = {};
    float power = 0.0f;
    float reach = 0.0f, width = 0.0f, height = 0.0f;
};
struct S_SpotLight {
    float color[3] = {};
    float power = 0.0f;
    float reach = 0.0f, fade = 0.0f;
    float angle[2] = {};
};
struct S_Glow {
    float color[3] = {};
};
struct S_Headlights {
    S_Beam beam;
    S_SpotLight light;
    S_Glow glow;
};

// --- who has which ---------------------------------------------------------------------------------
struct S_Model {
    std::string type;                                   // of a vehicle that no mission has
    bool everywhere = false;                            // the missions' too
};
struct S_Placed {
    std::string type;
};

struct S_Table {
    std::map<std::string, S_Type> types;
    std::map<std::string, S_Damage> damage;
    std::map<std::string, S_Sounds> sounds;
    std::map<std::string, S_Headlights> headlights;
    std::map<std::string, S_Model> models;              // by the model's file in small letters, without ".4ds"
    std::map<std::string, std::map<std::string, S_Placed>> missions;   // by the folder and the vehicle's name, in small letters
};
const S_Table &Table();
// As the program has it, without any file's changes.
const S_Table &BuiltIn();

// Writes the type's values, with its sounds and damage, into the block of a vehicle with so many axles. What has no effect there
// stays as it is.
void Put(const S_Table &table, const S_Type &type, int axles, S_VehicleParams &params);

// The name of the built-in type that the block has the values of; null: none.
const std::string *TypeOf(const S_VehicleParams &params, int axles);

// What the table makes of a mission's vehicle. `standard`: a block with a right value for everything. Returns the name of the type
// that the vehicle has now; empty: none, and it keeps its own values.
std::string Change(S_VehicleParams &params, const S_VehicleParams &standard, int axles, const std::string &mission,
            const std::string &vehicle, const std::string &model);

// The headlights of a type's vehicles, by its name. Without a type: "standard".
const S_Headlights &HeadlightsOf(const std::string &type);

// Adds what the machines of a network game need alike.
void AddTo(C_Fnv &sum);
void Forget();

}  // namespace vehicle_types

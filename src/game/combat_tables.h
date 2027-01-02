// (Port) What the original has in its code about vehicles, shots, attacking planes and supply boxes, as tables: the files of data/tables, and
// those of Tables\OpenHD2 over them (data_tables.h). docs/Data_Tables.md describes the files. Each table is read when it is
// first asked for. The structs' values without a word here are said in the files.
#pragma once

#include <cstdint>
#include <string>

#include "game/table_values.h"

class C_Fnv;

namespace table_schema {
struct S_Schema;
}

namespace combat_tables {

// --- vehicles.toml ------------------------------------------------------------------------------
struct S_RunOver {
    float speed = 0.0f;                                 // m/s (C_Human::OnCollisionEx)
    float damageSpeed = 0.0f;                           // m/s (CarOnBodyActorImpulse, CarIsActorFirm)
    int damage = 0;                                     // (16 bits in C_CarHitMessage)
    int leaving = 0;                                    // ms
};
// The crew's damage: the impulse for a kilogram of the vehicle, times these (CarOnVehicleImpact).
struct S_Crash {
    float world = 0.0f;
    float other = 0.0f;
    float roof = 0.0f;
    float roofAngle = 0.0f;                             // radians
    float roofDamage = 0.0f;
    float least = 0.0f;
};
struct S_VehicleHits {
    float part = 0.0f;
    float tyre = 0.0f;
};
struct S_Charge {
    int time = 0;                                       // ms
};
struct S_LooseParts {                                   // kg
    float bumper = 0.0f;
    float mirror = 0.0f;
    float light = 0.0f;
    float wing = 0.0f;
    float door = 0.0f;
};
struct S_VehicleRules {
    int respawn = 0;                                    // ms
    float fuel = 0.0f;
    float person = 0.0f;                                // kg
    float upright = 0.0f, bailOut = 0.0f;               // the cosines of its lean
};
struct S_GunRefills {                                   // ms
    uint32_t refill = 0;
    uint32_t fixedRefill = 0;
    uint32_t fixedCannonRefill = 0;
};
// The sound of a wheel without its tyre. The speeds are parts of the vehicle's highest.
struct S_RimSound {
    std::string sound;
    float insideRange[2] = {};                          // m: near and far, in the vehicle
    float insideVolume[2] = {};                         // and the volumes there
    float insidePitch[2] = {}, outsidePitch[2] = {};    // at the start's and the top speed
    float startSpeed = 0.0f;                            // it is heard from this speed on
    float fullSpeed = 0.0f;                             // from this one on at its full volume
    float topSpeed = 0.0f;                              // to this one its pitch rises
};
struct S_Vehicles {
    S_RunOver runOver;
    S_Crash crash;
    S_VehicleHits hits;
    S_Charge charge;
    S_LooseParts parts;
    S_VehicleRules rules;
    S_GunRefills guns;
    S_RimSound rimSound;
};
const S_Vehicles &Vehicles();

// --- shots.toml ---------------------------------------------------------------------------------
struct S_Flight {
    float gravity = 0.0f;                               // m/s2 (what is thrown is a rigid body, with the physics' own)
    float range = 0.0f;                                 // m
    float ownBody = 0.0f;                               // m
    float nearMiss = 0.0f;                              // m
};
struct S_Ricochet {
    float headOn = 0.0f;                                // the cosine to the surface's normal
    S_Span turn;                                        // DeflectVector's factor
    float speed = 0.0f;
    float damage = 0.0f;
};
// The share of its explosion's damage that a projectile has (C_ProjectileShot::Tick).
struct S_ExplosionShares {
    float level = 0.0f;
    float human = 0.0f;
    float vehicle = 0.0f;
};
struct S_Minefields {
    float range = 0.0f;                                 // m
    float damage = 0.0f;
    float vehicleRange = 0.0f;                          // m
    float vehicleDamage = 0.0f;
};
struct S_LaidMines {
    int arming = 0;                                     // ms
};
struct S_Throwing {
    int charge = 0;                                     // ms
    float crouching = 0.0f, lying = 0.0f;               // the most of a throw's strength
    float leastSpeed = 0.0f;                            // m/s
    int hands = 0, handsBelt = 0;                       // ms
    int wait = 0;                                       // ms
    float bounce = 0.0f;
    int friends = 0;                                    // ms
    int longest = 0;                                    // ms
    float perMs = 0.0f;                                 // (not in the file: 1 / charge)
};
struct S_Recoil {
    float aimed = 0.0f;
};
struct S_Shots {
    S_Flight flight;
    S_Ricochet ricochet;
    S_ExplosionShares explosions;
    S_Minefields minefields;
    S_LaidMines mines;
    S_Throwing throwing;
    S_Recoil recoil;
};
const S_Shots &Shots();

// --- planes.toml --------------------------------------------------------------------------------
struct S_PlaneDefaults {
    float health = 0.0f;
    float damage = 0.0f;
    float squadRange = 0.0f;                            // m
};
struct S_PlaneFlight {
    float speed = 0.0f;                                 // m/s
    float turn = 0.0f, turnAttack = 0.0f;               // radians a second
    float height = 0.0f, heightAttack = 0.0f, heightOver = 0.0f;   // m
    // m, along the ground:
    float over = 0.0f;
    float past = 0.0f;
    float back = 0.0f;
    float gone = 0.0f;
};
struct S_PlaneGuns {
    int interval = 0;                                   // ms
    float range = 0.0f;                                 // m
    S_Span shortRange;                                  // m
    float shortShare = 0.0f;
    float spread = 0.0f;                                // m
};
struct S_PlaneLook {
    int rollOneIn = 0;
    int flash = 0;                                      // ms
    float gunSound = 0.0f;                              // m
    float whizz = 0.0f;                                 // m
    float dustRange = 0.0f;                             // m
    int dustInterval = 0;                               // ms
    int dustTime = 0;                                   // ms
    float dustSpeed = 0.0f;                             // m/s
};
struct S_AttackPlanes {
    S_PlaneDefaults plane;
    S_PlaneFlight flight;
    S_PlaneGuns guns;
    S_PlaneLook look;
};
const S_AttackPlanes &Planes();

// --- supplies.toml ------------------------------------------------------------------------------
struct S_SupplyBoxes {
    int health = 0;
    int charges = 0;
    int mostCarried = 0;
};
struct S_SupplyDrop {
    int firstAfter = 0;                                 // ms
    float height = 0.0f;
    float speed = 0.0f;                                 // m/s
    int landed = 0;                                     // ms
    int fade = 0;

    // In m/ms, as the original has it (in memory: the same in every build).
    float SpeedPerMs() const
    {
        const volatile float perMs = speed * 0.001f;
        return perMs;
    }
};
struct S_SupplyPlane {
    int ahead = 0;                                      // ms
    float distance = 0.0f;
    float height = 0.0f;
    float speed = 0.0f;                                 // m/s

    float SpeedPerMs() const
    {
        const volatile float perMs = speed / 1000.0f;
        return perMs;
    }
};
struct S_SupplyLook {
    std::string crate, parachute;                       // models
    std::string flying, dropped, opening, closing;      // animations
    float flyingRate = 0.0f;
    int blend = 0;                                      // ms
};
struct S_SupplySounds {
    int plane = 0, landed = 0, opening = 0, closing = 0, destroyed = 0;
};
struct S_Supplies {
    S_SupplyBoxes box;
    S_SupplyDrop drop;
    S_SupplyPlane plane;
    S_SupplyLook look;
    S_SupplySounds sounds;
};
const S_Supplies &Supplies();

// ---------------------------------------------------------------------------------------------------
// Adds what the machines of a network game have to have alike (game_tables::Checksum).
void AddTo(C_Fnv &sum);
// (The test: the tables are read again.)
void Forget();

// What the tables can have (table_schema.h), for hd2mod.
void Describe(table_schema::S_Schema &schema);

}  // namespace combat_tables

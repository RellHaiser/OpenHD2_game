// OpenHD2's tables of vehicles, shots, attacking planes and supply boxes (see combat_tables.h).
#include "game/combat_tables.h"

#include "game/table_fields.h"

namespace combat_tables {

namespace {

using namespace table_check;
using namespace table_fields;

constexpr float MANY = 60000.0f;                        // ms
constexpr float HOUR = 3600000.0f;                      // ms
constexpr float DAMAGE = 1000000.0f;

// --- the keys --------------------------------------------------------------------------------------

const Fields<S_RunOver> &RunOverFields()
{
    using T = S_RunOver;
    static const Fields<T> fields = {
        Field("speed", &T::speed, 0.0f, 1000.0f, USE_RULE),
        Field("damage_speed", &T::damageSpeed, 0.0f, 1000.0f, USE_RULE),
        Field("damage", &T::damage, 0.0f, 32767.0f, USE_RULE),          // (C_CarHitMessage: 16 bits with a sign)
        Field("leaving", &T::leaving, 0.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_Crash> &CrashFields()
{
    using T = S_Crash;
    static const Fields<T> fields = {
        Field("world", &T::world, 0.0f, 1000.0f, USE_RULE),
        Field("other", &T::other, 0.0f, 1000.0f, USE_RULE),
        Field("roof", &T::roof, 0.0f, 1000.0f, USE_RULE),
        Field("roof_angle", &T::roofAngle, 0.0f, 4.0f, USE_RULE),       // (from pi on: never)
        Field("roof_damage", &T::roofDamage, 0.0f, DAMAGE, USE_RULE),
        Field("least", &T::least, 0.0f, DAMAGE, USE_RULE),
    };
    return fields;
}

const Fields<S_VehicleHits> &VehicleHitsFields()
{
    using T = S_VehicleHits;
    static const Fields<T> fields = {
        Field("part", &T::part, 0.0f, 1000.0f, USE_RULE),
        Field("tyre", &T::tyre, 0.0f, 10.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Charge> &ChargeFields()
{
    using T = S_Charge;
    static const Fields<T> fields = {Field("time", &T::time, 1.0f, HOUR, USE_RULE)};
    return fields;
}

const Fields<S_LooseParts> &LoosePartsFields()
{
    using T = S_LooseParts;
    static const Fields<T> fields = {
        Field("bumper", &T::bumper, 0.1f, 10000.0f),
        Field("mirror", &T::mirror, 0.1f, 10000.0f),
        Field("light", &T::light, 0.1f, 10000.0f),
        Field("wing", &T::wing, 0.1f, 10000.0f),
        Field("door", &T::door, 0.1f, 10000.0f),
    };
    return fields;
}

const Fields<S_VehicleRules> &VehicleRulesFields()
{
    using T = S_VehicleRules;
    static const Fields<T> fields = {
        Field("respawn", &T::respawn, 0.0f, HOUR, USE_RULE),
        Field("fuel", &T::fuel, 0.0f, DAMAGE, USE_RULE),
        Field("person", &T::person, 0.0f, 10000.0f, USE_RULE),
        Field("upright", &T::upright, -1.0f, 1.0f, USE_RULE),
        Field("bail_out", &T::bailOut, -1.0f, 1.0f),                    // (single player alone)
    };
    return fields;
}

const Fields<S_GunRefills> &GunRefillsFields()
{
    using T = S_GunRefills;
    static const Fields<T> fields = {
        Field("refill", &T::refill, 0.0f, HOUR, USE_RULE),
        Field("fixed_refill", &T::fixedRefill, 0.0f, HOUR, USE_RULE),
        Field("fixed_cannon_refill", &T::fixedCannonRefill, 0.0f, HOUR, USE_RULE),
    };
    return fields;
}

const Fields<S_RimSound> &RimSoundFields()
{
    using T = S_RimSound;
    static const Fields<T> fields = {
        Text("sound", &T::sound),
        Field("inside_range", &T::insideRange, 0.0f, 1000.0f),
        Field("inside_volume", &T::insideVolume, 0.0f, 1.0f),
        Field("inside_pitch", &T::insidePitch, 0.01f, 10.0f),
        Field("outside_pitch", &T::outsidePitch, 0.01f, 10.0f),
        // (The start's speed below the others.)
        Field("start_speed", &T::startSpeed, 0.0f, 0.1f),
        Field("full_speed", &T::fullSpeed, 0.11f, 10.0f),
        Field("top_speed", &T::topSpeed, 0.11f, 10.0f),
    };
    return fields;
}

const Fields<S_Flight> &FlightFields()
{
    using T = S_Flight;
    static const Fields<T> fields = {
        Field("gravity", &T::gravity, -1000.0f, 1000.0f, USE_RULE),
        Field("range", &T::range, 1.0f, 10000.0f, USE_RULE),
        Field("own_body", &T::ownBody, 0.0f, 100.0f, USE_RULE),
        Field("near_miss", &T::nearMiss, 0.0f, 100.0f),
    };
    return fields;
}

const Fields<S_Ricochet> &RicochetFields()
{
    using T = S_Ricochet;
    static const Fields<T> fields = {
        Field("head_on", &T::headOn, 0.0f, 1.0f, USE_RULE),
        Field("turn", &T::turn, 1.0f, 2.0f, USE_RULE),
        Field("speed", &T::speed, 0.0f, 10.0f, USE_RULE),
        Field("damage", &T::damage, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_ExplosionShares> &ExplosionSharesFields()
{
    using T = S_ExplosionShares;
    static const Fields<T> fields = {
        Field("level", &T::level, 0.0f, 1000.0f, USE_RULE),
        Field("human", &T::human, 0.0f, 1000.0f, USE_RULE),
        Field("vehicle", &T::vehicle, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_Minefields> &MinefieldsFields()
{
    using T = S_Minefields;
    static const Fields<T> fields = {
        Field("range", &T::range, 0.0f, 1000.0f, USE_RULE),
        Field("damage", &T::damage, 0.0f, DAMAGE, USE_RULE),
        Field("vehicle_range", &T::vehicleRange, 0.0f, 1000.0f),        // (single player alone, as the next)
        Field("vehicle_damage", &T::vehicleDamage, 0.0f, DAMAGE),
    };
    return fields;
}

const Fields<S_LaidMines> &LaidMinesFields()
{
    using T = S_LaidMines;
    static const Fields<T> fields = {Field("arming", &T::arming, 0.0f, HOUR, USE_RULE)};
    return fields;
}

const Fields<S_Throwing> &ThrowingFields()
{
    using T = S_Throwing;
    static const Fields<T> fields = {
        Field("charge", &T::charge, 1.0f, MANY, USE_RULE),
        Field("crouching", &T::crouching, 0.0f, 1.0f, USE_RULE),
        Field("lying", &T::lying, 0.0f, 1.0f, USE_RULE),
        Field("least_speed", &T::leastSpeed, 0.0f, 1000.0f, USE_RULE),
        Field("hands", &T::hands, 0.0f, MANY, USE_RULE),
        Field("hands_belt", &T::handsBelt, 0.0f, MANY, USE_RULE),
        Field("wait", &T::wait, 0.0f, MANY, USE_RULE),
        Field("bounce", &T::bounce, 0.0f, DAMAGE, USE_RULE),
        Field("friends", &T::friends, 0.0f, MANY),                      // (single player alone)
        Field("longest", &T::longest, 1.0f, HOUR, USE_RULE),
    };
    return fields;
}

const Fields<S_Recoil> &RecoilFields()
{
    using T = S_Recoil;
    static const Fields<T> fields = {Field("aimed", &T::aimed, 0.0f, 100.0f, USE_RULE)};
    return fields;
}

const Fields<S_PlaneDefaults> &PlaneDefaultsFields()
{
    using T = S_PlaneDefaults;
    static const Fields<T> fields = {
        Field("health", &T::health, 1.0f, DAMAGE, USE_RULE),
        Field("damage", &T::damage, 0.0f, DAMAGE, USE_RULE),
        Field("squad_range", &T::squadRange, 0.0f, 10000.0f),           // (single player alone)
    };
    return fields;
}

const Fields<S_PlaneFlight> &PlaneFlightFields()
{
    using T = S_PlaneFlight;
    static const Fields<T> fields = {
        Field("speed", &T::speed, 1.0f, 1000.0f, USE_RULE),
        Field("turn", &T::turn, 0.01f, 10.0f, USE_RULE),
        Field("turn_attack", &T::turnAttack, 0.01f, 10.0f, USE_RULE),
        Field("height", &T::height, 1.0f, 1000.0f, USE_RULE),
        Field("height_attack", &T::heightAttack, 1.0f, 1000.0f, USE_RULE),
        Field("height_over", &T::heightOver, 1.0f, 1000.0f, USE_RULE),
        Field("over", &T::over, 0.0f, 10000.0f, USE_RULE),
        Field("past", &T::past, 0.0f, 10000.0f, USE_RULE),
        Field("back", &T::back, 0.0f, 10000.0f, USE_RULE),
        Field("gone", &T::gone, 0.0f, 10000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_PlaneGuns> &PlaneGunsFields()
{
    using T = S_PlaneGuns;
    static const Fields<T> fields = {
        Field("interval", &T::interval, 1.0f, MANY, USE_RULE),
        Field("range", &T::range, 0.0f, 10000.0f, USE_RULE),
        Field("short", &T::shortRange, 0.0f, 10000.0f, USE_RULE),
        Field("short_share", &T::shortShare, 0.0f, 1.0f, USE_RULE),
        Field("spread", &T::spread, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_PlaneLook> &PlaneLookFields()
{
    using T = S_PlaneLook;
    static const Fields<T> fields = {
        Field("roll_one_in", &T::rollOneIn, 1.0f, 32767.0f),
        Field("flash", &T::flash, 1.0f, MANY),
        Field("gun_sound", &T::gunSound, 0.0f, 10000.0f),
        Field("whizz", &T::whizz, 0.0f, 1000.0f),
        Field("dust_range", &T::dustRange, 0.0f, 10000.0f),
        Field("dust_interval", &T::dustInterval, 1.0f, MANY),
        Field("dust_time", &T::dustTime, 0.0f, MANY),
        Field("dust_speed", &T::dustSpeed, 0.0f, 1000.0f),
    };
    return fields;
}

const Fields<S_SupplyBoxes> &SupplyBoxesFields()
{
    using T = S_SupplyBoxes;
    static const Fields<T> fields = {
        Field("health", &T::health, 1.0f, DAMAGE, USE_RULE),
        Field("charges", &T::charges, 1.0f, 10000.0f, USE_RULE),
        Field("most_carried", &T::mostCarried, 0.0f, 10000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_SupplyDrop> &SupplyDropFields()
{
    using T = S_SupplyDrop;
    static const Fields<T> fields = {
        Field("first_after", &T::firstAfter, 1.0f, HOUR, USE_RULE),     // (0: never)
        Field("height", &T::height, 1.0f, 1000.0f, USE_RULE),
        Field("speed", &T::speed, 0.1f, 1000.0f, USE_RULE),
        Field("landed", &T::landed, 1.0f, MANY, USE_RULE),
        Field("fade", &T::fade, 1.0f, MANY, USE_RULE),
    };
    return fields;
}

const Fields<S_SupplyPlane> &SupplyPlaneFields()
{
    using T = S_SupplyPlane;
    static const Fields<T> fields = {
        Field("ahead", &T::ahead, 0.0f, HOUR, USE_RULE),
        Field("distance", &T::distance, 0.0f, 10000.0f, USE_RULE),
        Field("height", &T::height, 0.0f, 10000.0f, USE_RULE),
        Field("speed", &T::speed, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}

const Fields<S_SupplyLook> &SupplyLookFields()
{
    using T = S_SupplyLook;
    static const Fields<T> fields = {
        Text("crate", &T::crate, 1),
        Text("parachute", &T::parachute, 1),
        Text("flying", &T::flying),
        Field("flying_rate", &T::flyingRate, 0.0f, 100.0f),
        Text("dropped", &T::dropped),
        Text("opening", &T::opening),
        Text("closing", &T::closing),
        Field("blend", &T::blend, 1.0f, MANY),
    };
    return fields;
}

const Fields<S_SupplySounds> &SupplySoundsFields()
{
    using T = S_SupplySounds;
    static const Fields<T> fields = {
        Field("plane", &T::plane, 0.0f, 32767.0f),
        Field("landed", &T::landed, 0.0f, 32767.0f),
        Field("opening", &T::opening, 0.0f, 32767.0f),
        Field("closing", &T::closing, 0.0f, 32767.0f),
        Field("destroyed", &T::destroyed, 0.0f, 32767.0f),
    };
    return fields;
}

}  // namespace

// --- the files' tables (see table_fields.h) -------------------------------------------------------

template <class F> static void ForEach(S_Vehicles &table, F section)
{
    section("run_over", table.runOver, RunOverFields());
    section("crash", table.crash, CrashFields());
    section("hits", table.hits, VehicleHitsFields());
    section("charge", table.charge, ChargeFields());
    section("parts", table.parts, LoosePartsFields());
    section("rules", table.rules, VehicleRulesFields());
    section("guns", table.guns, GunRefillsFields());
    section("rim_sound", table.rimSound, RimSoundFields());
}
template <class F> static void ForEach(S_Shots &table, F section)
{
    section("flight", table.flight, FlightFields());
    section("ricochet", table.ricochet, RicochetFields());
    section("explosions", table.explosions, ExplosionSharesFields());
    section("minefields", table.minefields, MinefieldsFields());
    section("mines", table.mines, LaidMinesFields());
    section("throwing", table.throwing, ThrowingFields());
    section("recoil", table.recoil, RecoilFields());
}
template <class F> static void ForEach(S_AttackPlanes &table, F section)
{
    section("plane", table.plane, PlaneDefaultsFields());
    section("flight", table.flight, PlaneFlightFields());
    section("guns", table.guns, PlaneGunsFields());
    section("look", table.look, PlaneLookFields());
}
template <class F> static void ForEach(S_Supplies &table, F section)
{
    section("box", table.box, SupplyBoxesFields());
    section("drop", table.drop, SupplyDropFields());
    section("plane", table.plane, SupplyPlaneFields());
    section("look", table.look, SupplyLookFields());
    section("sounds", table.sounds, SupplySoundsFields());
}

namespace {

void ReadVehicles(S_Vehicles &vehicles, Problems &problems)
{
    ReadFile("vehicles", vehicles, problems);
}

void ReadShots(S_Shots &shots, Problems &problems)
{
    ReadFile("shots", shots, problems);
    shots.throwing.perMs = 1.0f / static_cast<float>(shots.throwing.charge);
}

void ReadPlanes(S_AttackPlanes &planes, Problems &problems) { ReadFile("planes", planes, problems); }
void ReadSupplies(S_Supplies &supplies, Problems &problems) { ReadFile("supplies", supplies, problems); }

using VehicleTable = C_Table<S_Vehicles, &ReadVehicles>;
using ShotTable = C_Table<S_Shots, &ReadShots>;
using PlaneTable = C_Table<S_AttackPlanes, &ReadPlanes>;
using SupplyTable = C_Table<S_Supplies, &ReadSupplies>;

}  // namespace

const S_Vehicles &Vehicles() { return VehicleTable::Get(); }
const S_Shots &Shots() { return ShotTable::Get(); }
const S_AttackPlanes &Planes() { return PlaneTable::Get(); }
const S_Supplies &Supplies() { return SupplyTable::Get(); }

void AddTo(C_Fnv &sum)
{
    AddRules(sum, Vehicles());
    AddRules(sum, Shots());
    AddRules(sum, Planes());
    AddRules(sum, Supplies());
}

void Forget()
{
    VehicleTable::Forget();
    ShotTable::Forget();
    PlaneTable::Forget();
    SupplyTable::Forget();
}

void Describe(table_schema::S_Schema &schema)
{
    table_fields::DescribeFile<S_Vehicles>("vehicles", schema);
    table_fields::DescribeFile<S_Shots>("shots", schema);
    table_fields::DescribeFile<S_AttackPlanes>("planes", schema);
    table_fields::DescribeFile<S_Supplies>("supplies", schema);
}

}  // namespace combat_tables

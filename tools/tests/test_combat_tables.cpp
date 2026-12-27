// The tables of vehicles, shots and attacking planes (src/game/combat_tables.h): that data/tables' files have the original's
// numbers, what a file of the game's folder changes, what is in the checksum, and what a wrong file does.
#include "game/combat_tables.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "game/game_tables.h"
#include "ls3d/rw_data.h"
#include "table_files.h"

using namespace combat_tables;

// (Only game_tables.cpp reads one, Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

// Whether a distance's square is the original's (in memory, not in an x87 register).
bool Squared(float distance, float square)
{
    const volatile float product = distance * distance;
    return product == square;
}

void TestVehicles()
{
    const S_Vehicles &table = Vehicles();
    // CarOnBodyActorImpulse, CarIsActorFirm, C_Car::ForgetLeaving, C_Human::OnCollisionEx
    CHECK(table.runOver.speed == 2.0f && table.runOver.damageSpeed == 4.0f && table.runOver.damage == 1000 && table.runOver.leaving == 3000);
    // CarOnVehicleImpact
    const S_Crash &crash = table.crash;
    CHECK(crash.world == 5.0f && crash.other == 3.0f && crash.roof == 15.0f && crash.roofAngle == 2.7f && crash.roofDamage == 1000.0f && crash.least == 20.0f);
    // C_Car::Hit, IsTyreHit, PlaceCharge
    CHECK(table.hits.part == 0.2f && table.hits.tyre == 0.7f && table.charge.time == 15000);
    // CarOnPartOff
    CHECK(table.parts.bumper == 10.0f && table.parts.mirror == 2.0f && table.parts.light == 4.0f && table.parts.wing == 7.0f && table.parts.door == 20.0f);
    // C_Car::StartMission, SetSeatOccupant, IsDrivable, Tick; C_StaticWeapon::Tick
    CHECK(table.rules.respawn == 38000 && table.rules.fuel == 1000.0f && table.rules.person == 80.0f);
    CHECK(table.rules.upright == 0.6f && table.rules.bailOut == 0.707f);
    CHECK(table.guns.refill == 30000 && table.guns.fixedRefill == 30000 && table.guns.fixedCannonRefill == 15000);
    // C_Vehicle::LoadSounds, ApplyParams, UpdateRimSound
    const S_RimSound &rim = table.rimSound;
    CHECK(rim.sound == "PNEU_PUNC.WAV" && rim.insideRange[0] == 6.0f && rim.insideRange[1] == 30.0f);
    CHECK(rim.insideVolume[0] == 0.3f && rim.insideVolume[1] == 0.2f);
    CHECK(rim.insidePitch[0] == 0.55f && rim.insidePitch[1] == 1.3f && rim.outsidePitch[0] == 0.55f && rim.outsidePitch[1] == 1.4f);
    CHECK(rim.startSpeed == 0.01f && rim.fullSpeed == 0.3f && rim.topSpeed == 0.6f);

    Use("vehicles", "[crash]\nroof = 8\n[rules]\nrespawn = 0\n");
    CHECK(Vehicles().crash.roof == 8.0f && Vehicles().crash.roofDamage == 1000.0f && Vehicles().rules.respawn == 0 && Vehicles().rules.fuel == 1000.0f);
    CHECK(g_reported.empty());
    Use();
}

void TestShots()
{
    const S_Shots &table = Shots();
    // C_BulletShot::Tick, CheckNearMiss; C_ProjectileShot::Tick
    CHECK(table.flight.gravity == 9.8f && table.flight.range == 600.0f && table.flight.ownBody == 5.0f && Squared(table.flight.nearMiss, 9.0f));
    CHECK(-table.ricochet.headOn == -0.95f && table.ricochet.turn.more == 0.1f && table.ricochet.turn.least == 1.1f);
    CHECK(table.ricochet.speed == 0.2f && table.ricochet.damage == 0.3f);
    CHECK(table.explosions.level == 0.5f && table.explosions.human == 1.0f && table.explosions.vehicle == 0.1f);
    // SendExplosionMessage, CarOnWheelGround; C_Mine::Advance
    CHECK(table.minefields.range == 5.0f && table.minefields.damage == 1000.0f && table.minefields.vehicleRange == 3.0f && table.minefields.vehicleDamage == 5000.0f);
    CHECK(table.mines.arming == 2000);
    // C_ThrownShot; C_PlayerController::StartThrow, UpdateCharge, ApplyRecoil
    const S_Throwing &throwing = table.throwing;
    CHECK(throwing.leastSpeed == 5.0f && throwing.bounce == 1.0f && throwing.friends == 200 && throwing.longest == 15001 - 1);
    CHECK(throwing.charge == 1000 && throwing.perMs == 0.001f && throwing.crouching == 0.85f && throwing.lying == 0.7f);
    CHECK(throwing.handsBelt == 1000 && throwing.hands == 1500 && throwing.wait == 2500 && table.recoil.aimed == 0.5f);

    Use("shots", "[throwing]\ncharge = 2000\n[ricochet]\nturn = [1.5, 1.5]\n[flight]\ngravity = 0\n");
    CHECK(Shots().throwing.perMs == 0.0005f && Shots().ricochet.turn.more == 0.0f && Shots().ricochet.turn.least == 1.5f && Shots().flight.gravity == 0.0f);
    CHECK(Shots().throwing.lying == 0.7f && g_reported.empty());
    Use();
}

void TestPlanes()
{
    const S_AttackPlanes &table = Planes();
    // C_AirAttack::SetFrame, FindAirAttackFor
    CHECK(table.plane.health == 100.0f && table.plane.damage == 70.0f && Squared(table.plane.squadRange, 22500.0f));
    // SetTarget, Fly
    const S_PlaneFlight &flight = table.flight;
    CHECK(flight.speed == 100.0f && flight.turn == 0.75f && flight.turnAttack == 0.4f);
    CHECK(flight.height == 30.0f && flight.heightAttack == 35.0f && flight.heightOver == 25.0f);
    CHECK(Squared(flight.over, 2500.0f) && Squared(flight.past, 6400.0f) && Squared(flight.back, 160000.0f) && Squared(flight.gone, 250000.0f));
    // Fire
    const S_PlaneGuns &guns = table.guns;
    CHECK(guns.interval == 25 && guns.range == 200.0f && guns.shortRange.more == 50.0f && guns.shortRange.least + guns.shortRange.more == 125.0f);
    CHECK(guns.shortShare == 0.15f && guns.spread * 2.0f == 6.0f && guns.spread == 3.0f);
    // UpdateEffects, Tick, S_Dust
    const S_PlaneLook &look = table.look;
    CHECK(look.rollOneIn == 4 && look.flash == 100 && Squared(look.gunSound, 160000.0f) && Squared(look.whizz, 100.0f));
    CHECK(Squared(look.dustRange, 3600.0f) && look.dustInterval == 3000 && look.dustTime == 3000 && look.dustSpeed == 37.0f);

    Use("planes", "[flight]\nspeed = 60\n");
    CHECK(Planes().flight.speed == 60.0f && Planes().flight.turn == 0.75f && Planes().plane.damage == 70.0f && g_reported.empty());
    Use();
}

// What counts in a network game is in the checksum, what does not is not.
// supply_box.cpp
void TestSupplies()
{
    const combat_tables::S_Supplies &table = combat_tables::Supplies();
    CHECK(table.box.health == 6000 && table.box.charges == 20 && table.box.mostCarried == 5);
    CHECK(table.drop.firstAfter == 3000 && table.drop.height == 85.0f && table.drop.landed == 2000 && table.drop.fade == 1000);
    CHECK(table.plane.ahead == 5001 && table.plane.distance == 150.0f && table.plane.height == 20.0f);
    // (In a millisecond, to the bit: the original's 0x3ba3d70b is not the float of 0.005.)
    const auto bits = [](float value) {
        uint32_t word;
        std::memcpy(&word, &value, sizeof word);
        return word;
    };
    CHECK(bits(table.drop.SpeedPerMs()) == 0x3ba3d70b && bits(table.plane.SpeedPerMs()) == bits(0.03f));
    CHECK(table.look.crate == "cratedummy" && table.look.parachute == "parachute" && table.look.flying == "#cratefly" && table.look.dropped == "#cratedrop");
    CHECK(table.look.opening == "#crateopen" && table.look.closing == "#crateclosed" && table.look.flyingRate == 1.5f && table.look.blend == 350);
    CHECK(table.sounds.plane == 8 && table.sounds.landed == 9 && table.sounds.opening == 10 && table.sounds.closing == 11 && table.sounds.destroyed == 12);
    CHECK(g_reported.empty());
    Use("supplies", "[box]\ncharges = 3\n[look]\ncrate = \"box\"\n");
    CHECK(combat_tables::Supplies().box.charges == 3 && combat_tables::Supplies().look.crate == "box" && combat_tables::Supplies().box.health == 6000);
    Use();
}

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
    const struct {
        const char *table, *rules[40], *looks[20];
    } values[] = {
        {"vehicles",
         {"[run_over]\nspeed = 3", "[run_over]\ndamage_speed = 5", "[run_over]\ndamage = 1", "[run_over]\nleaving = 0", "[crash]\nworld = 6", "[crash]\nother = 4",
          "[crash]\nroof = 1", "[crash]\nroof_angle = 3", "[crash]\nroof_damage = 1", "[crash]\nleast = 0", "[hits]\npart = 1", "[hits]\ntyre = 0",
          "[charge]\ntime = 1", "[rules]\nrespawn = 1", "[rules]\nfuel = 1", "[rules]\nperson = 1", "[rules]\nupright = 0",
          "[guns]\nrefill = 1", "[guns]\nfixed_refill = 1", "[guns]\nfixed_cannon_refill = 1"},
         {"[rules]\nbail_out = 0", "[parts]\nbumper = 1", "[parts]\nmirror = 1", "[parts]\nlight = 1", "[parts]\nwing = 1", "[parts]\ndoor = 1", "[rim_sound]\nstart_speed = 0",
          "[rules]\nfuel = 1000"}},
        {"shots",
         {"[flight]\ngravity = 9.81", "[flight]\nrange = 601", "[flight]\nown_body = 1", "[ricochet]\nhead_on = 1", "[ricochet]\nturn = [1.1, 1.3]", "[ricochet]\nspeed = 1",
          "[ricochet]\ndamage = 1", "[explosions]\nlevel = 1", "[explosions]\nhuman = 2", "[explosions]\nvehicle = 1", "[minefields]\nrange = 6", "[minefields]\ndamage = 1",
          "[mines]\narming = 1", "[throwing]\ncharge = 1", "[throwing]\ncrouching = 1", "[throwing]\nlying = 1", "[throwing]\nleast_speed = 1", "[throwing]\nhands = 1",
          "[throwing]\nhands_belt = 1", "[throwing]\nwait = 1", "[throwing]\nbounce = 2", "[throwing]\nlongest = 1", "[recoil]\naimed = 1"},
         {"[flight]\nnear_miss = 1", "[throwing]\nfriends = 1", "[minefields]\nvehicle_range = 1", "[minefields]\nvehicle_damage = 1"}},
        {"planes",
         {"[plane]\nhealth = 1", "[plane]\ndamage = 1", "[flight]\nspeed = 1", "[flight]\nturn = 1", "[flight]\nturn_attack = 1", "[flight]\nheight = 1",
          "[flight]\nheight_attack = 1", "[flight]\nheight_over = 1", "[flight]\nover = 1", "[flight]\npast = 1", "[flight]\nback = 1", "[flight]\ngone = 1",
          "[guns]\ninterval = 1", "[guns]\nrange = 1", "[guns]\nshort = [75, 126]", "[guns]\nshort_share = 1", "[guns]\nspread = 1"},
         {"[plane]\nsquad_range = 1", "[look]\nroll_one_in = 1", "[look]\nflash = 1", "[look]\ngun_sound = 1", "[look]\nwhizz = 1", "[look]\ndust_range = 1",
          "[look]\ndust_interval = 1", "[look]\ndust_time = 1", "[look]\ndust_speed = 1"}},
    };
    for (const auto &value : values) {
        for (const char *rule : value.rules) {
            if (rule && !CHECK(differs(value.table, rule)))
                std::printf("  %s\n", rule);
        }
        for (const char *look : value.looks) {
            if (look && !CHECK(!differs(value.table, look)))
                std::printf("  %s\n", look);
        }
    }
    Use();
}

void TestProblems()
{
    const struct {
        const char *table, *text, *problem;
    } wrong[] = {
        {"vehicles", "[run_over]\ndamage = 32768\n", "test.toml, line 2: run_over.damage has to be a whole number from 0 to 32767"},
        {"vehicles", "[charge]\ntime = 0\n", "test.toml, line 2: charge.time has to be a whole number from 1 to 3600000"},
        {"vehicles", "[rim_sound]\ninside_range = [1, 2, 3]\n",
         "test.toml, line 2: rim_sound.inside_range has to be two numbers from 0 to 1000, as [1, 2]"},
        {"vehicles", "[wheels]\n", "test.toml, line 1: wheels is not known"},
        {"shots", "[throwing]\ncharge = 0\n", "test.toml, line 2: throwing.charge has to be a whole number from 1 to 60000"},
        {"shots", "[ricochet]\nturn = 1.2\n", "test.toml, line 2: ricochet.turn has to be two numbers from 1 to 2, the second no smaller, as [1, 2]"},
        {"shots", "flight = 1\n", "test.toml, line 1: flight is not a table"},
        {"planes", "[look]\nroll_one_in = 0\n", "test.toml, line 2: look.roll_one_in has to be a whole number from 1 to 32767"},
        {"planes", "[guns]\ninterval = 0\n", "test.toml, line 2: guns.interval has to be a whole number from 1 to 60000"},
        {"planes", "[flight]\nheight = \"low\"\n", "test.toml, line 2: flight.height has to be a number from 1 to 1000"},
    };
    for (const auto &one : wrong) {
        Use(one.table, one.text);
        Vehicles(), Shots(), Planes();
        if (!CHECK(g_reported == Problems{one.problem}))
            std::printf("  %s\n  not %s\n", g_reported.empty() ? "nothing" : g_reported[0].c_str(), one.problem);
    }
    // The rest of the file counts.
    Use("shots", "[flight]\nrange = 0\ngravity = 5\n");
    CHECK(Shots().flight.range == 600.0f && Shots().flight.gravity == 5.0f);
    Use();
}

}  // namespace

int main()
{
    Use();
    TestVehicles();
    TestShots();
    TestPlanes();
    TestSupplies();
    TestChecksum();
    TestProblems();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

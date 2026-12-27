// (Port) The host's options that count for every player of a network game: co-op's, and the compass, the simulation
// fixes, climbing onto vehicles and the check of the players' tables in all of them. They go to the clients with the session's rules, in one the original
// sends and never reads (S_MpGameRules' +0x38, 1 in its games): a mark, and a bit for each option. Original clients and
// servers still play along. A client whose host is an original one, or has none on, has none.
//
// The host's own come from its [Game] settings (game/improved_options.h), which the create server screen sets; a console
// command of the same meaning
// ("compass", "knifetakedowns", "carrybodies", "coopdisguise", "simulationfixes", "climbvehicles",
// "checktables": net/net_console_commands.cpp) goes before the setting. The simulation fixes are not on that screen: [Fixes] Simulation.
//
// In the 1.12-compatible build (game/compat_112.h) network games have none: the rule goes out as the original's, a host's
// mark counts for nothing, the console does not have the commands, nor the create server screen the options. Climbing onto
// vehicles is there in them all the same, by each player's own setting: IsOn alone knows of it. The simulation fixes
// are single player's.
#pragma once

namespace host_options {

enum E_HostOption {
    KNIFE_TAKEDOWN = 0x01,      // [Game] CoopKnifeTakedown, in single player KnifeTakedown (game/knife_takedown.h)
    CARRY_BODIES = 0x02,        // [Game] CarryBodies (game/carry_bodies.h)
    DISGUISE = 0x04,            // [Game] CoopDisguise (game/coop_disguise.h)
    COMPASS = 0x08,             // [Game] Compass (game/net_compass.h); in every network game
    SIMULATION_FIXES = 0x10,    // [Fixes] Simulation; in every network game (every machine computes them)
    CLIMB_VEHICLES = 0x20,      // [Game] ClimbVehicles (C_HumanSpecialMoves::TryClimbOver); in every network game
    CHECK_TABLES = 0x40,        // [Game] CheckTables: only players with the server's tables are let in (table_checksums.h);
                                // in every network game, but not in the 1.12-compatible build, whose clients send nothing
};

// Whether the option is on in the game that runs: single player's own, on a server its own (the dedicated one's too), on
// a client the host's. Co-op's never in the other network games.
bool IsOn(E_HostOption option);
// The option counts in every network game that has options, not in co-op alone.
bool IsEveryGames(E_HostOption option);
// IsOn(SIMULATION_FIXES), for the code that asks many times a frame.
bool SimulationFixes();

// The console's: the option for this machine's sessions, before its setting; single player keeps to the setting.
void Set(E_HostOption option, bool on);
// What the console shows: a client the host's, else what this machine's session has (in co-op, for co-op's).
bool Get(E_HostOption option);
// What the sessions this machine hosts have (co-op's in co-op), whatever game it is in now: the console's before the
// settings, so not always what settings.ini says.
bool GetOwn(E_HostOption option);

// What to send for the rule's `value`; read back: the options noted for IsOn, and the rule's own value.
int WriteRule(int value, bool cooperative);
int ReadRule(int value);

}  // namespace host_options

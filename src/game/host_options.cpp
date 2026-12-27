// (Port) The host's options in a network game (game/host_options.h).
#include "game/host_options.h"

#include "game/compat_112.h"
#include "game/game_internal.h"
#include "game/improved_options.h"
#include "game/profile.h"

namespace host_options {

namespace {

// The rule's value in the original's games.
constexpr int RULE_ORIGINAL = 1;
// With options on: the mark, then their bits (the rule is read as 16 bits, signed).
constexpr int RULE_MARK = 0x4B00;
constexpr int RULE_BITS = 0xFF;

// Whether network games have the options at all (the 1.12-compatible build's have not: game/compat_112.h).
constexpr bool IN_NETWORK_GAMES = !HD2_COMPAT_112;

// Every network game's; the others are co-op's.
constexpr int EVERY_GAMES = COMPASS | SIMULATION_FIXES | CLIMB_VEHICLES | CHECK_TABLES;

int g_hosts = 0;                    // the options in the last rules read
int g_set = 0, g_setOn = 0;         // the options the console has set, and those it has set on

// This machine's settings for the sessions it hosts.
int Settings()
{
    int options = 0;
    if (improved::CoopKnifeTakedown())
        options |= KNIFE_TAKEDOWN;
    if (improved::CarryBodies())
        options |= CARRY_BODIES;
    if (improved::CoopDisguise())
        options |= DISGUISE;
    if (improved::Compass())
        options |= COMPASS;
    if (improved::SimulationFixes())
        options |= SIMULATION_FIXES;
    if (improved::ClimbVehicles())
        options |= CLIMB_VEHICLES;
    if (improved::CheckTables())
        options |= CHECK_TABLES;
    return options;
}

// This machine's options for a session: the console's before the settings.
int Own()
{
    return (Settings() & ~g_set) | g_setOn;
}

}  // namespace

bool IsOn(E_HostOption option)
{
    if (IsLocalGame())
        return option == KNIFE_TAKEDOWN ? improved::KnifeTakedown() : (Settings() & option) != 0;
    // (Without the host's options climbing is each player's own: his machine alone decides about a climb, and an original
    // one plays it as any other.)
    if (!IN_NETWORK_GAMES)
        return option == CLIMB_VEHICLES && improved::ClimbVehicles();
    if (!IsEveryGames(option) && !g_gameProfile.IsCooperativeGame())
        return false;
    return ((IsServer() ? Own() : g_hosts) & option) != 0;
}

bool IsEveryGames(E_HostOption option)
{
    return (option & EVERY_GAMES) != 0;
}

bool SimulationFixes()
{
    if (!IsLocalGame()) {
        if (!IN_NETWORK_GAMES)
            return false;
        if (!IsServer())
            return (g_hosts & SIMULATION_FIXES) != 0;
        if (g_set & SIMULATION_FIXES)
            return (g_setOn & SIMULATION_FIXES) != 0;
    }
    return improved::SimulationFixes();
}

void Set(E_HostOption option, bool on)
{
    g_set |= option;
    g_setOn = on ? g_setOn | option : g_setOn & ~option;
}

bool Get(E_HostOption option)
{
    // (Before a session the console's machine is a server too.)
    return IN_NETWORK_GAMES && ((IsServer() ? Own() : g_hosts) & option) != 0;
}

bool GetOwn(E_HostOption option)
{
    return (Own() & option) != 0;
}

int WriteRule(int value, bool cooperative)
{
    const int options = !IN_NETWORK_GAMES ? 0 : cooperative ? Own() : Own() & EVERY_GAMES;
    return options ? RULE_MARK | options : value;
}

int ReadRule(int value)
{
    const bool marked = (value & ~RULE_BITS) == RULE_MARK;
    g_hosts = marked ? value & RULE_BITS : 0;
    return marked ? RULE_ORIGINAL : value;
}

}  // namespace host_options

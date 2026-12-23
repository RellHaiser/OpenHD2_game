// (Port) The host's options in a co-op game (game/host_options.h).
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

int g_hosts = 0;                    // the options in the last rules read

// This machine's options.
int Own()
{
    int options = 0;
    if (improved::KnifeTakedown())
        options |= KNIFE_TAKEDOWN;
    if (improved::CarryBodies())
        options |= CARRY_BODIES;
    if (improved::CoopDisguise())
        options |= DISGUISE;
    return options;
}

}  // namespace

bool IsOn(E_HostOption option)
{
    if (!IsLocalGame() && (!IN_NETWORK_GAMES || !g_gameProfile.IsCooperativeGame()))
        return false;
    // (Single player is a server too.)
    return ((IsServer() ? Own() : g_hosts) & option) != 0;
}

int WriteRule(int value, bool cooperative)
{
    const int options = IN_NETWORK_GAMES && cooperative ? Own() : 0;
    return options ? RULE_MARK | options : value;
}

int ReadRule(int value)
{
    const bool marked = (value & ~RULE_BITS) == RULE_MARK;
    g_hosts = marked ? value & RULE_BITS : 0;
    return marked ? RULE_ORIGINAL : value;
}

}  // namespace host_options

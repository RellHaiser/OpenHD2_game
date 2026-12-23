// (Port) The host's options that count for every player of a co-op game. They go to the clients with the session's rules,
// in one the original sends and never reads (S_MpGameRules' +0x38, 1 in its games): a mark, and a bit for each option.
// Original clients and servers still play along. A client whose host is an original one, or has none on, has none.
//
// In the 1.12-compatible build (game/compat_112.h) network games have none: the rule goes out as the original's, and a
// host's mark counts for nothing.
#pragma once

namespace host_options {

enum E_HostOption {
    KNIFE_TAKEDOWN = 0x01,      // [Game] KnifeTakedown (game/knife_takedown.h)
    CARRY_BODIES = 0x02,        // [Game] CarryBodies (game/carry_bodies.h)
    DISGUISE = 0x04,            // [Game] CoopDisguise (game/coop_disguise.h)
};

// Whether the option is on in the game that runs: single player's own, on a co-op server its own (the dedicated one's too),
// on a co-op client the host's; never in the other network games.
bool IsOn(E_HostOption option);

// What to send for the rule's `value`; read back: the options noted for IsOn, and the rule's own value.
int WriteRule(int value, bool cooperative);
int ReadRule(int value);

}  // namespace host_options

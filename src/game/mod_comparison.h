// (Port) A server's mods (net/mod_share.h) beside the player's: which are missing, off, another version or not the server's,
// and what there is to do so that the player has the server's. It decides only; server_mods.h does it.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "common/archive_files.h"
#include "net/mod_client.h"

namespace mod_comparison {

enum E_State {
    SAME,               // the player uses it too
    TURNED_OFF,         // ... has it, but load_order.txt turns it off
    OTHER_VERSION,      // ... has another version of it
    MISSING,
    NOT_THERE,          // the player uses it, and the server has none like it
};

struct S_Line {
    E_State state = SAME;
    mod_share::S_Mod mod;               // the server's; NOT_THERE: the player's
    std::vector<size_t> own;            // the player's like it, by their places: the one that is used first
    // Something is to be done with it: fetched, turned on, or (NOT_THERE) turned off.
    bool chosen = false;

    // Something can be done with it.
    bool CanChoose() const;
    bool IsFetched() const { return chosen && (state == MISSING || state == OTHER_VERSION); }
};

struct S_Comparison {
    std::vector<S_Line> lines;          // the server's in their order, then the player's others
    bool otherOrder = false;            // the player has some of the same in another order

    bool Differs() const;
};

// `own`: the player's as FindModFiles has them, `described` the same with what they say of themselves and their checksums.
// At first everything is chosen but the player's own that the server does not have.
S_Comparison Compare(const std::vector<mod_share::S_Mod> &servers, const std::vector<S_ModFile> &own,
                     const std::vector<C_ModClient::S_Own> &described);

struct S_Plan {
    struct S_Fetched {
        mod_share::S_Mod mod;
        std::string file;               // the name it gets: no other mod's, so nothing is written over
    };
    std::vector<S_Fetched> fetch;
    // The mods' order then, the fetched ones among them: the server's first, in its order. Another version is turned off.
    std::vector<S_ModFile> order;

    uint64_t Size() const;
};
S_Plan Plan(const S_Comparison &comparison, const std::vector<S_ModFile> &own);

}  // namespace mod_comparison

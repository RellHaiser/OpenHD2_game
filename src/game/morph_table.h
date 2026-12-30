// The faces and hands of the human models: Tables\morph.sav, and OpenHD2's changes of it, morphs.toml (docs/Data_Tables.md).
// C_HumanMorph (human_morph.cpp) blends them.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Tables\morph.sav: per animation group 19 states, each with the weights of 8 channels of up
// to 8 targets and the channels it sets.
constexpr int MORPH_GROUPS = 5;
constexpr int MORPH_STATES = 19;
constexpr int MORPH_CHANNELS = 8;
constexpr int MORPH_TARGETS = 8;

struct S_MorphWeights {                                 // 0x108 bytes
    float weights[MORPH_CHANNELS][MORPH_TARGETS];       // +0x000
    int valid;                                          // +0x100 1: the state exists
    int unknown104;
};
struct S_MorphFlags {                                   // 0x20 bytes
    uint8_t unknown00[0x0C];
    bool channels[MORPH_CHANNELS];                      // +0x0C the channels the state sets
    uint8_t unknown14[0x0C];
};
static_assert(sizeof(S_MorphWeights) == 0x108 && sizeof(S_MorphFlags) == 0x20, "morph table layout");

struct S_MorphTable {
    S_MorphWeights weights[MORPH_GROUPS * MORPH_STATES];
    S_MorphFlags flags[MORPH_GROUPS * MORPH_STATES];
};

namespace morph_table {

// The table with the changes; what is wrong with the changes is added to `problems`.
void Read(S_MorphTable &table, std::vector<std::string> &problems);

}  // namespace morph_table

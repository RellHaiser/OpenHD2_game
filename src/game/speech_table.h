// The sets of sentences that the soldiers say: Tables\speech.set, and OpenHD2's changes of it, speech.toml (docs/Data_Tables.md).
// C_SpeechSets (human.h) makes the game's sets of them.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace speech_table {

struct S_Set {
    std::string name;
    bool present = false;                               // (one without: there is no such set)
    // The samples of each sentence, in the table's order: the game shuffles them as it adds them.
    std::vector<std::pair<int, std::vector<int>>> sentences;
};

// The table with the changes; what is wrong with the changes is added to `problems`.
void Read(std::vector<S_Set> &sets, std::vector<std::string> &problems);

}  // namespace speech_table

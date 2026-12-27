// The table of the first-person view's animations: Tables\FpvAnims.sav, and (Port) OpenHD2's changes of it,
// fpv_animations.toml (docs/Data_Tables.md).
#pragma once

#include <map>
#include <string>
#include <vector>

#include "game/first_person_view.h"                     // E_FpvEvent

namespace fpv_anim_table {

constexpr int VARIANTS = 4;

// What S_FpvAnim has of the table: the files, and up to which of 0 to 99 by chance each is played.
struct S_Event {
    std::string files[VARIANTS];
    int ratios[VARIANTS] = {};
};
struct S_Item {
    S_Event events[FPV_EVENT_COUNT];
};
// By item type, those that have animations.
using Items = std::map<int, S_Item>;

// Tables\FpvAnims.sav; nothing when there is none.
void ReadOriginal(Items &items);
// Takes the changes over; what is wrong with them is added to `problems`.
void Change(Items &items, std::vector<std::string> &problems);

}  // namespace fpv_anim_table

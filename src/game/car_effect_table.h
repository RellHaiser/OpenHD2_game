// The vehicles' particle effects (car_effects.h): Tables\effects_car.def, and OpenHD2's changes of it, car_effects.toml
// (docs/Data_Tables.md).
#pragma once

#include <string>
#include <vector>

struct S_CarEffectDef;

namespace car_effect_table {

// The table's effects with the changes; what is wrong with the changes is added to `problems`. False: there are none.
bool Read(std::vector<S_CarEffectDef> &effects, std::vector<std::string> &problems);

}  // namespace car_effect_table

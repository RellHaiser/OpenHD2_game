// The particle effects' definitions (particles.h): Tables\effects.def, and OpenHD2's changes of it, particles.toml
// (docs/Data_Tables.md).
#pragma once

#include <memory>
#include <string>
#include <vector>

struct S_EffectDef;

namespace particle_table {

// The table's effects with the changes, added to `effects`; what is wrong with the changes is added to `problems`.
void Read(std::vector<std::unique_ptr<S_EffectDef>> &effects, std::vector<std::string> &problems);

}  // namespace particle_table

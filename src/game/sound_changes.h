// (Port) OpenHD2's changes of the sound table (sound_table.h), sounds.toml (docs/Data_Tables.md).
#pragma once

#include <string>
#include <vector>

class C_SoundTable;

// Takes them over; what is wrong with them is added to `problems`.
void ApplySoundChanges(C_SoundTable &table, std::vector<std::string> &problems);

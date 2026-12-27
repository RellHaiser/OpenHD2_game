// (Port) The holsters of the soldiers' models as holsters.toml gives them (docs/Data_Tables.md). No engine and no files
// here: equipment_frames.cpp reads the files.
#pragma once

#include <string>
#include <vector>

#include "common/toml_file.h"

namespace equipment {

// The slots, and how many frames of a holster set one can have (S_HolsterSlot).
constexpr int HOLSTER_FRAME_SLOTS = 14, HOLSTER_SLOT_FRAMES = 4;

// A frame of a holster set.
struct S_HolsterFrame {
    int slot;                                           // whose items it shows
    std::string name;
    std::string joint;                                  // of the soldier's model
};

struct S_HolsterModel {
    std::string model;                                  // the file's name without path and extension
    std::string nation;
    std::string set;                                    // the holster set's model; empty: none
    std::vector<S_HolsterFrame> frames;                 // by slot, then by name
};

// Takes what holsters.toml does not have, and values that are not what they should be, out of a file's `layer`; each is
// said in `problems`.
void CheckHolsterLayer(toml_file::S_Value &layer, std::vector<std::string> &problems);
// The models of the files' values together (checked).
std::vector<S_HolsterModel> ReadHolsterModels(const toml_file::S_Value &values, std::vector<std::string> &problems);

}  // namespace equipment

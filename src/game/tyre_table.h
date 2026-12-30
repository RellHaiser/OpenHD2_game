// The vehicles' tyres: Tables\tyres.bin, and OpenHD2's changes of it, tyres.toml (docs/Data_Tables.md). LoadTyres (car_tables.h)
// makes the game's types of them; table_checksums.cpp compares them.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace tyre_table {

// How a tyre holds on the ground of a material (the values as the file has them).
struct S_Surface {
    int material = 0;
    float mostGrip = 0.0f;                              // kN: what it cannot pass
    float peakSlip = 0.0f;                              // degrees: its grip falls from there
    float fullSlip = 0.0f;                              // degrees: and is down to slideGrip here
    float slideGrip = 0.0f;                             // 0 to 1
    float tiltGrip = 0.0f;                              // 0 to 1: what is left of it when the wheel lies flat
    float gripAlong = 0.0f, gripAcross = 0.0f;          // for each unit of its load
    float rolling = 0.0f;                               // what it takes to roll it
    float rimMostGrip = 0.0f;                           // the same without its tyre
    float rimGripAlong = 0.0f, rimGripAcross = 0.0f;
    float rimRolling = 0.0f;
};

struct S_Type {
    std::string name;                                   // (31 characters at most)
    int id = 0;                                         // by which the vehicles' axles call it
    std::vector<S_Surface> surfaces;
};

// The table with the changes; what is wrong with the changes is added to `problems`. False: there are no types.
bool Read(std::vector<S_Type> &types, std::vector<std::string> &problems);
// Of all that the vehicles' handling goes by; 0: no types.
uint32_t Checksum(const std::vector<S_Type> &types);

}  // namespace tyre_table

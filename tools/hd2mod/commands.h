// hd2mod's commands. Each gives the program's exit code; what cannot be done ends in an S_Stop.
#pragma once

#include <string>
#include <vector>

struct S_Options {
    std::vector<std::string> words;                     // what is not an option, after the command
    std::string game, base, output, table, profile, id, name, compression;
    bool all = false, force = false;
    int codePage = 1250;
};

int NewMod(const S_Options &options);
int Convert(const S_Options &options);
int Check(const S_Options &options);
int ShowValues(const S_Options &options);
int Pack(const S_Options &options);
int ShowSchema(const S_Options &options);

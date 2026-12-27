// What the tests of the game's tables have in common: CHECK, and the files of data/tables with one of the game's folder over
// them (in the place of game/data_tables.cpp). For one source file of a program.
#pragma once

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "common/toml_file.h"
#include "game/data_tables.h"
#include "game/game_tables.h"

namespace {

using Problems = std::vector<std::string>;

int g_failed;
std::map<std::string, std::string> g_layers;            // Tables\OpenHD2\<name>.toml
Problems g_reported;

#define CHECK(condition) Check((condition), #condition, __LINE__)
bool Check(bool right, const char *what, int line)
{
    if (!right) {
        ++g_failed;
        std::printf("line %d: %s\n", line, what);
    }
    return right;
}

// The tables read again, with this file in the game's folder.
void Use(const std::string &name = "", const std::string &text = "")
{
    game_tables::Forget();
    g_layers.clear();
    g_reported.clear();
    g_layers[name] = text;
}

}  // namespace

// --- the game's files

toml_file::S_Value data_tables::Read(const char *name, CheckFunction check, Problems &problems, const S_NewEntries &)
{
    toml_file::S_Value values, over;
    std::string error;
    CHECK(toml_file::Parse(BuiltIn(name), std::string(name) + ".toml", values, error));
    check(values, problems);
    if (!CHECK(problems.empty()))
        std::printf("  %s\n", problems[0].c_str());
    CHECK(toml_file::Parse(g_layers[name], "test.toml", over, error));
    check(over, problems);
    toml_file::Merge(values, std::move(over));
    return values;
}

void data_tables::Report(const Problems &problems) { g_reported.insert(g_reported.end(), problems.begin(), problems.end()); }

// (Port) Whether two machines have the same tables, for the players of a network game: every machine computes what the
// tables say for itself (the damage of its shots, what stops a bullet, how cars hold the road), so one with other tables,
// a mod's or changed ones, plays another game than the server's. A client sends its checksums when it joins and the server
// refuses one with others than its own (C_NetGame::OnConnectRequest, host_options::CHECK_TABLES).
//
// They are of the values that count, not of the files: names, texts, models, sounds and effects may differ. They are a
// help for honest players, not a protection against others.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum E_CheckedTable {
    CHECKED_ITEMS = 0,                                  // Tables\items.sav with the items.toml files
    CHECKED_MATERIALS = 1,                              // Tables\hdmaterials.def with the materials.toml files
    CHECKED_TYRES = 2,                                  // Tables\tyres.bin with the tyres.toml files
    CHECKED_RULES = 3,                                  // the difficulty, the fire support, the soldiers and the AI (game_tables.h)
    CHECKED_TABLES
};

struct S_TableChecksums {
    uint32_t sums[CHECKED_TABLES];                      // 0: no such table
};

// This machine's, read from the files (they need not be loaded: the menus have no materials).
S_TableChecksums ReadTableChecksums();
// The tables that differ, a bit for each (1 << CHECKED_*).
int CompareTables(const S_TableChecksums &first, const S_TableChecksums &second);
// Their names, for the server's console: "items, tyres".
std::string TableNames(int tables);
// What a player refused for them is told, in the game's language: in lines, since the boxes of both menus that connect
// (main_menu.cpp, session_menu.cpp) are narrow, have room for four and do not wrap.
std::vector<std::string> OtherTablesLines(int tables);

// (Port) What the menus start with and look like, as tables: the default keys (keys.toml), the options of a new player
// (options.toml) and the styles of the texts (text_styles.toml). (data_tables.h; docs/Data_Tables.md describes the files.) They
// are read when they are first asked for, so not before the archives are open: no constructor of a global object may ask.
// Nothing of them is in a checksum.
//
// What a struct has here is empty: the built-in files have the values, and test_menu_tables compares them with the original's.
#pragma once

#include <cstdint>
#include <vector>

#include "game/text_style.h"

struct S_KeyBinding;

namespace table_schema {
struct S_Schema;
}

namespace menu_tables {

// --- keys.toml -------------------------------------------------------------------------------------
enum E_Layout {
    LAYOUT_ARROWS = 0,
    LAYOUT_WASD = 1,                                    // (the options' "layout 1")
    LAYOUTS = 2,
};
// The bindings of a new player with this layout, all still to be given to the controls (S_KeyBinding::changed).
std::vector<S_KeyBinding> KeyBindings(E_Layout layout);
// The actions that OpenHD2 has and the original does not: those whose text is one of ours (data/texts).
constexpr int FIRST_PORT_TEXT = 24000;
// Puts those that a player's saved bindings do not have yet at the end of their lists, with a key that is free. True if any.
bool AddMissingBindings(std::vector<S_KeyBinding> &bindings);
// Keys a keyboard binding of the options' lists may not take: F1 to F12, Escape, Pause.
bool IsReservedKey(uint8_t key);

// --- options.toml ----------------------------------------------------------------------------------
constexpr int DETAIL_LEVELS = 4;                        // low, medium, high, custom
struct S_DetailSwitches {
    bool shadows = false;
    bool movingPlants = false;
    bool marks = false;
    bool stains = false;
    bool grass = false;
    bool ragdolls = false;
};
struct S_StartOptions {
    int difficulty = 0;
    int detail = 0;                                     // one of the levels
    float gamma = 0.0f, sound = 0.0f, music = 0.0f, voice = 0.0f, mouse = 0.0f;
    bool invertMouse = false, voiceChat = false, crosshair = false, subtitles = false;
};
struct S_Options {
    S_StartOptions options;
    S_DetailSwitches detail[DETAIL_LEVELS];
};
const S_Options &Options();

// --- text_styles.toml ------------------------------------------------------------------------------
constexpr int MENU_STYLES = 91, SCORE_STYLES = 73, CREDIT_STYLES = 14, SERVER_STYLES = 12;
struct S_TextStyleTable {
    S_TextStyleDesc menu[MENU_STYLES] = {};             // the game's own (text_style.h); (Port) the last one is OpenHD2's
    S_TextStyleDesc scores[SCORE_STYLES] = {};          // C_InfoScreen's
    S_TextStyleDesc credits[CREDIT_STYLES] = {};        // C_VideoState's
    S_TextStyleDesc server[SERVER_STYLES] = {};         // the page about a server (main_menu.cpp)
    S_TextStyleDesc connecting = {}, session = {};      // the lines while a game is joined or started
};
const S_TextStyleTable &TextStyles();

// (The test: the tables are read again.)
void Forget();

// What the tables can have (table_schema.h), for hd2mod.
void Describe(table_schema::S_Schema &schema);

}  // namespace menu_tables

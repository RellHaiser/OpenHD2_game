// OpenHD2's tables of the keys, the options' defaults and the text styles (see menu_tables.h).
#include "game/menu_tables.h"

#include <cstddef>
#include <cstring>
#include <memory>
#include <string>

#include "game/key_bindings.h"
#include "game/table_fields.h"

namespace menu_tables {

namespace {

using namespace table_check;
using namespace table_fields;

// ---- the keys ---------------------------------------------------------------------------------------

struct S_Key {
    const char *name;
    E_BindingDevice device;
    int key;                                            // DirectInput's code; MOUSE_*
    int direction;                                      // the wheel's
};
const S_Key KEYS[] = {
    {"none", BINDING_DEVICE_NONE, 0x0, 0},
    {"escape", BINDING_DEVICE_KEYBOARD, 0x1, 0},
    {"1", BINDING_DEVICE_KEYBOARD, 0x2, 0},
    {"2", BINDING_DEVICE_KEYBOARD, 0x3, 0},
    {"3", BINDING_DEVICE_KEYBOARD, 0x4, 0},
    {"4", BINDING_DEVICE_KEYBOARD, 0x5, 0},
    {"5", BINDING_DEVICE_KEYBOARD, 0x6, 0},
    {"6", BINDING_DEVICE_KEYBOARD, 0x7, 0},
    {"7", BINDING_DEVICE_KEYBOARD, 0x8, 0},
    {"8", BINDING_DEVICE_KEYBOARD, 0x9, 0},
    {"9", BINDING_DEVICE_KEYBOARD, 0xA, 0},
    {"0", BINDING_DEVICE_KEYBOARD, 0xB, 0},
    {"minus", BINDING_DEVICE_KEYBOARD, 0xC, 0},
    {"equals", BINDING_DEVICE_KEYBOARD, 0xD, 0},
    {"backspace", BINDING_DEVICE_KEYBOARD, 0xE, 0},
    {"tab", BINDING_DEVICE_KEYBOARD, 0xF, 0},
    {"q", BINDING_DEVICE_KEYBOARD, 0x10, 0},
    {"w", BINDING_DEVICE_KEYBOARD, 0x11, 0},
    {"e", BINDING_DEVICE_KEYBOARD, 0x12, 0},
    {"r", BINDING_DEVICE_KEYBOARD, 0x13, 0},
    {"t", BINDING_DEVICE_KEYBOARD, 0x14, 0},
    {"y", BINDING_DEVICE_KEYBOARD, 0x15, 0},
    {"u", BINDING_DEVICE_KEYBOARD, 0x16, 0},
    {"i", BINDING_DEVICE_KEYBOARD, 0x17, 0},
    {"o", BINDING_DEVICE_KEYBOARD, 0x18, 0},
    {"p", BINDING_DEVICE_KEYBOARD, 0x19, 0},
    {"left_bracket", BINDING_DEVICE_KEYBOARD, 0x1A, 0},
    {"right_bracket", BINDING_DEVICE_KEYBOARD, 0x1B, 0},
    {"enter", BINDING_DEVICE_KEYBOARD, 0x1C, 0},
    {"left_ctrl", BINDING_DEVICE_KEYBOARD, 0x1D, 0},
    {"a", BINDING_DEVICE_KEYBOARD, 0x1E, 0},
    {"s", BINDING_DEVICE_KEYBOARD, 0x1F, 0},
    {"d", BINDING_DEVICE_KEYBOARD, 0x20, 0},
    {"f", BINDING_DEVICE_KEYBOARD, 0x21, 0},
    {"g", BINDING_DEVICE_KEYBOARD, 0x22, 0},
    {"h", BINDING_DEVICE_KEYBOARD, 0x23, 0},
    {"j", BINDING_DEVICE_KEYBOARD, 0x24, 0},
    {"k", BINDING_DEVICE_KEYBOARD, 0x25, 0},
    {"l", BINDING_DEVICE_KEYBOARD, 0x26, 0},
    {"semicolon", BINDING_DEVICE_KEYBOARD, 0x27, 0},
    {"apostrophe", BINDING_DEVICE_KEYBOARD, 0x28, 0},
    {"grave", BINDING_DEVICE_KEYBOARD, 0x29, 0},
    {"left_shift", BINDING_DEVICE_KEYBOARD, 0x2A, 0},
    {"backslash", BINDING_DEVICE_KEYBOARD, 0x2B, 0},
    {"z", BINDING_DEVICE_KEYBOARD, 0x2C, 0},
    {"x", BINDING_DEVICE_KEYBOARD, 0x2D, 0},
    {"c", BINDING_DEVICE_KEYBOARD, 0x2E, 0},
    {"v", BINDING_DEVICE_KEYBOARD, 0x2F, 0},
    {"b", BINDING_DEVICE_KEYBOARD, 0x30, 0},
    {"n", BINDING_DEVICE_KEYBOARD, 0x31, 0},
    {"m", BINDING_DEVICE_KEYBOARD, 0x32, 0},
    {"comma", BINDING_DEVICE_KEYBOARD, 0x33, 0},
    {"period", BINDING_DEVICE_KEYBOARD, 0x34, 0},
    {"slash", BINDING_DEVICE_KEYBOARD, 0x35, 0},
    {"right_shift", BINDING_DEVICE_KEYBOARD, 0x36, 0},
    {"num_multiply", BINDING_DEVICE_KEYBOARD, 0x37, 0},
    {"left_alt", BINDING_DEVICE_KEYBOARD, 0x38, 0},
    {"space", BINDING_DEVICE_KEYBOARD, 0x39, 0},
    {"caps_lock", BINDING_DEVICE_KEYBOARD, 0x3A, 0},
    {"f1", BINDING_DEVICE_KEYBOARD, 0x3B, 0},
    {"f2", BINDING_DEVICE_KEYBOARD, 0x3C, 0},
    {"f3", BINDING_DEVICE_KEYBOARD, 0x3D, 0},
    {"f4", BINDING_DEVICE_KEYBOARD, 0x3E, 0},
    {"f5", BINDING_DEVICE_KEYBOARD, 0x3F, 0},
    {"f6", BINDING_DEVICE_KEYBOARD, 0x40, 0},
    {"f7", BINDING_DEVICE_KEYBOARD, 0x41, 0},
    {"f8", BINDING_DEVICE_KEYBOARD, 0x42, 0},
    {"f9", BINDING_DEVICE_KEYBOARD, 0x43, 0},
    {"f10", BINDING_DEVICE_KEYBOARD, 0x44, 0},
    {"num_lock", BINDING_DEVICE_KEYBOARD, 0x45, 0},
    {"scroll_lock", BINDING_DEVICE_KEYBOARD, 0x46, 0},
    {"num_7", BINDING_DEVICE_KEYBOARD, 0x47, 0},
    {"num_8", BINDING_DEVICE_KEYBOARD, 0x48, 0},
    {"num_9", BINDING_DEVICE_KEYBOARD, 0x49, 0},
    {"num_minus", BINDING_DEVICE_KEYBOARD, 0x4A, 0},
    {"num_4", BINDING_DEVICE_KEYBOARD, 0x4B, 0},
    {"num_5", BINDING_DEVICE_KEYBOARD, 0x4C, 0},
    {"num_6", BINDING_DEVICE_KEYBOARD, 0x4D, 0},
    {"num_plus", BINDING_DEVICE_KEYBOARD, 0x4E, 0},
    {"num_1", BINDING_DEVICE_KEYBOARD, 0x4F, 0},
    {"num_2", BINDING_DEVICE_KEYBOARD, 0x50, 0},
    {"num_3", BINDING_DEVICE_KEYBOARD, 0x51, 0},
    {"num_0", BINDING_DEVICE_KEYBOARD, 0x52, 0},
    {"num_period", BINDING_DEVICE_KEYBOARD, 0x53, 0},
    {"oem_102", BINDING_DEVICE_KEYBOARD, 0x56, 0},
    {"f11", BINDING_DEVICE_KEYBOARD, 0x57, 0},
    {"f12", BINDING_DEVICE_KEYBOARD, 0x58, 0},
    {"num_enter", BINDING_DEVICE_KEYBOARD, 0x9C, 0},
    {"right_ctrl", BINDING_DEVICE_KEYBOARD, 0x9D, 0},
    {"num_divide", BINDING_DEVICE_KEYBOARD, 0xB5, 0},
    {"right_alt", BINDING_DEVICE_KEYBOARD, 0xB8, 0},
    {"pause", BINDING_DEVICE_KEYBOARD, 0xC5, 0},
    {"home", BINDING_DEVICE_KEYBOARD, 0xC7, 0},
    {"up", BINDING_DEVICE_KEYBOARD, 0xC8, 0},
    {"page_up", BINDING_DEVICE_KEYBOARD, 0xC9, 0},
    {"left", BINDING_DEVICE_KEYBOARD, 0xCB, 0},
    {"right", BINDING_DEVICE_KEYBOARD, 0xCD, 0},
    {"end", BINDING_DEVICE_KEYBOARD, 0xCF, 0},
    {"down", BINDING_DEVICE_KEYBOARD, 0xD0, 0},
    {"page_down", BINDING_DEVICE_KEYBOARD, 0xD1, 0},
    {"insert", BINDING_DEVICE_KEYBOARD, 0xD2, 0},
    {"delete", BINDING_DEVICE_KEYBOARD, 0xD3, 0},
    {"mouse_left", BINDING_DEVICE_MOUSE, 0x1, 0},
    {"mouse_right", BINDING_DEVICE_MOUSE, 0x2, 0},
    {"mouse_middle", BINDING_DEVICE_MOUSE, 0x4, 0},
    {"mouse_4", BINDING_DEVICE_MOUSE, 0x8, 0},
    {"mouse_5", BINDING_DEVICE_MOUSE, 0x10, 0},
    {"wheel_up", BINDING_DEVICE_MOUSE, 0x300, 1},
    {"wheel_down", BINDING_DEVICE_MOUSE, 0x300, 2},
};
constexpr int KEY_COUNT = static_cast<int>(sizeof(KEYS) / sizeof(KEYS[0]));

// F1 to F10, F11, F12, Escape, Pause.
const uint8_t RESERVED_KEYS[] = {0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x57, 0x58, 0x01, 0xC5};   // 0x00842570

// The bindings in their order: a player's file has them so.
struct S_KeyAction {
    const char *name;                                   // its key in the file; null: not there, the key is the one here
    int action;                                         // C_Controls'
    int mode;                                           // E_BindingMode
    int group;                                          // the options' list; -1: in none, and never unbound by another binding of the key
    int textId;
    E_BindingDevice device = BINDING_DEVICE_NONE;
    int key = 0;
    int direction = 0;
};
// (Those without a name: nothing reads 49 to 51 and 58 to 60; the others are the mouse's motion, wheel and clicks.)
const S_KeyAction ACTIONS[] = {
    {"move_forward", 0, 2, 0, 0xAF1},
    {"move_back", 1, 2, 0, 0xAF2},
    {"strafe_left", 2, 2, 0, 0xAF3},
    {"strafe_right", 3, 2, 0, 0xAF4},
    {"increase_speed", 5, 2, 0, 0xAF5},
    {"decrease_speed", 4, 2, 0, 0xAF6},
    {"lean_left", 10, 2, 0, 0xAF7},
    {"lean_right", 11, 2, 0, 0xAF8},
    {"jump", 12, 2, 0, 0xAF9},
    {"climb", 17, 2, 0, 0xAFA},
    {"crouch", 8, 2, 0, 0xAFB},
    {"lie_down", 9, 2, 0, 0xAFC},
    {"primary_fire", 6, 2, 1, 0xB05},
    {"secondary_action", 7, 2, 1, 0xB06},
    {"throw_grenade", 16, 2, 1, 0xB07},
    {"reload", 13, 2, 1, 0xB08},
    {"previous_weapon", 32, 2, 1, 0xB09},
    {"next_weapon", 33, 2, 1, 0xB0A},
    {"drop_item", 34, 2, 1, 0xB0B},
    {"fire_mode", 63, 2, 1, 24130},                     // (Port)
    {"action_button", 19, 1, 2, 0xB19},
    {"action_menu", 20, 1, 2, 0xB1A},
    {"game_info", 21, 1, 2, 0xB1B},
    {"tactical_map", 22, 1, 2, 0xB1C},
    {"player_screen", 62, 2, 2, 0xB28},
    {"interface_mode", 23, 2, 2, 0xB1D},
    {"map", 24, 1, 2, 0xB1E},
    {"inventory", 25, 1, 2, 0xB1F},
    {"pause", 31, 1, 2, 0xB20},
    {"binoculars", 15, 2, 2, 0xB21},
    {"camera", 26, 2, 2, 0xB23},
    {"console", 27, 1, 2, 0xB24},
    {"tell_everybody", 28, 1, 2, 0xB25},
    {"tell_team", 29, 1, 2, 0xB26},
    {"hand_brake", 18, 2, 2, 0xB27},
    {"headlights", 14, 2, 2, 24126},                    // (Port) (the original has a text for a key of 14, 0xB22 "LIGHT", and no such key)
    {"switch_player", 30, 1, 3, 0xB2D},
    {"select_soldier_1", 35, 1, 3, 0xB2E},
    {"select_soldier_2", 36, 1, 3, 0xB2F},
    {"select_soldier_3", 37, 1, 3, 0xB30},
    {"select_soldier_4", 38, 1, 3, 0xB31},
    {"command_all", 39, 2, 3, 0xB32},
    {"command_1", 40, 2, 3, 0xB33},
    {"command_2", 41, 2, 3, 0xB34},
    {"command_3", 42, 2, 3, 0xB35},
    {"command_4", 43, 2, 3, 0xB36},
    {"command_5", 44, 2, 3, 0xB37},
    {"command_6", 45, 2, 3, 0xB38},
    {"quick_save", 47, 1, -1, -1},
    {"quick_load", 48, 1, -1, -1},
    {"menu", 46, 1, -1, -1},
    {nullptr, 50, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0x1D, 0},
    {nullptr, 49, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0x36, 0},
    {nullptr, 51, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0x38, 0},
    {nullptr, 52, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x100, 0},
    {nullptr, 53, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x200, 0},
    {nullptr, 54, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x300, 0},
    {nullptr, 55, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x1, 0},
    {nullptr, 56, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x2, 0},
    {nullptr, 57, 1, -1, -1, BINDING_DEVICE_MOUSE, 0x4, 0},
    {nullptr, 58, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0x3B, 0},
    {nullptr, 59, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0xD2, 0},
    {nullptr, 60, 1, -1, -1, BINDING_DEVICE_KEYBOARD, 0xC9, 0},
    {"clutch", 61, 1, -1, -1},
    {"regroup", 0, 3, 4, 0x1CFC},
    {"signal_1", 1, 3, 4, 0x1CFD},
    {"signal_2", 2, 3, 4, 0x1CFE},
    {"stand", 3, 3, 4, 0x1CFF},
    {"crouch", 4, 3, 4, 0x1D00},
    {"lie", 5, 3, 4, 0x1D01},
    {"sprint", 6, 3, 4, 0x1D02},
    {"run", 7, 3, 4, 0x1D03},
    {"walk", 8, 3, 4, 0x1D04},
    {"slow", 9, 3, 4, 0x1D05},
    {"passive", 10, 3, 4, 0x1D06},
    {"defensive", 11, 3, 4, 0x1D07},
    {"aggressive", 12, 3, 4, 0x1D08},
    {"delete", 13, 3, 4, 0x1D09},
    {"delete_all", 15, 3, 4, 0x1D0A},
    {"options", 16, 3, 4, 0x1D0B},
    {"camera_sensitivity", 17, 3, 4, 0x1D0C},
    {"move_forward", 18, 3, 4, 0x1D0D},
    {"move_back", 32, 3, 4, 0x1D0E},
    {"move_left", 33, 3, 4, 0x1D0F},
    {"move_right", 34, 3, 4, 0x1D10},
    {"move_up", 39, 3, 4, 0x1D11},
    {"move_down", 40, 3, 4, 0x1D12},
    {"rotate", 41, 3, 4, 0x1D13},
    {"rotate_left", 42, 3, 4, 0x1D14},
    {"rotate_right", 43, 3, 4, 0x1D15},
    {"rotate_up", 44, 3, 4, 0x1D16},
    {"rotate_down", 45, 3, 4, 0x1D17},
    {"zoom_in", 62, 3, 4, 0x1D18},
    {"zoom_out", 63, 3, 4, 0x1D19},
};
constexpr int ACTION_COUNT = static_cast<int>(sizeof(ACTIONS) / sizeof(ACTIONS[0]));

const char *const LAYOUT_NAMES[LAYOUTS] = {"arrows", "wasd"};
const char *const PART_GAME = "game", *const PART_COMMAND_MAP = "command_map";

struct S_KeyLayouts {
    int keys[LAYOUTS][ACTION_COUNT] = {};               // places in KEYS
};

const S_KeyAction *FindAction(const std::string &part, const std::string &name)
{
    for (const S_KeyAction &action : ACTIONS) {
        if (action.name && (action.mode == BINDING_MODE_COMMAND_MAP) == (part == PART_COMMAND_MAP) && name == action.name)
            return &action;
    }
    return nullptr;
}

const S_Key *FindKey(const std::string &name)
{
    for (const S_Key &key : KEYS) {
        if (name == key.name)
            return &key;
    }
    return nullptr;
}
const S_Key *FindKey(const toml_file::S_Value &value) { return value.kind == toml_file::TEXT ? FindKey(value.text) : nullptr; }

bool IsLayout(const std::string &name) { return name == LAYOUT_NAMES[LAYOUT_ARROWS] || name == LAYOUT_NAMES[LAYOUT_WASD]; }
bool IsPart(const std::string &name) { return name == PART_GAME || name == PART_COMMAND_MAP; }

// <layout>.<part>.<action> = "<key>"
void CheckKeys(toml_file::S_Value &layer, Problems &problems)
{
    const auto checkPart = [&](const std::string &name, const std::string &part, toml_file::S_Value &table) {
        Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
            const S_KeyAction *action = FindAction(part, key);
            if (!action) {
                Say(problems, value, name + "." + key, "is not known");
                return false;
            }
            const S_Key *bound = FindKey(value);
            if (!IsRight(bound != nullptr, value, name + "." + key, "the name of a key: the built-in keys.toml has them all", problems))
                return false;
            const bool reserved = action->group != -1 && bound->device == BINDING_DEVICE_KEYBOARD && IsReservedKey(static_cast<uint8_t>(bound->key));
            return IsRight(!reserved, value, name + "." + key, "another key: F1 to F12, Escape and Pause are not for it", problems);
        });
    };
    CheckTables(layer, problems, [&](const std::string &layout, toml_file::S_Value &value) {
        if (!IsLayout(layout))
            return false;
        if (!IsTable(value, layout, problems))
            return true;
        Keep(value, [&](const std::string &part, toml_file::S_Value &table) {
            const std::string name = layout + "." + part;
            if (!IsPart(part)) {
                Say(problems, table, name, "is not known");
                return false;
            }
            if (!IsTable(table, name, problems))
                return false;
            checkPart(name, part, table);
            return true;
        });
        return true;
    });
}

void ReadKeys(S_KeyLayouts &layouts, Problems &problems)
{
    const toml_file::S_Value values = data_tables::Read("keys", &CheckKeys, problems);
    for (int layout = 0; layout < LAYOUTS; ++layout) {
        const toml_file::S_Value *table = values.Find(LAYOUT_NAMES[layout]);
        for (const char *part : {PART_GAME, PART_COMMAND_MAP}) {
            const toml_file::S_Value *entries = table ? table->Find(part) : nullptr;
            if (!entries)
                continue;
            for (const toml_file::S_Entry &entry : entries->entries)
                layouts.keys[layout][FindAction(part, entry.key) - ACTIONS] = static_cast<int>(FindKey(entry.value) - KEYS);
        }
    }
}

// ---- the options ------------------------------------------------------------------------------------

const char *const DETAIL_NAMES[DETAIL_LEVELS] = {"low", "medium", "high", "custom"};

const Fields<S_StartOptions> &OptionsFields()
{
    using T = S_StartOptions;
    static const Fields<T> fields = {
        Field("difficulty", &T::difficulty, 1.0f, 4.0f),
        Name("detail", &T::detail, {DETAIL_NAMES, DETAIL_NAMES + DETAIL_LEVELS}),
        Field("gamma", &T::gamma, 0.0f, 100.0f),
        Field("sound", &T::sound, 0.0f, 100.0f),
        Field("music", &T::music, 0.0f, 100.0f),
        Field("voice", &T::voice, 0.0f, 100.0f),
        Field("mouse", &T::mouse, 0.0f, 100.0f),
        Flag("invert_mouse", &T::invertMouse),
        Flag("voice_chat", &T::voiceChat),
        Flag("crosshair", &T::crosshair),
        Flag("subtitles", &T::subtitles),
    };
    return fields;
}

const Fields<S_DetailSwitches> &DetailFields()
{
    using T = S_DetailSwitches;
    static const Fields<T> fields = {
        Flag("shadows", &T::shadows),
        Flag("moving_plants", &T::movingPlants),
        Flag("marks", &T::marks),
        Flag("stains", &T::stains),
        Flag("grass", &T::grass),
        Flag("ragdolls", &T::ragdolls),
    };
    return fields;
}

// ---- the text styles --------------------------------------------------------------------------------

struct S_Style {
    int font = 0;
    uint32_t color = 0;
    float size = 0.0f, width = 0.0f;
    float x = -1.0f, y = -1.0f;
    float below = 0.0f, above = 0.0f;
    int align = 0, valign = 0;                          // S_TextStyleDesc's less 1
    bool joins = false, wraps = false;
    bool password = false, newLine = false, newPage = false, atX = false, raised = false;
};
struct S_Styles {
    S_Style menu[MENU_STYLES], scores[SCORE_STYLES], credits[CREDIT_STYLES], server[SERVER_STYLES];
    S_Style connecting, session;
};

const Fields<S_Style> &StyleFields()
{
    using T = S_Style;
    static const Fields<T> fields = {
        Field("font", &T::font, 1.0f, 6.0f),
        Color("color", &T::color),
        Field("size", &T::size, 0.001f, 1.0f),
        Field("width", &T::width, 0.0f, 10.0f),
        Field("x", &T::x, -1.0f, 1.0f),
        Field("y", &T::y, -1.0f, 1.0f),
        Field("below", &T::below, 0.0f, 1.0f),
        Field("above", &T::above, 0.0f, 1.0f),
        Name("align", &T::align, {"left", "middle", "right", "both"}),
        Name("valign", &T::valign, {"top", "middle", "bottom"}),
        Flag("joins", &T::joins),
        Flag("wraps", &T::wraps),
        Flag("password", &T::password),
        Flag("new_line", &T::newLine),
        Flag("new_page", &T::newPage),
        Flag("at_x", &T::atX),
        Flag("raised", &T::raised),
    };
    return fields;
}

const char *const CREDIT_NAMES[CREDIT_STYLES] = {"title", "name", "small", "el", "es", "title_cz", "name_cz", "small_cz", "columns_cz_1", "columns_cz_2",
                                                 "columns_cz_3", "columns_1", "columns_2", "columns_3"};
const char *const SERVER_NAMES[SERVER_STYLES] = {"mark", "mark_other", "name", "kills", "points", "head_name", "head_kills", "head_points", "label", "value",
                                                 "score_label", "score"};

S_TextStyleDesc DescOf(const S_Style &style)
{
    S_TextStyleDesc desc = {};
    desc.font = style.font;
    desc.color = style.color;
    desc.size = style.size;
    desc.width = style.width;
    desc.x = style.x;
    desc.y = style.y;
    desc.below = style.below;
    desc.above = style.above;
    desc.align = style.align + 1;
    desc.valign = style.valign + 1;
    desc.joins = style.joins ? 1 : 0;
    desc.wraps = style.wraps ? 1 : 0;
    desc.flags30 = (style.password ? STYLE_PASSWORD : 0) | (style.newLine ? STYLE_NEW_LINE : 0) | (style.newPage ? STYLE_NEW_PAGE : 0) |
                   (style.atX ? STYLE_AT_X : 0) | (style.raised ? STYLE_CENTRED : 0);
    return desc;
}

}  // namespace

// (See table_fields.h.)
template <class F> static void ForEach(S_Options &table, F section)
{
    section("options", table.options, OptionsFields());
    for (int i = 0; i < DETAIL_LEVELS; ++i)
        section(std::string("detail.") + DETAIL_NAMES[i], table.detail[i], DetailFields());
}

namespace {

template <class F> void ForEach(S_Styles &table, F section)
{
    const Fields<S_Style> &fields = StyleFields();
    for (int i = 0; i < MENU_STYLES; ++i)
        section("menu." + std::to_string(i), table.menu[i], fields);
    for (int i = 0; i < SCORE_STYLES; ++i)
        section("scores." + std::to_string(i), table.scores[i], fields);
    for (int i = 0; i < CREDIT_STYLES; ++i)
        section(std::string("credits.") + CREDIT_NAMES[i], table.credits[i], fields);
    for (int i = 0; i < SERVER_STYLES; ++i)
        section(std::string("server.") + SERVER_NAMES[i], table.server[i], fields);
    section("session.connecting", table.connecting, fields);
    section("session.session", table.session, fields);
}

void ReadOptions(S_Options &options, Problems &problems) { ReadFile("options", options, problems); }

void ReadTextStyles(S_TextStyleTable &table, Problems &problems)
{
    const auto styles = std::make_unique<S_Styles>();
    ReadFile("text_styles", *styles, problems);
    const auto take = [](S_TextStyleDesc *descs, const S_Style *from, int count) {
        for (int i = 0; i < count; ++i)
            descs[i] = DescOf(from[i]);
    };
    take(table.menu, styles->menu, MENU_STYLES);
    take(table.scores, styles->scores, SCORE_STYLES);
    take(table.credits, styles->credits, CREDIT_STYLES);
    take(table.server, styles->server, SERVER_STYLES);
    table.connecting = DescOf(styles->connecting);
    table.session = DescOf(styles->session);
}

using KeyTable = C_Table<S_KeyLayouts, &ReadKeys>;
using OptionTable = C_Table<S_Options, &ReadOptions>;
using StyleTable = C_Table<S_TextStyleTable, &ReadTextStyles>;

}  // namespace

bool IsReservedKey(uint8_t key) { return std::memchr(RESERVED_KEYS, key, sizeof(RESERVED_KEYS)) != nullptr; }

std::vector<S_KeyBinding> KeyBindings(E_Layout layout)
{
    const S_KeyLayouts &layouts = KeyTable::Get();
    std::vector<S_KeyBinding> bindings;
    bindings.reserve(ACTION_COUNT);
    for (int i = 0; i < ACTION_COUNT; ++i) {
        const S_KeyAction &action = ACTIONS[i];
        S_KeyBinding binding = {};
        binding.action = action.action;
        binding.mode = action.mode;
        binding.group = action.group;
        binding.textId = action.textId;
        binding.changed = true;
        const S_Key &key = KEYS[layouts.keys[layout][i]];
        binding.device = action.name ? key.device : action.device;
        binding.key = static_cast<uint16_t>(action.name ? key.key : action.key);
        binding.direction = action.name ? key.direction : action.direction;
        bindings.push_back(binding);
    }
    return bindings;
}

bool AddMissingBindings(std::vector<S_KeyBinding> &bindings)
{
    if (bindings.empty())
        return false;
    const auto taken = [&bindings](const S_KeyBinding &wanted) {
        for (const S_KeyBinding &other : bindings) {
            const bool overlap = wanted.mode == BINDING_MODE_ALL || other.mode == BINDING_MODE_ALL || wanted.mode == other.mode;
            if (overlap && other.group != -1 && other.device == wanted.device && other.key == wanted.key && other.direction == wanted.direction)
                return true;
        }
        return false;
    };
    bool added = false;
    for (S_KeyBinding binding : KeyBindings(LAYOUT_ARROWS)) {
        if (binding.textId < FIRST_PORT_TEXT)
            continue;
        size_t place = 0;                               // after the last of its list
        bool there = false;
        for (size_t i = 0; i < bindings.size(); ++i) {
            there |= bindings[i].action == binding.action && bindings[i].mode == binding.mode;
            if (bindings[i].group == binding.group)
                place = i + 1;
        }
        if (there || place == 0)
            continue;
        // Its own key, or the first free one of a few; the options ask for one if they are all taken.
        for (const char *spare : {"h", "k", "n", "u", "o"}) {
            if (binding.device == BINDING_DEVICE_NONE || !taken(binding))
                break;
            const S_Key *key = FindKey(spare);
            binding.device = key->device;
            binding.key = static_cast<uint16_t>(key->key);
            binding.direction = key->direction;
        }
        if (taken(binding)) {
            binding.device = BINDING_DEVICE_NONE;
            binding.key = 0;
            binding.direction = 0;
        }
        bindings.insert(bindings.begin() + static_cast<std::ptrdiff_t>(place), binding);
        added = true;
    }
    return added;
}

const S_Options &Options() { return OptionTable::Get(); }
const S_TextStyleTable &TextStyles() { return StyleTable::Get(); }

void Forget()
{
    KeyTable::Forget();
    OptionTable::Forget();
    StyleTable::Forget();
}

void Describe(table_schema::S_Schema &schema)
{
    table_fields::DescribeFile<S_Options>("options", schema);
    table_fields::DescribeFile<S_Styles>("text_styles", schema);
}

}  // namespace menu_tables

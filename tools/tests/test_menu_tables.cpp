// The tables of the menus (src/game/menu_tables.h): that data/tables' keys.toml, options.toml and text_styles.toml have the
// original's keys, options and styles (original_menus.inc), what a file of the game's folder changes, and what a wrong one does.
#include "game/menu_tables.h"

#include <cstdio>
#include <string>
#include <vector>

#include "game/game_tables.h"
#include "game/key_bindings.h"
#include "ls3d/rw_data.h"
#include "table_files.h"

using namespace menu_tables;

// (Only game_tables.cpp reads one, Tables\airsupport.tbl.)
int RW_DATA_CALL dtaOpen(const char *, bool) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaOpenWrite(const char *, int) { return DTA_INVALID_HANDLE; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaWrite(int, const void *, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }

namespace {

#include "original_menus.inc"

void Read(const std::string &name = "", const std::string &text = "")
{
    Forget();
    Use(name, text);
}

bool Same(const S_KeyBinding &a, const S_KeyBinding &b)
{
    return a.action == b.action && a.device == b.device && a.key == b.key && a.direction == b.direction && a.mode == b.mode && a.group == b.group &&
           a.textId == b.textId && a.changed == b.changed;
}
// (But for OpenHD2's own actions, which the original does not have.)
std::vector<S_KeyBinding> WithoutPorts(std::vector<S_KeyBinding> bindings)
{
    for (size_t i = bindings.size(); i-- > 0;) {
        if (bindings[i].textId >= FIRST_PORT_TEXT)
            bindings.erase(bindings.begin() + static_cast<std::ptrdiff_t>(i));
    }
    return bindings;
}
template <size_t N> bool Same(const std::vector<S_KeyBinding> &whole, const S_KeyBinding (&original)[N])
{
    const std::vector<S_KeyBinding> bindings = WithoutPorts(whole);
    bool same = bindings.size() == N;
    for (size_t i = 0; same && i < N; ++i)
        same = Same(bindings[i], original[i]);
    return same;
}

bool Same(const S_TextStyleDesc &a, const S_TextStyleDesc &b)
{
    return a.font == b.font && a.color == b.color && a.size == b.size && a.width == b.width && a.x == b.x && a.y == b.y && a.below == b.below &&
           a.above == b.above && a.unknown20 == b.unknown20 && a.align == b.align && a.valign == b.valign && a.joins == b.joins && a.wraps == b.wraps &&
           a.flags30 == b.flags30;
}
// (The table may have OpenHD2's own after the original's.)
template <size_t M, size_t N> bool Same(const S_TextStyleDesc (&styles)[M], const S_TextStyleDesc (&original)[N])
{
    static_assert(M >= N, "fewer than the original's");
    for (size_t i = 0; i < N; ++i) {
        if (!Same(styles[i], original[i])) {
            std::printf("  style %d\n", static_cast<int>(i));
            return false;
        }
    }
    return true;
}

bool Are(const S_DetailSwitches &detail, const bool (&switches)[6])
{
    return detail.shadows == switches[0] && detail.movingPlants == switches[1] && detail.marks == switches[2] && detail.stains == switches[3] &&
           detail.grass == switches[4] && detail.ragdolls == switches[5];
}

const S_KeyBinding *Find(const std::vector<S_KeyBinding> &bindings, int action, int mode)
{
    for (const S_KeyBinding &binding : bindings) {
        if (binding.action == action && binding.mode == mode)
            return &binding;
    }
    return nullptr;
}

void TestOriginal()
{
    CHECK(Same(KeyBindings(LAYOUT_ARROWS), DEFAULTS_ARROWS));
    CHECK(Same(KeyBindings(LAYOUT_WASD), DEFAULTS_WASD));
    // C_KeyBindings::IsReservedKey: F1 to F10, F11, F12, Escape, Pause
    int reserved = 0;
    for (int key = 0; key < 256; ++key)
        reserved += IsReservedKey(static_cast<uint8_t>(key));
    CHECK(reserved == 14 && IsReservedKey(0x3B) && IsReservedKey(0x44) && IsReservedKey(0x57) && IsReservedKey(0x58) && IsReservedKey(1) && IsReservedKey(0xC5));

    // C_PlayerOptions::SetDefaults, C_PlayerProfile::Reset
    const S_StartOptions &options = Options().options;
    CHECK(options.difficulty == 2 && options.detail == 2 && options.gamma == 50.0f && options.sound == 50.0f && options.music == 50.0f);
    CHECK(options.voice == 50.0f && options.mouse == 66.6f && !options.invertMouse && !options.voiceChat && options.crosshair && options.subtitles);
    CHECK(Are(Options().detail[0], {false, false, false, false, false, false}) && Are(Options().detail[1], {false, true, false, true, false, true}));
    CHECK(Are(Options().detail[2], {true, true, true, true, true, true}) && Are(Options().detail[3], {false, true, false, true, false, true}));

    const S_TextStyleTable &styles = TextStyles();
    CHECK(Same(styles.menu, DEFAULT_STYLES) && Same(styles.scores, STYLE_TABLE) && Same(styles.credits, CREDITS_STYLE_DESCS));
    CHECK(Same(styles.server, GAME_INFO_STYLE_DESCS) && Same(styles.connecting, CONNECT_STYLE_DESC));
    // C_SessionMenu::OnStart
    CHECK(Same(styles.session, {2, 0xFF000000, 0.035f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0, 1, 3, 0, 0, 0}));
    CHECK(g_reported.empty());
}

// The headlights' key: the default layouts have it, and a player's saved bindings from before get it.
void TestHeadlights()
{
    constexpr int HEADLIGHTS = 14, FIRE_MODE = 63, GAME = 2, KEY_L = 0x26, KEY_H = 0x23, KEY_K = 0x25;
    for (const E_Layout layout : {LAYOUT_ARROWS, LAYOUT_WASD}) {
        const std::vector<S_KeyBinding> whole = KeyBindings(layout);
        const S_KeyBinding *key = Find(whole, HEADLIGHTS, GAME);
        CHECK(key && key->device == BINDING_DEVICE_KEYBOARD && key->key == KEY_L && key->group == 2);
        const S_KeyBinding *mode = Find(whole, FIRE_MODE, GAME);
        CHECK(mode && mode->device == BINDING_DEVICE_KEYBOARD && mode->key == KEY_H && mode->group == 1);
        if (!key || !mode)
            return;
        // Neither: a profile from before both.
        std::vector<S_KeyBinding> neither = WithoutPorts(whole);
        CHECK(neither.size() + 2 == whole.size() && AddMissingBindings(neither) && neither.size() == whole.size());
        for (size_t i = 0; i < whole.size() && i < neither.size(); ++i)
            CHECK(Same(neither[i], whole[i]));
        std::vector<S_KeyBinding> before = whole;
        before.erase(before.begin() + (key - whole.data()));

        // As the defaults, in the same place; and only once.
        std::vector<S_KeyBinding> saved = before;
        CHECK(AddMissingBindings(saved) && saved.size() == whole.size());
        for (size_t i = 0; i < whole.size() && i < saved.size(); ++i)
            CHECK(Same(saved[i], whole[i]));
        CHECK(!AddMissingBindings(saved) && saved.size() == whole.size());

        // The player has something else on its key: another one, and his stays.
        saved = before;
        saved[0].device = BINDING_DEVICE_KEYBOARD;
        saved[0].key = KEY_L;
        CHECK(AddMissingBindings(saved) && saved[0].key == KEY_L);
        key = Find(saved, HEADLIGHTS, GAME);
        CHECK(key && key->device == BINDING_DEVICE_KEYBOARD && key->key == KEY_K);     // (H is the fire mode's)

        // All of them taken: none.
        saved = before;
        const uint16_t all[] = {KEY_L, KEY_H, 0x25, 0x31, 0x16, 0x18};
        for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); ++i) {
            saved[i].device = BINDING_DEVICE_KEYBOARD;
            saved[i].key = all[i];
            saved[i].direction = 0;
        }
        CHECK(AddMissingBindings(saved));
        key = Find(saved, HEADLIGHTS, GAME);
        CHECK(key && key->device == BINDING_DEVICE_NONE && key->key == 0);
    }
    std::vector<S_KeyBinding> none;
    CHECK(!AddMissingBindings(none) && none.empty());
}

// A file of the game's folder changes what it names, and nothing that the machines of a game compare.
void TestChanges()
{
    const uint32_t checksum = game_tables::Checksum();
    Read("keys", "[wasd.game]\ncrouch = \"c\"\ncamera = \"none\"\nquick_save = \"f6\"\nnext_weapon = \"wheel_up\"\n[wasd.command_map]\ncrouch = \"num_enter\"\n");
    const std::vector<S_KeyBinding> wasd = WithoutPorts(KeyBindings(LAYOUT_WASD));
    int changed = 0;
    for (size_t i = 0; i < wasd.size() && i < std::size(DEFAULTS_WASD); ++i)
        changed += !Same(wasd[i], DEFAULTS_WASD[i]);
    CHECK(changed == 5 && Same(KeyBindings(LAYOUT_ARROWS), DEFAULTS_ARROWS));
    const S_KeyBinding *crouch = Find(wasd, 8, BINDING_MODE_GAME), *camera = Find(wasd, 26, BINDING_MODE_GAME), *save = Find(wasd, 47, BINDING_MODE_ALL),
                       *next = Find(wasd, 33, BINDING_MODE_GAME), *mapCrouch = Find(wasd, 4, BINDING_MODE_COMMAND_MAP);
    CHECK(crouch && crouch->device == BINDING_DEVICE_KEYBOARD && crouch->key == 0x2E && crouch->textId == 0xAFB);
    CHECK(camera && camera->device == BINDING_DEVICE_NONE && camera->key == 0 && save && save->key == 0x40);
    CHECK(next && next->device == BINDING_DEVICE_MOUSE && next->key == MOUSE_WHEEL && next->direction == 1 && mapCrouch && mapCrouch->key == 0x9C);
    CHECK(g_reported.empty());

    Read("options", "[options]\nmouse = 40\ndetail = \"custom\"\nsubtitles = false\n[detail.custom]\ngrass = true\n");
    CHECK(Options().options.mouse == 40.0f && Options().options.detail == 3 && !Options().options.subtitles && Options().options.crosshair);
    CHECK(Are(Options().detail[3], {false, true, false, true, true, true}) && Are(Options().detail[1], {false, true, false, true, false, true}));
    CHECK(g_reported.empty());

    Read("text_styles", "[menu.8]\ncolor = 0xFFFFFF00\nsize = 0.05\n[menu]\n9 = {at_x = false}\n[scores.72]\ny = 0.9\n[credits.columns_3]\nalign = \"both\"\n"
                        "[server.mark_other]\nraised = false\n[session.session]\nvalign = \"top\"\n");
    const S_TextStyleTable &styles = TextStyles();
    CHECK(styles.menu[8].color == 0xFFFFFF00 && styles.menu[8].size == 0.05f && styles.menu[8].align == 2 && styles.menu[8].font == 3);
    CHECK(styles.menu[9].flags30 == 0 && styles.menu[9].x == 0.15f && Same(styles.menu[10], DEFAULT_STYLES[10]));
    CHECK(styles.scores[72].y == 0.9f && styles.credits[13].align == 4 && styles.server[1].flags30 == 0x18 && styles.session.valign == 1 &&
          styles.connecting.valign == 3);
    CHECK(g_reported.empty() && game_tables::Checksum() == checksum);
    Read();
}

void TestMistakes()
{
    const struct {
        const char *file, *text, *said;
    } mistakes[] = {
        {"keys", "[wasd.game]\ncrouch = \"C\"\n",
         "test.toml, line 2: wasd.game.crouch has to be the name of a key: the built-in keys.toml has them all"},
        {"keys", "[wasd.game]\ncrouch = 46\n",
         "test.toml, line 2: wasd.game.crouch has to be the name of a key: the built-in keys.toml has them all"},
        {"keys", "[wasd.game]\ncrouch = \"f5\"\n", "test.toml, line 2: wasd.game.crouch has to be another key: F1 to F12, Escape and Pause are not for it"},
        {"keys", "[wasd.game]\nregroup = \"c\"\n", "test.toml, line 2: wasd.game.regroup is not known"},
        {"keys", "[wasd.map]\n", "test.toml, line 1: wasd.map is not known"},
        {"keys", "[esdf]\n", "test.toml, line 1: esdf is not known"},
        {"keys", "wasd = 1\n", "test.toml, line 1: wasd is not a table"},
        {"options", "[options]\ndifficulty = 0\n", "test.toml, line 2: options.difficulty has to be a whole number from 1 to 4"},
        {"options", "[options]\ndetail = 2\n", "test.toml, line 2: options.detail has to be one of these: \"low\", \"medium\", \"high\", \"custom\""},
        {"options", "[detail.highest]\n", "test.toml, line 1: detail.highest is not known"},
        {"text_styles", "[menu]\n91 = {size = 0.02}\n", "test.toml, line 2: menu.91 is not known"},
        {"text_styles", "[menu.8]\ncolor = -1\n", "test.toml, line 2: menu.8.color has to be a colour, as 0xFF000000: how solid it is, red, green, blue"},
        {"text_styles", "[menu.8]\ncolor = 0x1FF000000\n", "test.toml, line 2: menu.8.color has to be a colour, as 0xFF000000: how solid it is, red, green, blue"},
        {"text_styles", "[menu.8]\nsize = 0\n", "test.toml, line 2: menu.8.size has to be a number from 0.001 to 1"},
        {"text_styles", "[menu.8]\nfont = 7\n", "test.toml, line 2: menu.8.font has to be a whole number from 1 to 6"},
        {"text_styles", "[menu.8]\nvalign = \"both\"\n", "test.toml, line 2: menu.8.valign has to be one of these: \"top\", \"middle\", \"bottom\""},
    };
    for (const auto &mistake : mistakes) {
        Read(mistake.file, mistake.text);
        const std::vector<S_KeyBinding> wasd = KeyBindings(LAYOUT_WASD);
        const S_TextStyleTable &styles = TextStyles();
        const S_StartOptions &options = Options().options;
        if (!CHECK(g_reported.size() == 1 && g_reported[0] == mistake.said))
            std::printf("  %s\n", g_reported.empty() ? "(nothing said)" : g_reported[0].c_str());
        // (What is wrong is left out.)
        CHECK(Same(wasd, DEFAULTS_WASD) && options.difficulty == 2 && options.detail == 2 && Same(styles.menu, DEFAULT_STYLES));
    }
    Read();
}

}  // namespace

int main()
{
    Read();
    TestOriginal();
    TestHeadlights();
    TestChanges();
    TestMistakes();
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

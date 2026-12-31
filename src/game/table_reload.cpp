// Reads the tables again (see table_reload.h).
#include "game/table_reload.h"

#ifndef HD2_DEDICATED   // (single player's)

#include <string>
#include <vector>

#include "common/archive_files.h"
#include "game/actors_module.h"
#include "game/camera_module.h"
#include "game/car.h"
#include "game/car_effects.h"
#include "game/car_tables.h"
#include "game/data_tables.h"
#include "game/entry_names.h"
#include "game/equipment_frames.h"
#include "game/first_person_view.h"
#include "game/game.h"
#include "game/game_texts.h"
#include "game/human.h"
#include "game/human_movement.h"
#include "game/items_module.h"
#include "game/mods.h"
#include "game/particles.h"
#include "game/pending.h"
#include "game/profile.h"
#include "game/sound_table.h"
#include "game/table_fields.h"

namespace {

enum : int {
    TEXT_TABLES_READ = 24184,
    TEXT_AFTER_NEW_START = 24185,                       // %s
    TEXT_PROBLEMS = 24186,                              // %d
};
constexpr size_t SHOWN_PROBLEMS = 3;
constexpr size_t SHOWN_ITEMS = 8;
const S_vector WHITE(255.0f, 255.0f, 255.0f), RED(255.0f, 64.0f, 64.0f);

}  // namespace

void ReloadTables()
{
    // (The mods' folders first: a table's file may be new in one.)
    ReadModFolders();
    entry_names::Forget();
    data_tables::ForgetReported();
    mods::Report(true);

    // (By number: a table that is first read meanwhile comes after these.)
    std::vector<void (*)()> &tables = table_fields::ReadTables();
    for (size_t i = 0, count = tables.size(); i < count; ++i)
        tables[i]();

    // (The items' own names go into the texts.)
    g_texts.Clear();
    LoadGameTexts(g_gameProfile.GetLanguage().c_str());
    const std::vector<int> later = g_itemsModule.ReloadItems();

    ReloadMaterialTables();
    InitCarSurfaces();
    RefreshCarEffects();
    const bool tyres = ReloadTyres();
    for (C_Actor *actor : g_actorsModule.GetActors()) {
        if (actor && actor->GetType() == ACTOR_CAR)
            static_cast<C_Car *>(actor)->UseHeadlightLook();
    }
    g_particlesModule.ReloadEffects();
    g_soundTable.Reload();
    C_HumanMorph::ReloadTables();
    C_Human::GetSpeechSets()->ReadTable();
    equipment::ReadHolsters();
    GetGame()->GetFirstPersonView()->ReloadAnimTable();
    GetGame()->GetCameraModule()->ReloadSettings();

    const auto say = [](const S_vector &color, const std::string &line) { GetGame()->PrintMessage(color, "%s", line.c_str()); };
    say(WHITE, g_texts.Get(TEXT_TABLES_READ).c_str());
    std::string restart;
    for (size_t i = 0; i < later.size() && i <= SHOWN_ITEMS; ++i)
        restart += (i ? ", " : "items ") + (i < SHOWN_ITEMS ? entry_names::KeyText("items", std::to_string(later[i])) : std::string("..."));
    if (!tyres)
        restart += restart.empty() ? "tyres" : ", tyres";
    if (!restart.empty())
        say(WHITE, C_fstr(g_texts.Get(TEXT_AFTER_NEW_START).c_str(), restart.c_str()).c_str());
    const std::vector<std::string> &problems = data_tables::Reported();
    for (size_t i = 0; i < problems.size() && i < SHOWN_PROBLEMS; ++i)
        say(RED, problems[i]);
    if (!problems.empty())
        say(RED, C_fstr(g_texts.Get(TEXT_PROBLEMS).c_str(), static_cast<int>(problems.size())).c_str());
}

#endif

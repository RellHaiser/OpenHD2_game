// The game's own readers of the tables, called one after the other (see table_reading.h). What they need of the rest of the game is at
// the end: nothing of it runs here.
#include "table_reading.h"

#include <algorithm>
#include <filesystem>
#include <memory>

#include "common/archive_files.h"
#include "game/anim_table.h"
#include "game/campaign.h"
#include "game/campaign_pack.h"
#include "game/car_effect_table.h"
#include "game/car_effects.h"
#include "game/combat_tables.h"
#include "game/fpv_anim_table.h"
#include "game/game_tables.h"
#include "game/game_texts.h"
#include "game/holster_table.h"
#include "game/item_table.h"
#include "game/loadout_presets.h"
#include "game/loadout_table.h"
#include "game/material_table.h"
#include "game/media_tables.h"
#include "game/menu_tables.h"
#include "game/mods.h"
#include "game/morph_table.h"
#include "game/mp_map_list.h"
#include "game/pending.h"
#include "game/mp_table.h"
#include "game/particle_table.h"
#include "game/particles.h"
#include "game/profile.h"
#include "game/roster_table.h"
#include "game/soldier.h"
#include "game/soldier_tables.h"
#include "game/sound_changes.h"
#include "game/sound_table.h"
#include "game/speech_table.h"
#include "game/text_table.h"
#include "game/tyre_table.h"
#include "game/vehicle_types.h"
#include "ls3d/igraph.h"
#include "game_folder.h"

namespace {

using Names = std::vector<std::string>;

class C_Listener : public data_tables::S_Listener {
public:
    explicit C_Listener(S_TablesRead &read) : m_read(read) { data_tables::g_listener = this; }
    ~C_Listener() { data_tables::g_listener = nullptr; }

    void OnFile(const std::string &, const toml_file::S_Value &changes, const toml_file::S_Value &restored) override
    {
        m_files.push_back({changes, restored});
    }
    void OnIdleMarks(const Names &marks) override
    {
        for (const std::string &mark : marks) {
            if (std::find(m_read.notes.begin(), m_read.notes.end(), mark) == m_read.notes.end())
                m_read.notes.push_back(mark);
        }
    }
    void OnTable(const std::string &table, const toml_file::S_Value &changes) override
    {
        // (Some are read more than once, the English texts with every language's.)
        const bool known = std::any_of(m_read.tables.begin(), m_read.tables.end(), [&table](const S_TableRead &one) { return one.table == table; });
        if (!known && !m_files.empty())
            m_read.tables.push_back({table, m_files, changes});
        m_files.clear();
    }
    void OnProblems(const Names &problems) override { m_read.problems.insert(m_read.problems.end(), problems.begin(), problems.end()); }

private:
    S_TablesRead &m_read;
    std::vector<S_FileRead> m_files;
};

// Those that are the port's own, or are made of one of the original's by a call.
void ReadOwnTables()
{
    anim_table::Get();
    game_tables::Difficulty(0);
    game_tables::MissionLook("");
    game_tables::FireSupport();
    game_tables::Effects();
    game_tables::Camera();
    combat_tables::Vehicles();
    combat_tables::Shots();
    combat_tables::Planes();
    combat_tables::Supplies();
    soldier_tables::Soldiers();
    soldier_tables::Ai();
    soldier_tables::Squad();
    soldier_tables::Formations();
    vehicle_types::Table();
    media_tables::Music();
    media_tables::Films();
    menu_tables::KeyBindings(menu_tables::E_Layout{});
    menu_tables::Options();
    menu_tables::TextStyles();
    mp_table::Get();
}

void ReadItems(Names &problems)
{
    std::string data;
    data_tables::ReadGameFile("Tables\\items.sav", data);
    ItemTable items = ReadItemTable(reinterpret_cast<const uint8_t *>(data.data()), data.size());
    ApplyItemLayers(items, data_tables::Read("items", CheckItemLayer, problems, {{"items"}, "record"}), problems);
    equipment::ReadHolsterModels(data_tables::Read("holsters", equipment::CheckHolsterLayer, problems), problems);
    S_MaterialTable materials;
    ReadGameMaterialTable(materials, problems);
}

void ReadRecords(Names &problems)
{
    std::vector<S_CarEffectDef> carEffects;
    car_effect_table::Read(carEffects, problems);
    fpv_anim_table::Items animations;
    fpv_anim_table::ReadOriginal(animations);
    fpv_anim_table::Change(animations, problems);
    const auto faces = std::make_unique<S_MorphTable>();
    morph_table::Read(*faces, problems);
    std::vector<std::unique_ptr<S_EffectDef>> effects;
    particle_table::Read(effects, problems);
    std::vector<speech_table::S_Set> voices;
    speech_table::Read(voices, problems);
    std::vector<tyre_table::S_Type> tyres;
    tyre_table::Read(tyres, problems);
    S_MpMapGroup maps[MP_GAME_TYPES];
    mp_map_list::ReadOriginal(maps);
    mp_map_list::Change(maps, problems);
    C_SoundTable sounds;
    sounds.Load(true);

    // (Of the kits and the soldiers it counts here how many the original has.)
    std::string file;
    std::vector<S_LoadoutPreset *> kits;
    if (data_tables::ReadGameFile("GameData\\presets.def", file))
        kits.resize(CountKits(file));
    std::generate(kits.begin(), kits.end(), [] { return new S_LoadoutPreset(); });
    loadout_table::Change(kits, problems);
    for (const S_LoadoutPreset *kit : kits)
        delete kit;
    std::vector<S_SoldierProfile *> soldiers;
    if (data_tables::ReadGameFile("Tables\\HumanStore.def", file))
        soldiers.resize(CountSoldiers(file));
    std::generate(soldiers.begin(), soldiers.end(), [] { return new S_SoldierProfile(); });
    roster_table::Change(soldiers, [](const std::string &text) { return text; }, problems);
    for (const S_SoldierProfile *soldier : soldiers)
        delete soldier;
}

// The texts of the languages that the game's folder has, as LoadGameTexts has them.
void ReadTexts(S_TablesRead &read, Names &problems)
{
    std::error_code error;
    Names languages;
    for (const fs::directory_entry &folder : fs::directory_iterator(FindInside(GameFolder(), "Text"), error)) {
        const std::string language = folder.path().filename().string();
        C_GameTexts texts;
        std::error_code none;
        for (const fs::directory_entry &file : fs::directory_iterator(folder.path(), none)) {
            const std::string name = file.path().filename().string();
            if (SameName(file.path().extension().string(), ".txt") && !SameName(name, "dialogs.txt"))
                texts.Load(("text\\" + language + "\\" + name).c_str());
        }
        if (texts.GetTexts().empty())
            continue;
        languages.push_back(language);
        for (const S_ArchiveFile &file : FindArchiveFiles(("text\\" + language + "\\").c_str(), ".txt"))
            texts.Load(file.name.c_str());
        text_table::Apply(texts, language.c_str(), false, problems);
    }
    const std::string folder = "Tables\\OpenHD2\\texts\\", type = ".toml";
    for (const S_ArchiveFile &file : FindArchiveFiles(folder.c_str(), type.c_str())) {
        const std::string language = file.name.substr(folder.size(), file.name.size() - folder.size() - type.size());
        const bool has = std::any_of(languages.begin(), languages.end(), [&language](const std::string &one) { return SameName(one, language); });
        if (!has)
            read.notes.push_back(file.name + " in " + file.archive + " was not checked: the game's folder has no texts in this language");
    }
}

}  // namespace

S_TablesRead ReadAllTables()
{
    S_TablesRead read;
    C_Listener listener(read);
    mods::Report();
    Names problems;
    const auto part = [&problems, &read](auto readPart) {
        try {
            readPart();
        } catch (const S_Stop &stop) {
            read.problems.push_back(stop.what);
        }
        data_tables::Report(problems);
        problems.clear();
    };
    part(ReadOwnTables);
    part([&] { ReadItems(problems); });
    part([&] { ReadRecords(problems); });
    part([] {
        C_Campaign campaigns;
        campaigns.LoadFiles();
    });
    part([&] { ReadTexts(read, problems); });
    return read;
}

// --- what the readers need of the rest of the game --------------------------------------------------------------------

void dbgPrintf(const char *, ...) {}
int ShowMessage(const char *, const char *, unsigned) { return 0; }

S_PlayMode g_mode;                                      // (no single mission)
S_PlayMode *g_modePointer = &g_mode;
S_PlayMode *&g_playMode = g_modePointer;
alignas(S_MultiplayerSettings) char g_noSession[sizeof(S_MultiplayerSettings)];
S_MultiplayerSettings *g_settingsPointer = reinterpret_cast<S_MultiplayerSettings *>(g_noSession);
S_MultiplayerSettings *&g_mpSettings = g_settingsPointer;
C_MpMap *S_MultiplayerSettings::GetCurrentMap() { return nullptr; }
int C_MpMap::AddObjective(const S_MpMapObjective &objective)
{
    objectives.push_back(objective);
    return static_cast<int>(objectives.size());
}
const std::vector<std::unique_ptr<S_CampaignPack>> &GetCampaignPacks()
{
    static const std::vector<std::unique_ptr<S_CampaignPack>> none;
    return none;
}

S_SoldierProfile::S_SoldierProfile() {}
S_SoldierProfile::~S_SoldierProfile() = default;
void S_SoldierProfile::UpdateNames() {}
void S_SoldierProfile::UpdateFaceTexture() {}
void S_SoldierProfile::FixNameEncoding() {}
bool S_SoldierProfile::LoadFaceImage() { return true; }

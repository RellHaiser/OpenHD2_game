// What campaigns.toml changes in the game's campaigns (src/game/campaign_table.h, campaign_changes.cpp) and in the missions' items.
//
//   test_campaign_changes                                               a made-up campaign
//   test_campaign_changes <mod's GameData> campaigns.toml <stock's>     also that this file makes the mod's campaigns of the stock ones
//                                                                       (tools/tables/convert_campaigns.py)
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "common/chunk.h"
#include "game/campaign.h"
#include "game/campaign_pack.h"
#include "game/campaign_table.h"
#include "game/game_texts.h"
#include "game/loadout_presets.h"
#include "game/pending.h"
#include "game/profile.h"
#include "game/table_records.h"
#include "original_file.h"
#include "table_files.h"

void dbgPrintf(const char *, ...) {}

// --- what campaign.cpp needs of the rest

C_GameTexts g_texts;
S_PlayMode g_mode;                                      // (no single mission)
S_PlayMode *g_modePointer = &g_mode;
S_PlayMode *&g_playMode = g_modePointer;
alignas(S_MultiplayerSettings) char g_noSession[sizeof(S_MultiplayerSettings)];
S_MultiplayerSettings *g_settingsPointer = reinterpret_cast<S_MultiplayerSettings *>(g_noSession);
S_MultiplayerSettings *&g_mpSettings = g_settingsPointer;
C_MpMap *S_MultiplayerSettings::GetCurrentMap() { return nullptr; }
const std::vector<std::unique_ptr<S_CampaignPack>> &GetCampaignPacks()
{
    static const std::vector<std::unique_ptr<S_CampaignPack>> none;
    return none;
}

namespace {

const char *const FIRST = "GameData\\Gamedata00.gdt", *const SECOND = "GameData\\Gamedata01.gdt";

std::string Text(const std::string &text) { return text + '\0'; }
std::string Video(const std::string &file, char briefing)
{
    return Chunk(0x0A, Chunk(0x0D, std::string(1, briefing)) + Chunk(0x0B, Text(file)) + Chunk(0x0C, Text("a film")));
}
std::string Screen(int kind, const std::vector<S_CampaignItem> &items = {})
{
    std::string content = Chunk(0x15, Bytes(kind)) + Chunk(0x17, std::string(1, '\1')) + Chunk(0x16, std::string(1, '\0'));
    for (const S_CampaignItem &item : items)
        content += Chunk(0x18, Bytes(item.itemId) + Bytes(item.count) + Bytes(item.ammo) + Bytes(static_cast<int>(item.ammunition)));
    return Chunk(0x14, content);
}
std::string Objective(int text, char bonus) { return Chunk(0x28, Chunk(0x29, Bytes(text)) + Chunk(0x2A, Bytes(4)) + Chunk(0x2B, std::string(1, bonus))); }
std::string Mission(int id, const std::string &folder, const std::string &steps)
{
    return Chunk(0x32, Chunk(0x33, Bytes(id)) + Chunk(0x34, std::string(1, '\0')) + Chunk(0x35, Text("picture.bmp")) + Chunk(0x36, Text(folder)) +
                           Chunk(0x37, Bytes(1) + Bytes(2) + Bytes(3) + Bytes(4)) + Objective(500, 0) + Objective(501, 1) + Chunk(5, steps));
}
std::string Operation(int id, const std::string &steps) { return Chunk(0x3C, Chunk(0x3D, Bytes(id)) + Chunk(0x3E, Text("operation")) + Chunk(5, steps)); }
std::string Campaign(const std::string &steps) { return Chunk(3, Bytes(2)) + Chunk(1, Chunk(0x47, Bytes(0)) + Chunk(5, steps)); }

const std::string PLAY = Chunk(0x1E, "");

std::string Campaigns()
{
    const std::vector<S_CampaignItem> store = {{2, 5, -1, false}, {2, 25, -1, true}, {6, 6, -1, false}, {2, 1, -1, false}};
    return Campaign(Operation(201, Video("intro.bik", 0) + Screen(2) + Mission(210, "One", Video("brief.bik", 1) + Screen(3, store) + PLAY + Screen(5)) +
                                       Mission(211, "Two", Screen(4, store) + Video("movie.bik", 0) + PLAY + Screen(5))) +
                    Operation(202, Screen(2) + Mission(212, "Three", PLAY)));
}

// All that the game goes through in a campaign, a line for each step.
std::string Walk(C_Campaign &campaigns, int campaign)
{
    std::string text;
    const auto add = [&text](const std::string &part) { text += part + " "; };
    const auto number = [&](int value) { add(std::to_string(value)); };
    campaigns.SetCurrentIndex(campaign);
    for (int operation = 0; operation < campaigns.CountOperations(campaign); ++operation)
        number(campaigns.GetOperationId(campaign, operation));
    text += "\n";
    std::map<int, std::pair<int, int>> store;
    for (int steps = 0; steps < 1000; ++steps) {
        C_CampaignNode *step = campaigns.NextStep();
        if (!step)
            return text;
        if (step->GetType() == CAMPAIGN_NODE_VIDEO) {
            const auto *video = static_cast<const C_CampaignVideo *>(step);
            add(video->IsBriefing() ? "briefing" : "film");
            add(video->GetFileName());
        } else if (step->GetType() == CAMPAIGN_NODE_SCREEN) {
            const auto *screen = static_cast<const C_CampaignScreen *>(step);
            add("screen");
            number(screen->GetKind());
            // (As the equipment screen's store: what is listed twice is added up. A mission's of kind 4 gets what is on the screens before
            // it: the campaign uses neither, and the mission on its own both.)
            for (const S_CampaignItem &item : screen->GetItems())
                (item.ammunition ? store[item.itemId].second : store[item.itemId].first) += item.count;
            if (screen->GetKind() == C_CampaignScreen::KIND_EQUIPMENT || screen->GetKind() == C_CampaignScreen::KIND_EQUIPMENT_CHANGE) {
                for (const auto &item : store)
                    add(std::to_string(item.first) + ":" + std::to_string(item.second.first) + "+" + std::to_string(item.second.second));
                store.clear();
            }
        } else {
            const C_MissionDef *mission = campaigns.GetCurrentMission();
            const int at = campaigns.GetMissionNumber(campaign);
            add("play");
            if (!CHECK(mission))
                return text;
            add(mission->GetName());
            add(campaigns.GetMissionImage(campaign, at).c_str());
            number(campaigns.GetMissionId(campaign, at));
            number(mission->GetText(0));
            number(mission->GetText(1));
            add(mission->IsTutorial() ? "tutorial" : "");
            for (int i = 0; i < mission->GetObjectiveCount(); ++i) {
                number(mission->GetObjective(i)->GetId());
                add(mission->GetObjective(i)->bonus ? "bonus" : "");
            }
        }
        text += "\n";
    }
    CHECK(!"the campaign ends");
    return text;
}

std::string Load(const std::string &changes, int campaign = 0)
{
    Use("campaigns", changes);
    C_Campaign campaigns;
    CHECK(campaigns.LoadFiles());
    return Walk(campaigns, campaign);
}

// `text` with `from` in it as `to`.
std::string With(std::string text, const std::string &from, const std::string &to)
{
    const size_t at = text.find(from);
    if (CHECK(at != std::string::npos))
        text.replace(at, from.size(), to);
    return text;
}

void TestChanges()
{
    g_originals = {{FIRST, Campaigns()}, {SECOND, Campaigns()}};
    const std::string before = Load("");
    CHECK(g_reported.empty() && before.find("screen 3 2:6+25 6:6+0 \nplay One picture.bmp 210 1 2  500  501 bonus ") != std::string::npos);

    // Names, pictures, texts, films.
    std::string after = Load("[campaigns.0.missions.0]\nfolder = 'New'\nimage = 'n.bmp'\nname_text = 7\nloading_text = 8\ntitle_text = 9\ntutorial = true\n");
    CHECK(g_reported.empty() && after == With(before, "One picture.bmp 210 1 2 ", "New n.bmp 7 8 9 tutorial"));
    after = Load("[campaigns.0.missions.0]\nbriefing = 'b.bik'\nmovie = 'm.bik'\n[campaigns.0.missions.1]\nmovie = ''\nbriefing = 'x.bik'\n");
    CHECK(after == With(With(With(With(before, "brief.bik", "b.bik"), "play One", "film m.bik \nplay One"), "film movie.bik \n", ""), "screen 4", "briefing x.bik \nscreen 4"));
    after = Load("[campaigns.0]\noutro = 'out.bik'\n[campaigns.0.operations.0]\nname_text = 5\nintro = ''\n[campaigns.0.operations.1]\nintro = 'i.bik'\n");
    CHECK(g_reported.empty() && after == With(With(before, "film intro.bik \n", ""), "201 202 \n", "5 202 \n").insert(after.find("film i.bik"), "film i.bik \n") + "film out.bik \n");

    // The objectives: a place keeps its bonus.
    after = Load("[campaigns.0.missions.0]\nobjectives = [501, 502, 500]\n");
    CHECK(after == With(before, "500  501 bonus ", "501  502 bonus 500  "));
    after = Load("[campaigns.0.missions.0]\nbonus_objectives = [0]\n");
    CHECK(after == With(before, "500  501 bonus ", "500 bonus 501  "));

    after = Load("[campaigns.0.missions.0]\nobjectives = [9]\nbonus_objectives = [0, 1]\n");
    CHECK(after == With(before, "500  501 bonus ", "9 bonus ") && g_reported.size() == 1);

    // The store.
    after = Load("[campaigns.0.missions.0.items]\n2 = 1\n6 = false\n28 = [1, 14]\n30 = [0, 5]\n");
    CHECK(g_reported.empty() && after == With(before, "screen 3 2:6+25 6:6+0 ", "screen 3 2:1+0 28:1+14 30:0+5 "));

    // The other campaign's stays, and what there is not changes nothing.
    CHECK(Load("[campaigns.0.missions.0]\nname_text = 7\n", 1) == before);
    CHECK(Load("[campaigns.0.missions.9]\nname_text = 7\n[campaigns.7.operations.0]\nname_text = 7\n") == before && g_reported.empty());
    CHECK(Load("[campaigns.0.missions.2.items]\n2 = 1\n") == before && g_reported.size() == 1);

    // Mistakes.
    CHECK(Load("[campaigns.0]\noutro = 1\nfoo = 1\n[campaigns.0.missions.0]\nfolder = 'a\\b'\nimage = 1\nname_text = 'x'\nobjectives = 5\nkits = [[1, 2]]\n"
               "tutorial = 1\n[campaigns.0.missions.0.items]\n2 = -1\n6 = [1]\nx = 1\n28 = true\n[campaigns.0.missions.0.required]\n2 = 0\n") == before);
    CHECK(g_reported.size() == 13);
}

void ReadMissionItems(S_MissionItems &items, const std::string &text)
{
    Use("campaigns", text);
    const toml_file::S_Value *campaign = game_tables::CampaignValues(0);
    for (const auto &mission : table_records::ByNumber(campaign ? campaign->Find("missions") : nullptr, 30)) {
        if (mission.first == 0)
            campaign_table::ChangeMissionItems(items, *mission.second);
    }
}

void TestMissionItems()
{
    S_MissionItems items;
    items.slots[0].a = items.slots[1].a = 5;
    items.required = {{229, 1}, {59, 2}};
    ReadMissionItems(items, "[campaigns.0.missions.0]\nkits = [[14, 80, -1]]\n[campaigns.0.missions.0.required]\n59 = 4\n229 = false\n6 = 1\n");
    CHECK(items.required == (std::vector<std::pair<int, int>>{{59, 4}, {6, 1}}) && items.slots[0].a == 14 && items.slots[0].b == 80 && items.slots[0].c == -1);
    CHECK(items.slots[1].a == -1);
}

// --- converted folders

std::map<std::string, std::string> Folder(const std::string &path)
{
    std::map<std::string, std::string> files;
    for (const char *name : {"Gamedata00.gdt", "Gamedata01.gdt"}) {
        const std::string content = WholeFile((path + "/" + name).c_str());
        if (!content.empty())
            files[std::string("GameData\\") + name] = content;
    }
    return files;
}

// miss_itm.def's records: what is required and the kits.
std::map<int, S_MissionItems> MissionItems(const std::string &file)
{
    std::map<int, S_MissionItems> records;
    const auto at = [&file](size_t place) {
        int value = 0;
        if (place + 4 <= file.size())
            std::memcpy(&value, &file[place], 4);
        return value;
    };
    size_t place = 8 + (at(0) == 1 ? 0x3Cu : 200u);
    const int count = at(place);
    place += 4;
    for (int i = 0; i < count; ++i) {
        const int there = at(place);
        place += 4;
        if (!there)
            continue;
        S_MissionItems &record = records[i];
        const int slots = at(place + 4);
        place += 8;
        for (int slot = 0; slot < slots; ++slot, place += 12) {
            if (slot < S_MissionItems::SLOTS)
                record.slots[slot] = {at(place), at(place + 4), at(place + 8)};
        }
        const int required = at(place);
        place += 4;
        for (int one = 0; one < required; ++one, place += 8)
            record.required.emplace_back(at(place), at(place + 4));
    }
    return records;
}

// Without the screens that have no store: a file cannot change where they are.
std::string WithoutSteps(const std::string &text)
{
    std::string kept;
    for (size_t at = 0; at < text.size();) {
        const size_t end = text.find('\n', at) + 1;
        const std::string line = text.substr(at, end - at);
        if (line.compare(0, 7, "screen ") != 0 || line.find(':') != std::string::npos)
            kept += line;
        at = end;
    }
    return kept;
}

void TestConverted(const std::string &mod, const char *text, const std::string &stock)
{
    const std::string changes = WholeFile(text);
    std::map<std::string, std::string> files = Folder(stock);
    const auto own = Folder(mod);
    for (const auto &file : own) {
        const int campaign = file.first == FIRST ? 0 : 1;
        // (A folder that has the second campaign alone: nothing opens after the first is missing.)
        g_originals = files;
        g_originals[file.first] = file.second;
        const std::string wanted = WithoutSteps(Load("", campaign));
        g_originals = files;
        const std::string got = WithoutSteps(Load(changes, campaign));
        if (!CHECK(wanted == got)) {
            size_t at = 0;
            while (at < wanted.size() && at < got.size() && wanted[at] == got[at])
                ++at;
            const size_t line = wanted.rfind('\n', at) + 1;
            std::printf("--- wanted\n%.900s\n--- got\n%.900s\n", &wanted[line], line < got.size() ? &got[line] : "");
        }
        std::printf("%s: %d characters of steps\n", file.first.c_str(), static_cast<int>(wanted.size()));
    }
    const std::string items = WholeFile((mod + "/miss_itm.def").c_str());
    if (items.empty())
        return;
    const auto wanted = MissionItems(items);
    const auto base = MissionItems(WholeFile((stock + "/miss_itm.def").c_str()));
    Use("campaigns", changes);
    int compared = 0;
    for (const auto &record : wanted) {
        S_MissionItems got = base.count(record.first) ? base.at(record.first) : S_MissionItems();
        const toml_file::S_Value *campaign = game_tables::CampaignValues(record.first / 30);
        for (const auto &mission : table_records::ByNumber(campaign ? campaign->Find("missions") : nullptr, 30)) {
            if (mission.first == record.first % 30)
                campaign_table::ChangeMissionItems(got, *mission.second);
        }
        std::vector<std::pair<int, int>> a = record.second.required, b = got.required;
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        if (!CHECK(a == b && std::memcmp(got.slots, record.second.slots, sizeof got.slots) == 0))
            std::printf("  record %d\n", record.first);
        ++compared;
    }
    std::printf("miss_itm.def: %d missions\n", compared);
}

}  // namespace

int main(int argc, char **argv)
{
    TestChanges();
    TestMissionItems();
    if (argc >= 4)
        TestConverted(argv[1], argv[2], argv[3]);
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

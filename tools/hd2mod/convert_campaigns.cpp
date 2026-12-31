// GameData\Gamedata00.gdt and so on, and GameData\miss_itm.def (see convert.h): the missions of the campaigns.
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <set>

#include "convert.h"

namespace {

// As campaign.cpp's.
constexpr int ROOT = 1, CHILDREN = 5, OPERATION = 0x3C, MISSION = 0x32, VIDEO = 0x0A, SCREEN = 0x14, PLAY = 0x1E;
constexpr int VIDEO_FILE = 0x0B, VIDEO_BRIEFING = 0x0D, SCREEN_KIND = 0x15, SCREEN_BACK = 0x16, SCREEN_ITEM = 0x18, SCREEN_DIARY = 0x19;
constexpr int OBJECTIVE = 0x28, OBJECTIVE_ID = 0x29, OBJECTIVE_BONUS = 0x2B;
constexpr int MISSION_ID = 0x33, MISSION_TUTORIAL = 0x34, MISSION_IMAGE = 0x35, MISSION_NAME = 0x36, MISSION_TEXTS = 0x37, OPERATION_ID = 0x3D;
constexpr int EQUIPMENT = 3, EQUIPMENT_CHANGE = 4;
// As loadout_presets.cpp's.
constexpr int RECORDS = 120, CAMPAIGN_RECORDS = 30, ITEMS = 0x8000, MOST = 100000;
constexpr size_t SLOTS = 10;

using Parts = std::vector<S_Chunk>;

int Number(const Parts &parts, int id) { return GetOr<int32_t>(FindChunk(parts, id), 0); }
bool Flag(const Parts &parts, int id) { return GetOr<char>(FindChunk(parts, id), 0) != 0; }

// What campaigns.toml cannot change of a step.
std::string StepText(const S_Chunk &step)
{
    switch (step.id) {
    case OPERATION: return "operation;";
    case MISSION: return "mission;";
    case VIDEO: return "film;";
    case PLAY: return "play;";
    case SCREEN: break;
    default: return Hex(static_cast<uint32_t>(step.id)) + ";";
    }
    Problems none;
    const Parts parts = Chunks(step.content, "", none);
    return "screen " + std::to_string(Number(parts, SCREEN_KIND)) + (Flag(parts, SCREEN_BACK) ? " back " : " ") + std::string(FindChunk(parts, SCREEN_DIARY)) + ";";
}

// The first briefing and the first other film, "" for none; what is left are the other steps, which nothing changes.
struct S_Films {
    std::string briefing = "\"\"", other = "\"\"", rest;
};
S_Films ReadFilms(const Parts &steps, const std::string &where, Problems &problems)
{
    S_Films films;
    for (const S_Chunk &step : steps) {
        const Parts parts = step.id == VIDEO ? Chunks(step.content, where, problems) : Parts();
        std::string &film = Flag(parts, VIDEO_BRIEFING) ? films.briefing : films.other;
        if (step.id == VIDEO && film == "\"\"")
            film = FileText(FindChunk(parts, VIDEO_FILE), where, problems);
        else
            films.rest += StepText(step);
    }
    return films;
}

// One listed twice is added up, as the game does.
S_Values ReadItems(const Parts &content, const std::string &where, Problems &problems)
{
    std::map<int, std::pair<int64_t, int64_t>> amounts;
    for (const S_Chunk &part : content) {
        if (part.id != SCREEN_ITEM || part.content.size() < 13)
            continue;
        const int item = Get<int32_t>(part.content), count = Get<int32_t>(part.content, 4), ammunition = Get<int32_t>(part.content, 8);
        if (item < 0 || item >= ITEMS || count < 0 || count > MOST || ammunition != -1) {
            problems.push_back(where + ": " + std::to_string(count) + " of the item " + std::to_string(item) + " with ammunition of " +
                               std::to_string(ammunition) + " cannot be: left out");
            continue;
        }
        (part.content[12] ? amounts[item].second : amounts[item].first) += count;
    }
    S_Values values;
    for (const auto &item : amounts) {
        const std::string things = std::to_string(item.second.first);
        values.Set(std::to_string(item.first), item.second.second ? ListText({things, std::to_string(item.second.second)}) : things);
    }
    return values;
}

S_Values ReadMission(Bytes data, const std::string &where, std::string &steps, Problems &problems)
{
    const Parts parts = Chunks(data, where, problems), children = Chunks(FindChunk(parts, CHILDREN), where, problems);
    const Bytes texts = FindChunk(parts, MISSION_TEXTS);
    const S_Films films = ReadFilms(children, where, problems);
    steps = films.rest;
    std::vector<std::string> objectives, bonus;
    for (const S_Chunk &part : parts) {
        if (part.id != OBJECTIVE)
            continue;
        const Parts objective = Chunks(part.content, where, problems);
        if (Flag(objective, OBJECTIVE_BONUS))
            bonus.push_back(std::to_string(objectives.size()));
        objectives.push_back(std::to_string(Number(objective, OBJECTIVE_ID)));
    }
    S_Values values;
    // (A text of -1 is none: the file has nothing to say of it.)
    const auto text = [&values](const char *key, int number) {
        if (number != -1)
            values.Set(key, std::to_string(number));
    };
    values.Set("folder", FileText(FindChunk(parts, MISSION_NAME), where, problems));
    values.Set("image", FileText(FindChunk(parts, MISSION_IMAGE), where, problems));
    text("name_text", Number(parts, MISSION_ID));
    text("loading_text", GetOr<int32_t>(texts, 0));
    text("title_text", GetOr<int32_t>(Part(texts, 4), 0));
    values.Set("tutorial", FlagText(Flag(parts, MISSION_TUTORIAL)));
    values.Set("briefing", films.briefing);
    values.Set("movie", films.other);
    values.Set("objectives", ListText(objectives));
    values.Set("bonus_objectives", ListText(bonus));

    std::vector<Parts> screens;
    for (const S_Chunk &child : children) {
        if (child.id == SCREEN)
            screens.push_back(Chunks(child.content, where, problems));
    }
    const auto equipment = std::find_if(screens.begin(), screens.end(), [](const Parts &screen) {
        return Number(screen, SCREEN_KIND) == EQUIPMENT || Number(screen, SCREEN_KIND) == EQUIPMENT_CHANGE;
    });
    if (equipment == screens.end())
        return values;
    Parts items = *equipment, other;
    for (auto screen = screens.begin(); screen != screens.end(); ++screen) {
        for (const S_Chunk &part : *screen) {
            if (screen != equipment && part.id == SCREEN_ITEM)
                other.push_back(part);
        }
    }
    // (The game takes them from any screen when the mission is played on its own, and in the campaign only from the first equipment
    // screen of an operation: beside another kind they may go there.)
    if (Number(*equipment, SCREEN_KIND) == EQUIPMENT_CHANGE)
        items.insert(items.end(), other.begin(), other.end());
    else if (!other.empty())
        problems.push_back(where + " has items on a screen that is not its first equipment screen: left out");
    values.Table("items") = ReadItems(items, where + ".items", problems);
    return values;
}

struct S_Campaign {
    S_Values values;
    std::string steps;                                  // what a file cannot change
};
S_Campaign ReadCampaign(Bytes data, const std::string &where, Problems &problems)
{
    const Parts file = Chunks(data, "the file", problems);
    const auto root = std::find_if(file.begin(), file.end(), [](const S_Chunk &chunk) { return chunk.id == ROOT; });
    if (root == file.end())
        throw S_Stop{where + ": not a campaign, or one of an older form that this does not read"};
    S_Campaign campaign;
    S_Values operations, missions;
    std::string outro = "\"\"";
    for (const S_Chunk &step : Chunks(FindChunk(Chunks(root->content, where, problems), CHILDREN), where, problems)) {
        if (step.id == VIDEO && outro == "\"\"") {
            outro = FileText(FindChunk(Chunks(step.content, where, problems), VIDEO_FILE), where, problems);
            continue;
        }
        if (step.id != OPERATION) {
            campaign.steps += StepText(step);
            continue;
        }
        const Parts parts = Chunks(step.content, where, problems);
        const std::string number = std::to_string(operations.entries.size()), place = where + ".operations." + number;
        const Parts inner = Chunks(FindChunk(parts, CHILDREN), place, problems);
        Parts others;
        std::copy_if(inner.begin(), inner.end(), std::back_inserter(others), [](const S_Chunk &one) { return one.id != MISSION; });
        const S_Films films = ReadFilms(others, place, problems);
        S_Values &operation = operations.Table(number);
        operation.Set("name_text", std::to_string(Number(parts, OPERATION_ID)));
        operation.Set("intro", films.other);
        campaign.steps += "(" + films.rest;
        for (const S_Chunk &one : inner) {
            if (one.id != MISSION)
                continue;
            const std::string mission = std::to_string(missions.entries.size());
            std::string steps;
            missions.Table(mission) = ReadMission(one.content, where + ".missions." + mission, steps, problems);
            campaign.steps += "(" + steps + ")";
        }
        campaign.steps += ")";
    }
    campaign.values.Set("outro", outro);
    campaign.values.Table("operations") = std::move(operations);
    campaign.values.Table("missions") = std::move(missions);
    return campaign;
}

// miss_itm.def: what a mission's soldiers have to take along and wear, by the campaigns' missions.
using MissionItems = std::map<int, S_Values>;
MissionItems ReadMissionItems(Bytes data, Problems &problems)
{
    size_t at = 8 + (Get<int32_t>(data) == 1 ? 0x3C : 200);
    const auto next = [&] {
        at += 4;
        return Get<int32_t>(data, at - 4);
    };
    MissionItems records;
    const int count = std::min(next(), RECORDS);
    for (int record = 0; record < count; ++record) {
        if (!next())
            continue;
        next();
        std::vector<std::string> kits;
        size_t used = 0;
        for (int left = next(); left > 0; --left) {
            const int kit[3] = {next(), next(), next()};
            if (kits.size() >= SLOTS)
                continue;
            kits.push_back(ListText({std::to_string(kit[0]), std::to_string(kit[1]), std::to_string(kit[2])}));
            if (kit[0] != -1 || kit[1] != -1 || kit[2] != -1)
                used = kits.size();
        }
        kits.resize(used);
        S_Values &values = records[record];
        S_Values &required = values.Table("required");
        for (int left = next(); left > 0; --left) {
            const int item = next(), amount = next();
            if (item < 0 || item >= ITEMS || amount < 1 || amount > MOST)
                problems.push_back("miss_itm.def, " + std::to_string(record) + ": " + std::to_string(amount) + " of the item " + std::to_string(item) +
                                   " cannot be: left out");
            else if (!required.Has(std::to_string(item)))
                required.Set(std::to_string(item), std::to_string(amount));
        }
        values.Set("kits", ListText(kits));
    }
    return records;
}

struct S_Folder {
    std::map<int, S_Campaign> campaigns;
    std::optional<MissionItems> items;
};
S_Folder ReadFolder(const Files &files, Problems &problems)
{
    S_Folder folder;
    for (const auto &file : files) {
        if (file.first == "miss_itm.def") {
            folder.items = ReadMissionItems(file.second, problems);
        } else {
            const int number = std::atoi(file.first.c_str() + 8);       // "gamedata00.gdt"
            folder.campaigns[number] = ReadCampaign(file.second, "campaigns." + std::to_string(number), problems);
        }
    }
    return folder;
}

// The missions with what miss_itm.def has for them.
void AddMissionItems(S_Values &campaign, const std::optional<MissionItems> &items, int number)
{
    if (!items)
        return;
    for (S_Entry &mission : campaign.Table("missions").entries) {
        const int place = std::atoi(mission.key.c_str());
        if (place >= CAMPAIGN_RECORDS)
            continue;
        const auto record = items->find(number * CAMPAIGN_RECORDS + place);
        S_Values none;
        none.Table("required");
        none.Set("kits", "[]");
        mission.table.Add(record == items->end() ? none : record->second);
    }
}

}  // namespace

S_Converted ConvertCampaigns(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "missions";
    Problems none;
    const S_Folder folder = ReadFolder(files, made.problems), others = base ? ReadFolder(*base, none) : S_Folder();
    S_Values gone;
    gone.Set("items", "false");
    gone.Set("required", "false");
    std::set<int> numbers;
    for (const S_Folder *one : {&folder, &others}) {
        for (const auto &campaign : one->campaigns)
            numbers.insert(campaign.first);
    }
    // (A mod with a miss_itm.def alone: the missions are the other folder's.)
    for (const int number : numbers) {
        const std::string name = std::to_string(number);
        const bool own = folder.campaigns.count(number) != 0;
        const S_Campaign &campaign = own ? folder.campaigns.at(number) : others.campaigns.at(number);
        S_Values values = campaign.values;
        AddMissionItems(values, folder.items ? folder.items : others.items, number);
        if (base) {
            const auto other = others.campaigns.find(number);
            if (other == others.campaigns.end()) {
                made.problems.push_back("campaigns." + name + ": the other folder has none, and a file cannot make one");
                continue;
            }
            S_Values old = other->second.values;
            AddMissionItems(old, others.items, number);
            if (own && campaign.steps != other->second.steps)
                made.problems.push_back("campaigns." + name + " has other steps (missions, screens, films in other places) than the other folder's: "
                                        "only its missions and operations of the same places are compared");
            for (const char *part : {"missions", "operations"}) {
                const S_Values &there = old.Table(part);
                std::vector<S_Entry> &entries = values.Table(part).entries;
                entries.erase(std::remove_if(entries.begin(), entries.end(), [&there](const S_Entry &entry) { return !there.Has(entry.key); }),
                              entries.end());
            }
            values = Difference(values, old, gone);
        }
        AddSections(made.sections, {"campaigns", name}, values);
    }
    std::set<std::string> missions;
    for (const S_Section &section : made.sections) {
        if (section.path.size() > 3 && section.path[2] == "missions")
            missions.insert(section.path[1] + "." + section.path[3]);
    }
    made.count = missions.size();
    return made;
}

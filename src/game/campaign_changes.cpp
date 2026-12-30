// (Port) The changes of the game's campaigns, campaigns.toml's (campaign_table.h), made in the trees of the .gdt files.
#include "game/campaign.h"

#ifndef HD2_DEDICATED   // no campaigns on the server

#include <algorithm>
#include <memory>

#include "game/compat_112.h"
#include "game/data_tables.h"
#include "game/game_tables.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using toml_file::S_Value;

constexpr int ENTRIES = 1000;                           // game_tables.cpp's

}  // namespace

// The videos of a step's children: the first briefing, or the first other one. (A new one comes before the first child of the type
// `before`, or last.)
void C_Campaign::ChangeVideo(C_CampaignContainer &parent, const S_Value *file, bool briefing, int before)
{
    if (!file)
        return;
    std::vector<C_CampaignNode *> &children = parent.m_children;
    const auto old = std::find_if(children.begin(), children.end(), [briefing](const C_CampaignNode *child) {
        return child->GetType() == CAMPAIGN_NODE_VIDEO && static_cast<const C_CampaignVideo *>(child)->m_briefing == briefing;
    });
    if (old != children.end()) {
        if (file->text.empty()) {
            delete *old;
            children.erase(old);
        } else {
            static_cast<C_CampaignVideo *>(*old)->m_fileName = file->text.c_str();
        }
    } else if (!file->text.empty()) {
        auto video = std::make_unique<C_CampaignVideo>();
        video->m_fileName = file->text.c_str();
        video->m_briefing = briefing;
        const auto place = std::find_if(children.begin(), children.end(),
                                        [before](const C_CampaignNode *child) { return child->GetType() == before; });
        children.insert(place, video.release());
    }
}

// The equipment screen's items: an entry is of the things or of their ammunition; what is listed twice, the menu adds up.
void C_Campaign::ChangeItems(std::vector<S_CampaignItem> &items, const S_Value &changes)
{
    for (const auto &change : table_records::ByNumber(&changes, MAX_ITEM_TYPES)) {
        const int type = change.first;
        const S_Value &value = *change.second;
        const auto isIt = [type](const S_CampaignItem &item) { return item.itemId == type; };
        items.erase(std::remove_if(items.begin(), items.end(), isIt), items.end());
        const bool both = value.kind == toml_file::ARRAY;
        const int count = value.kind == toml_file::FLAG ? 0 : static_cast<int>(both ? value.elements[0].integer : value.integer);
        const int rounds = both ? static_cast<int>(value.elements[1].integer) : 0;
        if (count > 0)
            items.push_back({type, count, -1, false});
        if (rounds > 0)
            items.push_back({type, rounds, -1, true});
    }
}

void C_Campaign::ChangeMission(C_MissionDef &mission, const S_Value &values, const std::string &name, std::vector<std::string> &problems)
{
    const auto file = [&](const char *key, C_str &to) {
        if (const S_Value *value = values.Find(key))
            to = value->text.c_str();
    };
    const auto text = [&](const char *key, int &to) {
        if (const S_Value *value = values.Find(key))
            to = static_cast<int>(value->integer);
    };
    file("folder", mission.m_name);
    file("image", mission.m_image);
    text("name_text", mission.m_id);
    text("loading_text", mission.m_texts[0]);
    text("title_text", mission.m_texts[1]);
    if (const S_Value *tutorial = values.Find("tutorial"))
        mission.m_unknown2C = tutorial->flag;
    ChangeVideo(mission, values.Find("briefing"), true, CAMPAIGN_NODE_SCREEN);
    ChangeVideo(mission, values.Find("movie"), false, CAMPAIGN_NODE_PLAY);

    // The objectives' places are the scripts' numbers of them.
    if (const S_Value *objectives = values.Find("objectives")) {
        for (size_t i = objectives->elements.size(); i < mission.m_objectives.size(); ++i)
            delete mission.m_objectives[i];
        mission.m_objectives.resize(std::min(mission.m_objectives.size(), objectives->elements.size()));
        for (size_t i = 0; i < objectives->elements.size(); ++i) {
            if (i == mission.m_objectives.size())
                mission.CreateObjective();
            mission.m_objectives[i]->m_id = static_cast<int>(objectives->elements[i].integer);
        }
    }
    if (const S_Value *bonus = values.Find("bonus_objectives")) {
        for (S_MissionObjective *objective : mission.m_objectives)
            objective->bonus = false;
        for (const S_Value &place : bonus->elements) {
            if (S_MissionObjective *objective = mission.GetObjective(static_cast<int>(place.integer)))
                objective->bonus = true;
            else
                Say(problems, *bonus, name + ".bonus_objectives", "has " + std::to_string(place.integer) + ", and the last objective is " +
                                                                      std::to_string(mission.GetObjectiveCount() - 1));
        }
    }

    if (const S_Value *items = values.Find("items")) {
        C_CampaignScreen *equipment = nullptr;
        for (C_CampaignNode *child : mission.m_children) {
            auto *screen = child->GetType() == CAMPAIGN_NODE_SCREEN ? static_cast<C_CampaignScreen *>(child) : nullptr;
            const bool isIt = screen && (screen->m_kind == C_CampaignScreen::KIND_EQUIPMENT ||
                                         screen->m_kind == C_CampaignScreen::KIND_EQUIPMENT_CHANGE);
            if (isIt && !equipment)
                equipment = screen;
        }
        if (equipment)
            ChangeItems(equipment->m_items, *items);
        else
            Say(problems, *items, name + ".items", "is of a mission without an equipment screen");
    }
}

void C_Campaign::ChangeCampaign(C_CampaignRoot &root, int campaign)
{
    const S_Value *values = game_tables::CampaignValues(campaign);
    if (!values)
        return;
    // By their places among all of the campaign, as game_tables.h's.
    std::vector<C_CampaignOperation *> operations;
    std::vector<C_MissionDef *> missions;
    for (C_CampaignNode *child : root.m_children) {
        if (child->GetType() != CAMPAIGN_NODE_OPERATION)
            continue;
        operations.push_back(static_cast<C_CampaignOperation *>(child));
        for (C_CampaignNode *mission : operations.back()->m_children) {
            if (mission->GetType() == CAMPAIGN_NODE_MISSION)
                missions.push_back(static_cast<C_MissionDef *>(mission));
        }
    }
    std::vector<std::string> problems;
    const std::string name = "campaigns." + std::to_string(campaign);
    for (const auto &change : table_records::ByNumber(values->Find("operations"), ENTRIES)) {
        const auto number = static_cast<size_t>(change.first);
        if (number >= operations.size())
            continue;
        if (const S_Value *text = change.second->Find("name_text"))
            operations[number]->m_id = static_cast<int>(text->integer);
        // (Before all: its first screen follows it.)
        ChangeVideo(*operations[number], change.second->Find("intro"), false, CAMPAIGN_NODE_SCREEN);
    }
    for (const auto &change : table_records::ByNumber(values->Find("missions"), ENTRIES)) {
        const auto number = static_cast<size_t>(change.first);
        if (number < missions.size())
            ChangeMission(*missions[number], *change.second, name + ".missions." + std::to_string(number), problems);
    }
    ChangeVideo(root, values->Find("outro"), false, CAMPAIGN_NODE_END);
    data_tables::Report(problems);
}

#endif

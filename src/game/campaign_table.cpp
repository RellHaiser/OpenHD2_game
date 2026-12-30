// The changes of the game's campaigns: their checks and the missions' items (see campaign_table.h).
#include "game/campaign_table.h"

#include <algorithm>

#include "game/compat_112.h"
#include "game/loadout_presets.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using table_fields::E_Other;
using table_fields::OtherCheck;
using toml_file::S_Value;

constexpr size_t LONGEST_FILE = 63;
constexpr int OBJECTIVES = 100;
constexpr float LAST_TEXT = 9.0e8f, LAST_ITEM = MAX_ITEM_TYPES - 1.0f, MOST = 100000.0f;

bool IsWholeIn(const S_Value &value, float smallest, float largest)
{
    return value.kind == toml_file::INTEGER && IsNumberIn(value, smallest, largest);
}

bool IsListOf(const S_Value &value, size_t most, const std::function<bool(const S_Value &)> &isRight)
{
    return value.kind == toml_file::ARRAY && value.elements.size() <= most &&
           std::all_of(value.elements.begin(), value.elements.end(), isRight);
}

bool IsText(const S_Value &value) { return IsWholeIn(value, 0.0f, LAST_TEXT); }

// The entries of a table by items' numbers.
E_Other CheckItems(S_Value &items, const std::string &name, const std::string &wanted, Problems &problems,
                   const std::function<bool(const S_Value &)> &isRight)
{
    if (!IsTable(items, name, problems))
        return table_fields::OTHER_WRONG;
    Keep(items, [&](const std::string &key, S_Value &value) {
        const std::string item = name + "." + key;
        if (EntryNumber(key, MAX_ITEM_TYPES) < 0) {
            Say(problems, value, item, "is not an item: 0 to " + std::to_string(MAX_ITEM_TYPES - 1));
            return false;
        }
        return IsRight((value.kind == toml_file::FLAG && !value.flag) || isRight(value), value, item, wanted, problems);
    });
    return table_fields::OTHER_RIGHT;
}

E_Other Other(bool right, const S_Value &value, const std::string &name, const std::string &wanted, Problems &problems)
{
    return IsRight(right, value, name, wanted, problems) ? table_fields::OTHER_RIGHT : table_fields::OTHER_WRONG;
}

E_Other CheckFile(const S_Value &value, const std::string &name, Problems &problems)
{
    return Other(IsName(value, LONGEST_FILE), value, name, "a file's name, \"\" for none", problems);
}

E_Other CheckText(const S_Value &value, const std::string &name, Problems &problems)
{
    return Other(IsText(value), value, name, "a text's number", problems);
}

}  // namespace

OtherCheck campaign_table::MissionCheck(Problems &problems)
{
    return [&problems](const std::string &key, S_Value &value, const std::string &name) {
        if (key == "folder")
            return Other(IsName(value, LONGEST_FILE) && !value.text.empty() && value.text.find_first_of("\\/:") == std::string::npos, value, name,
                         "the name of a folder of Missions", problems);
        if (key == "image" || key == "briefing" || key == "movie")
            return CheckFile(value, name, problems);
        if (key == "name_text" || key == "title_text" || key == "loading_text")
            return CheckText(value, name, problems);
        if (key == "tutorial")
            return Other(value.kind == toml_file::FLAG, value, name, "true or false", problems);
        if (key == "objectives")
            return Other(IsListOf(value, OBJECTIVES, &IsText), value, name, "a list of texts' numbers, as [15500, 15501]", problems);
        if (key == "bonus_objectives") {
            return Other(IsListOf(value, OBJECTIVES, [](const S_Value &one) { return IsWholeIn(one, 0.0f, OBJECTIVES - 1.0f); }), value, name,
                         "a list of places in objectives, as [2], the first is 0", problems);
        }
        if (key == "items") {
            return CheckItems(value, name, "how many there are, as 5, or that and how much ammunition, as [5, 25], or false", problems,
                              [](const S_Value &item) {
                                  return IsWholeIn(item, 0.0f, MOST) ||
                                         (item.elements.size() == 2 && IsListOf(item, 2, [](const S_Value &one) { return IsWholeIn(one, 0.0f, MOST); }));
                              });
        }
        if (key == "required") {
            return CheckItems(value, name, "how many the squad has to take along, or false", problems,
                              [](const S_Value &item) { return IsWholeIn(item, 1.0f, MOST); });
        }
        if (key == "kits") {
            const bool right = IsListOf(value, S_MissionItems::SLOTS, [](const S_Value &kit) {
                return kit.elements.size() == 3 && IsListOf(kit, 3, [](const S_Value &one) { return IsWholeIn(one, -1.0f, LAST_ITEM); });
            });
            return Other(right, value, name, "at most " + std::to_string(S_MissionItems::SLOTS) +
                         " times a kit's number, a head gear's and a uniform's, -1 for none, as [[32, 227, 123]]", problems);
        }
        return table_fields::OTHER_UNKNOWN;
    };
}

OtherCheck campaign_table::OperationCheck(Problems &problems)
{
    return [&problems](const std::string &key, S_Value &value, const std::string &name) {
        if (key == "name_text")
            return CheckText(value, name, problems);
        if (key == "intro")
            return CheckFile(value, name, problems);
        return table_fields::OTHER_UNKNOWN;
    };
}

bool campaign_table::CheckOutro(const S_Value &value, const std::string &name, Problems &problems)
{
    return CheckFile(value, name, problems) == table_fields::OTHER_RIGHT;
}

void campaign_table::ChangeMissionItems(S_MissionItems &items, const S_Value &mission)
{
    for (const auto &change : table_records::ByNumber(mission.Find("required"), MAX_ITEM_TYPES)) {
        const int type = change.first;
        const auto isIt = [type](const std::pair<int, int> &item) { return item.first == type; };
        const auto place = std::find_if(items.required.begin(), items.required.end(), isIt);
        if (change.second->kind == toml_file::FLAG)
            items.required.erase(std::remove_if(items.required.begin(), items.required.end(), isIt), items.required.end());
        else if (place != items.required.end())
            place->second = static_cast<int>(change.second->integer);
        else
            items.required.emplace_back(type, static_cast<int>(change.second->integer));
    }
    if (const S_Value *kits = mission.Find("kits")) {
        for (size_t i = 0; i < S_MissionItems::SLOTS; ++i) {
            S_MissionItems::S_Slot &slot = items.slots[i];
            slot = S_MissionItems::S_Slot();
            if (i < kits->elements.size()) {
                const auto number = [&](size_t which) { return static_cast<int>(kits->elements[i].elements[which].integer); };
                slot.a = number(0);
                slot.b = number(1);
                slot.c = number(2);
            }
        }
    }
}

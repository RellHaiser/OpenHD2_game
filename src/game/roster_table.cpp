// The changes of the soldiers' roster (see roster_table.h).
#include "game/roster_table.h"

#include <algorithm>

#include "common/toml_file.h"
#include "game/soldier.h"
#include "game/table_fields.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Value;

constexpr int MAX_SOLDIERS = 1000, RANKS = 8, MEDALS = 12;
constexpr size_t LONGEST_NAME = 63;
constexpr float MANY = 1000000.0f;

// The names of S_SoldierProfile::stats (E_HumanStat), and the most they can be.
struct S_Stat {
    const char *key;
    int stat;
    float most;
};
const S_Stat STATS[] = {
    {"health", STAT_HEALTH, 100000.0f}, {"strength", STAT_STRENGTH, 1000.0f}, {"endurance", STAT_ENDURANCE, 100.0f},
    {"morale", STAT_MORALE, 100.0f},    {"shooting", STAT_SHOOTING, 100.0f},  {"skill_5", STAT_UNKNOWN5, 100.0f},
    {"stealth", STAT_STEALTH, 100.0f},  {"first_aid", STAT_FIRST_AID, 100.0f}, {"lockpicking", STAT_LOCKPICK, 100.0f},
};

const Fields<S_SoldierProfile> &SoldierFields()
{
    using T = S_SoldierProfile;
    static const Fields<T> fields = {
        Field("rank", &T::unknown24, 0.0f, RANKS - 1.0f),
        Field("experience", &T::unknown38, 0.0f, MANY),
        Field("missions", &T::unknown3C, 0.0f, MANY),
        Field("campaign_missions", &T::unknown40, 0.0f, MANY),
        Field("text", &T::unknown44, -1.0f, 9.0e8f),
    };
    return fields;
}

void CheckSoldiers(S_Value &layer, Problems &problems)
{
    const OtherCheck other = [&](const std::string &key, S_Value &value, const std::string &name) {
        bool right = false;
        const bool isText = value.kind == toml_file::TEXT && value.text.size() <= LONGEST_NAME;
        const auto stat = std::find_if(std::begin(STATS), std::end(STATS), [&key](const S_Stat &one) { return key == one.key; });
        if (key == "first_name" || key == "last_name" || key == "nickname") {
            right = IsRight(isText, value, name, "a short text", problems);
        } else if (key == "face") {
            right = IsRight(IsName(value, LONGEST_NAME) && !value.text.empty(), value, name, "a picture's file name", problems);
        } else if (key == "like") {
            right = table_records::IsLike(value, name, MAX_SOLDIERS, problems);
        } else if (key == "medals") {
            right = IsRight(value.kind == toml_file::ARRAY && std::all_of(value.elements.begin(), value.elements.end(), [](const S_Value &one) {
                return one.kind == toml_file::INTEGER && one.integer >= 0 && one.integer < MEDALS;
            }), value, name, "numbers of medals, as [2, 5], from 0 to " + std::to_string(MEDALS - 1), problems);
        } else if (stat != std::end(STATS)) {
            right = IsRight(IsNumberIn(value, 0.0f, stat->most), value, name, "a number from 0 to " + NumberText(stat->most), problems);
        } else {
            return OTHER_UNKNOWN;
        }
        return right ? OTHER_RIGHT : OTHER_WRONG;
    };
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "soldiers")
            CheckNumbered(table, key, 0, MAX_SOLDIERS, SoldierFields(), problems, other);
        return key == "soldiers";
    });
}

// All that the file can say of one.
void Copy(S_SoldierProfile &to, const S_SoldierProfile &from)
{
    to.firstName = from.firstName;
    to.lastName = from.lastName;
    to.nickname = from.nickname;
    to.faceFile = from.faceFile;
    to.unknown28 = from.unknown28;
    std::copy(std::begin(from.stats), std::end(from.stats), to.stats);
    CopyFields(to, from, SoldierFields());
}

}  // namespace

bool roster_table::Change(std::vector<S_SoldierProfile *> &soldiers, const std::function<std::string(const std::string &)> &toGame,
                          std::vector<std::string> &problems)
{
    const S_Value values = data_tables::Read("roster", &CheckSoldiers, problems, {{"soldiers"}, "last_name"});
    const S_Value *table = values.Find("soldiers");
    if (!table || table->entries.empty())
        return false;
    const int original = static_cast<int>(soldiers.size());
    const auto at = [&](int number) -> S_SoldierProfile & { return *soldiers[static_cast<size_t>(number)]; };
    table_records::S_Records records;
    records.what = "soldier";
    records.key = "last_name";
    records.has = [=](int number) { return number < original; };
    records.add = [&](int number) {
        while (soldiers.size() <= static_cast<size_t>(number))
            soldiers.push_back(new S_SoldierProfile());
    };
    // (No names: another last name is a soldier renamed, not another one.)
    records.copy = [&](int from, int to) { Copy(at(to), at(from)); };
    records.change = [&](int number, const S_Value &value) {
        S_SoldierProfile &soldier = at(number);
        const auto text = [&](const char *key, C_str &to) {
            if (const S_Value *given = value.Find(key))
                to = toGame(given->text).c_str();
        };
        text("first_name", soldier.firstName);
        text("last_name", soldier.lastName);
        text("nickname", soldier.nickname);
        text("face", soldier.faceFile);
        if (const S_Value *medals = value.Find("medals")) {
            soldier.unknown28.clear();
            for (const S_Value &medal : medals->elements)
                soldier.unknown28.push_back(static_cast<int>(medal.integer));
        }
        for (const S_Stat &stat : STATS) {
            if (const S_Value *given = value.Find(stat.key))
                soldier.stats[stat.stat] = static_cast<float>(given->number);
        }
        Apply(soldier, &value, SoldierFields());
        soldier.UpdateNames();
        soldier.UpdateFaceTexture();
        soldier.FixNameEncoding();
        soldier.LoadFaceImage();
    };
    table_records::Change(records, table, "soldiers", MAX_SOLDIERS, problems);
    return true;
}

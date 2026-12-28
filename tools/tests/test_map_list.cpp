// The map list of network games (game/mp_map_list.cpp): the original's file, the changes over it, and what is wrong in them.
//
//   test_map_list                                         its own checks (ctest)
//   test_map_list mpmaplist.txt maps.toml [stock.txt]     also that this file, over nothing or the stock list, makes all of that
//                                                         mpmaplist.txt (tools/tables/convert_maps.py)
#include "game/mp_map_list.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "original_file.h"
#include "table_files.h"

void game_tables::Forget() {}

int C_MpMap::AddObjective(const S_MpMapObjective &objective)
{
    objectives.push_back(objective);
    return static_cast<int>(objectives.size());
}

namespace {

enum { DEATHMATCH, OCCUPATION, OBJECTIVES, COOPERATIVE };

const char *const LIST = R"(<MAP_LIST>
  <GAMESTYLE type="deathmatch">
    <MAP name="Hill" dir="Hill_mp">
      <ALLOWEDITEMS version="0.1">
        <ITEM item_id="0" item_num="1" ammo_num="10"/><ITEM item_id="4" item_num="1" ammo_num="20"/><ITEM item_id="61" item_num="5"/>
      </ALLOWEDITEMS>
      <ALLOWEDPRESETS>"Allied gunner" "Axis gunner"</ALLOWEDPRESETS>
    </MAP>
    <MAP name="Harbour" dir="Harbour_mp">
      <ALLOWEDITEMS version="0.1"><ITEM item_id="4" item_num="1" ammo_num="5"/></ALLOWEDITEMS>
    </MAP>
  </GAMESTYLE>
  <GAMESTYLE type="teamplay">
    <MAP name="Hill" dir="Hill_zone" mode="FRONTLINE">
      <AIRCRAFTATACK allied="0" axis="1"/><BALANCED allied="60" axis="40"/>
      <ALLOWEDITEMS version="0.1"><ITEM item_id="1" item_num="1" ammo_num="10"/></ALLOWEDITEMS>
    </MAP>
  </GAMESTYLE>
  <GAMESTYLE type="hd2multiplayer">
    <MAP name="Bridge" dir="Bridge_obj">
      <OBJECTIVE type="VIP" side="AXIS" allied_text="8001" axis_text="8002" value="07" vip_uniform_id="128"/>
      <OBJECTIVE allied_text="8003" axis_text="8004" value="3"/>
    </MAP>
  </GAMESTYLE>
  <GAMESTYLE type="cooperative">
    <MAP name="Coast" dir="Co_Coast" desc="17820"></MAP>
  </GAMESTYLE>
</MAP_LIST>)";

struct S_List {
    S_List() = default;
    S_List(const S_List &) = delete;
    S_List &operator=(const S_List &) = delete;
    ~S_List()
    {
        for (S_MpMapGroup &group : maps) {
            for (C_MpMap *map : group.maps)
                delete map;
        }
    }
    const C_MpMap *Find(int type, const std::string &name) const
    {
        for (const C_MpMap *map : maps[type].maps) {
            if (name == map->GetName())
                return map;
        }
        return nullptr;
    }
    S_MpMapGroup maps[MP_GAME_TYPES];
    Problems problems;
};

// The list `original` with the changes `text`.
void Load(S_List &list, const std::string &text, const std::string &original = LIST)
{
    g_original = original;
    Use("maps", text);
    CHECK(mp_map_list::ReadOriginal(list.maps));
    mp_map_list::Change(list.maps, list.problems);
}

// "0:1/10 61:5/-1"
std::string ItemsText(const std::vector<S_MpMapItem> &items)
{
    std::string text;
    for (const S_MpMapItem &item : items)
        text += (text.empty() ? "" : " ") + std::to_string(item.itemId) + ":" + std::to_string(item.count) + "/" + std::to_string(item.ammo);
    return text;
}
std::string ItemsText(const C_MpMap *map) { return map ? ItemsText(map->items) : "no map"; }

std::string NamesText(const S_MpMapGroup &group)
{
    std::string text;
    for (const C_MpMap *map : group.maps)
        text += (text.empty() ? "" : ", ") + std::string(map->GetName());
    return text;
}

bool SameObjectives(const C_MpMap &a, const C_MpMap &b)
{
    return a.objectives.size() == b.objectives.size() &&
           std::equal(a.objectives.begin(), a.objectives.end(), b.objectives.begin(), [](const S_MpMapObjective &x, const S_MpMapObjective &y) {
               return x.axisText == y.axisText && x.alliedText == y.alliedText && x.points == y.points && x.type == y.type &&
                      x.team == y.team && x.vipUniform == y.vipUniform;
           });
}

std::vector<S_MpMapItem> SortedItems(const C_MpMap &map)
{
    std::vector<S_MpMapItem> items = map.items;
    std::stable_sort(items.begin(), items.end(), [](const S_MpMapItem &x, const S_MpMapItem &y) { return x.itemId < y.itemId; });
    return items;
}

// All but the name and the items' order.
bool SameMap(const C_MpMap &a, const C_MpMap &b)
{
    return std::strcmp(a.GetDirectory(), b.GetDirectory()) == 0 && a.aircraftAxis == b.aircraftAxis &&
           a.aircraftAllied == b.aircraftAllied && a.balancedAxis == b.balancedAxis && a.balancedAllied == b.balancedAllied &&
           a.frontline == b.frontline && a.description == b.description && SameObjectives(a, b) &&
           std::strcmp(a.GetPresets(), b.GetPresets()) == 0 && ItemsText(SortedItems(a)) == ItemsText(SortedItems(b));
}

bool Says(const S_List &list, const std::string &what)
{
    const bool said = std::any_of(list.problems.begin(), list.problems.end(),
                                  [&what](const std::string &problem) { return problem.find(what) != std::string::npos; });
    if (!said) {
        std::printf("not said: %s\n", what.c_str());
        for (const std::string &problem : list.problems)
            std::printf("  %s\n", problem.c_str());
    }
    return said;
}

void TestOriginal()
{
    S_List list;
    Load(list, "");
    CHECK(list.problems.empty());
    CHECK(NamesText(list.maps[DEATHMATCH]) == "Hill, Harbour");
    CHECK(ItemsText(list.Find(DEATHMATCH, "Hill")) == "0:1/10 4:1/20 61:5/-1");
    CHECK(std::string(list.Find(DEATHMATCH, "Hill")->GetPresets()) == "\"Allied gunner\" \"Axis gunner\"");
    const C_MpMap *zone = list.Find(OCCUPATION, "Hill");
    CHECK(zone && zone->frontline == 1 && zone->aircraftAllied == 0 && zone->aircraftAxis == 1 && zone->balancedAllied == 60);
    const C_MpMap *bridge = list.Find(OBJECTIVES, "Bridge");
    CHECK(bridge && bridge->objectives.size() == 2 && bridge->objectives[0].type == 1 && bridge->objectives[0].team == 0 &&
          bridge->objectives[0].points == 7 && bridge->objectives[1].team == 1 && bridge->objectives[1].vipUniform == -1);
    CHECK(list.Find(COOPERATIVE, "Coast")->description == 17820);

    // Neither file.
    S_List none;
    g_original.clear();
    CHECK(!mp_map_list::ReadOriginal(none.maps));
}

void TestNewMaps()
{
    S_List list;
    Load(list, R"(
[deathmatch."My Village"]
directory = "Village_mp"
like = "Hill"
[deathmatch."My Village".items]
600 = [1, 20]
61 = false
4 = 2
[deathmatch.Another]
directory = "Another_mp"
like = "occupation.Hill"
[objectives.Another]
directory = "Another_obj"
objectives = [{allied_text = 9001, axis_text = 9002, points = 4, side = "axis"},
              {vip_uniform = 130, side = "none"}, {}]
presets = ["Allied sniper"]
)");
    CHECK(list.problems.empty());
    // (In the file's order, after the maps that are there.)
    CHECK(NamesText(list.maps[DEATHMATCH]) == "Hill, Harbour, My Village, Another");
    const C_MpMap *village = list.Find(DEATHMATCH, "My Village");
    CHECK(village && std::string(village->GetDirectory()) == "Village_mp");
    CHECK(ItemsText(village) == "0:1/10 4:2/-1 600:1/20");
    CHECK(std::string(village->GetPresets()) == "\"Allied gunner\" \"Axis gunner\"");
    CHECK(ItemsText(list.Find(DEATHMATCH, "Hill")) == "0:1/10 4:1/20 61:5/-1");
    const C_MpMap *another = list.Find(DEATHMATCH, "Another");
    CHECK(another && ItemsText(another) == "1:1/10" && another->balancedAllied == 60 && another->aircraftAxis == 1);
    CHECK(another->frontline == 0);
    another = list.Find(OBJECTIVES, "Another");
    if (CHECK(another && another->objectives.size() == 3)) {
        const S_MpMapObjective *objectives = another->objectives.data();
        CHECK(objectives[0].alliedText == 9001 && objectives[0].axisText == 9002 && objectives[0].points == 4 &&
              objectives[0].team == 0 && objectives[0].type == -1 && objectives[0].vipUniform == -1);
        CHECK(objectives[1].type == 1 && objectives[1].vipUniform == 130 && objectives[1].team == -1);
        CHECK(objectives[2].team == 1 && objectives[2].points == 0 && objectives[2].alliedText == -1);
        CHECK(std::string(another->GetPresets()) == "\"Allied sniper\"");
        CHECK(another->description == -1 && another->items.empty());
    }
}

void TestChanges()
{
    S_List list;
    Load(list, R"(
[every_map.items]
600 = [1, 20]
4 = [2, 9]
[deathmatch.harbour]
present = false
[deathmatch.Hill.items]
600 = false
[occupation.Hill]
frontline = false
balance = {allied = 30}
aircraft = {axis = -1}
[occupation.Hill.items]
4 = false
0 = 3
[cooperative.Coast]
description = 9000
directory = "Co_Coast2"
[deathmatch.Fort]
directory = "Fort_mp"
like = "Harbour"
)");
    CHECK(list.problems.empty());
    // (A map that is gone can still be what another is like.)
    CHECK(NamesText(list.maps[DEATHMATCH]) == "Hill, Fort");
    CHECK(ItemsText(list.Find(DEATHMATCH, "Fort")) == "4:2/9 600:1/20");
    // (What a map says itself counts before every_map.)
    CHECK(ItemsText(list.Find(DEATHMATCH, "Hill")) == "0:1/10 4:2/9 61:5/-1");
    const C_MpMap *zone = list.Find(OCCUPATION, "Hill");
    CHECK(ItemsText(zone) == "0:3/-1 1:1/10 600:1/20");
    CHECK(zone->frontline == 0 && zone->balancedAllied == 30 && zone->balancedAxis == 40 && zone->aircraftAxis == -1 &&
          zone->aircraftAllied == 0);
    const C_MpMap *coast = list.Find(COOPERATIVE, "Coast");
    CHECK(coast->description == 9000 && std::string(coast->GetDirectory()) == "Co_Coast2");
    CHECK(ItemsText(coast) == "4:2/9 600:1/20");
}

void TestMistakes()
{
    S_List list;
    Load(list, R"(
[teamplay.Hill]
[deathmatch.Gone.items]
600 = 1
[deathmatch.AlsoGone]
present = false
[deathmatch.Round]
directory = "Round_mp"
like = "About"
[deathmatch.About]
directory = "About_mp"
like = "Round"
[deathmatch.Lost]
directory = "Lost_mp"
like = "occupation.Harbour"
[deathmatch."Two \"quotes\""]
directory = "Quotes"
[every_map]
directory = "All"
[deathmatch.Hill]
directory = ""
frontline = 1
color = "red"
presets = ["Allied gunner", 5]
balance = {allied = 101, blue = 1}
objectives = [{points = 1}, {points = "two"}]
[deathmatch.Hill.items]
40000 = 1
12 = [1, 2, 3]
13 = true
14 = 255
0 = [1, 11]
)");
    for (const char *what : {"test.toml, line 2: teamplay is not known", "deathmatch.\"Gone\" is a new map and has no \"directory\"",
                             "goes round in a circle", "deathmatch.\"Lost\".like is not a map: \"occupation.Harbour\"",
                             "is not a map's name", "every_map.directory is not known", "deathmatch.\"Hill\".directory has to be",
                             "deathmatch.\"Hill\".frontline has to be true or false", "deathmatch.\"Hill\".color is not known",
                             "deathmatch.\"Hill\".presets has to be", "deathmatch.\"Hill\".balance.allied has to be",
                             "deathmatch.\"Hill\".balance.blue is not known", "deathmatch.\"Hill\".objectives[1].points has to be",
                             "deathmatch.\"Hill\".items.40000 is not an item", "deathmatch.\"Hill\".items.12 has to be",
                             "deathmatch.\"Hill\".items.13 has to be", "deathmatch.\"Hill\".items.14 has to be"})
        CHECK(Says(list, what));
    CHECK(list.problems.size() == 17);
    // The rest counts.
    const C_MpMap *hill = list.Find(DEATHMATCH, "Hill");
    CHECK(ItemsText(hill) == "0:1/11 4:1/20 61:5/-1" && std::string(hill->GetDirectory()) == "Hill_mp" && hill->objectives.empty());
    CHECK(NamesText(list.maps[DEATHMATCH]) == "Hill, Harbour, Round, About, Lost");

    // More items than the clients can get.
    std::string many = "[deathmatch.Hill.items]\n";
    for (int item = 100; item < 400; ++item)
        many += std::to_string(item) + " = 1\n";
    S_List full;
    Load(full, many);
    CHECK(full.Find(DEATHMATCH, "Hill")->items.size() == 255);
    CHECK(Says(full, "deathmatch.\"Hill\" allows 303 items: only the first 255 are used"));
}

// The list that `text` makes of `stock` against the original's.
void TestConverted(const char *file, const std::string &text, const std::string &stock, const char *over)
{
    S_List wanted, got;
    Load(wanted, "", WholeFile(file));
    Load(got, text, stock);
    for (const std::string &problem : got.problems)
        std::printf("  %s\n", problem.c_str());
    CHECK(got.problems.empty());
    size_t maps = 0, same = 0, items = 0, moved = 0;
    bool order = true;
    for (int type = 0; type < MP_GAME_TYPES; ++type) {
        CHECK(wanted.maps[type].maps.size() == got.maps[type].maps.size());
        order &= NamesText(wanted.maps[type]) == NamesText(got.maps[type]);
        for (const C_MpMap *map : wanted.maps[type].maps) {
            const C_MpMap *other = got.Find(type, map->GetName());
            if (CHECK(other && SameMap(*map, *other))) {
                ++same;
                moved += ItemsText(map) != ItemsText(other);
            } else {
                std::printf("  %s %s\n", mp_map_list::GAME_TYPES[type], map->GetName());
            }
            ++maps;
            items += map->items.size();
        }
    }
    CHECK(maps > 0 && items > 0);
    std::printf("%s, made of %s: %zu maps with %zu items, %zu maps the same, %zu of them with items in another order%s\n", file, over,
                maps, items, same, moved, order ? "" : "; the maps in another order");
}

}  // namespace

int main(int count, char **arguments)
{
    TestOriginal();
    TestNewMaps();
    TestChanges();
    TestMistakes();
    if (count > 2) {
        const std::string text = WholeFile(arguments[2]);
        if (count > 3)
            TestConverted(arguments[1], text, WholeFile(arguments[3]), "the stock list");
        else
            TestConverted(arguments[1], text, "<MAP_LIST></MAP_LIST>", "nothing");
    }
    std::printf(g_failed ? "FAILED\n" : "all right\n");
    return g_failed ? 1 : 0;
}

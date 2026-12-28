// The first-person animations (src/game/fpv_anim_table.h): the original's table, what a file changes in it, and what a wrong file does.
//
//   test_fpv_animations                                               a made-up table
//   test_fpv_animations FpvAnims.sav fpv_animations.toml [stock.sav]  also that this file, over nothing or the stock table, makes
//                                                                     all of that FpvAnims.sav (tools/tables/convert_fpv_animations.py)
#include "game/fpv_anim_table.h"

#include <cstdio>
#include <string>
#include <vector>

#include "original_file.h"
#include "table_files.h"

void game_tables::Forget() {}

namespace {

using fpv_anim_table::Items;
using fpv_anim_table::S_Event;

std::string Variant(int place, const std::string &file, int ratio)
{
    return Chunk(static_cast<uint16_t>(3000 + place), Chunk(1000, file + '\0') + Bytes(ratio));
}

// An item as the original has it: 13 events of 4 variants, those that are not used empty.
std::string Item(int number, const std::string &name, int skip = -1)
{
    std::string events;
    for (int event = 0; event < FPV_EVENT_COUNT; ++event) {
        std::string variants;
        for (int i = 0; i < 4; ++i) {
            const bool used = event != skip && (i == 0 || (event == FPV_EVENT_IDLE && i == 1));
            const int ratio = event == FPV_EVENT_IDLE && i == 0 ? 70 : 100;
            variants += used ? Variant(i, name + std::to_string(event) + (i ? "b" : ""), ratio) : Chunk(static_cast<uint16_t>(3000 + i), "");
        }
        events += Chunk(static_cast<uint16_t>(2000 + event), variants);
    }
    return Chunk(static_cast<uint16_t>(100 + number), events);
}

bool Is(const S_Event &event, const std::vector<std::pair<std::string, int>> &wanted)
{
    for (size_t i = 0; i < static_cast<size_t>(fpv_anim_table::VARIANTS); ++i) {
        if (event.files[i] != (i < wanted.size() ? wanted[i].first : "") || event.ratios[i] != (i < wanted.size() ? wanted[i].second : 0))
            return false;
    }
    return true;
}

Items Read(const std::string &text, Problems &problems)
{
    Use("fpv_animations", text);
    problems.clear();
    Items items;
    fpv_anim_table::ReadOriginal(items);
    fpv_anim_table::Change(items, problems);
    return items;
}

bool Has(const Problems &problems, size_t place, const char *part)
{
    return place < problems.size() && problems[place].find(part) != std::string::npos;
}

void TestOriginal()
{
    Problems problems;
    g_original.clear();
    CHECK(Read("", problems).empty() && problems.empty());
    // (Item 900's chunk has the id of an animation's file, and 1900's one of the events'.)
    g_original = Chunk(0x3039, Item(0, "a") + Item(12, "b", FPV_EVENT_JAMMED) + Item(900, "c") + Item(1900, "d"));
    const Items items = Read("", problems);
    CHECK(items.size() == 4 && problems.empty());
    CHECK(Is(items.at(0).events[FPV_EVENT_IDLE], {{"a0", 70}, {"a0b", 100}}) && Is(items.at(0).events[FPV_EVENT_AIM_OUT], {{"a12", 100}}));
    CHECK(Is(items.at(12).events[FPV_EVENT_JAMMED], {}) && Is(items.at(12).events[FPV_EVENT_DRAW], {{"b8", 100}}));
    CHECK(Is(items.at(900).events[FPV_EVENT_FIRE], {{"c2", 100}}) && Is(items.at(1900).events[FPV_EVENT_FIRE], {{"d2", 100}}));
}

void TestChanges()
{
    Problems problems;
    // Single events, in every form; the others stay.
    Items items = Read("[items.0]\naim_in = 'x'\nfire = ''\nreload = ['r1', 'r2', 'r3']\ndraw = []\n"
                       "idle = [{file = 'i1', up_to = 20}, {file = '', up_to = 0}, {file = 'i3', up_to = 100}]\n", problems);
    CHECK(problems.empty() && items.size() == 4);
    CHECK(Is(items[0].events[FPV_EVENT_AIM_IN], {{"x", 100}}) && Is(items[0].events[FPV_EVENT_FIRE], {}));
    CHECK(Is(items[0].events[FPV_EVENT_RELOAD], {{"r1", 33}, {"r2", 66}, {"r3", 100}}) && Is(items[0].events[FPV_EVENT_DRAW], {}));
    CHECK(Is(items[0].events[FPV_EVENT_IDLE], {{"i1", 20}, {"", 0}, {"i3", 100}}) && Is(items[0].events[FPV_EVENT_AIM_OUT], {{"a12", 100}}));

    // Like another item, as it is in the end, whatever the order; with something of its own.
    items = Read("[items.12]\nreload = 'new'\n[items.600]\nlike = 601\ndraw = 'mine'\n[items.601]\nlike = 12\n[items.0]\nlike = 600\n", problems);
    CHECK(problems.empty() && items.size() == 6);
    for (const int number : {600, 0}) {
        CHECK(Is(items[number].events[FPV_EVENT_RELOAD], {{"new", 100}}) && Is(items[number].events[FPV_EVENT_DRAW], {{"mine", 100}}));
        CHECK(Is(items[number].events[FPV_EVENT_IDLE], {{"b0", 70}, {"b0b", 100}}) && Is(items[number].events[FPV_EVENT_JAMMED], {}));
    }
    CHECK(Is(items[601].events[FPV_EVENT_DRAW], {{"b8", 100}}));
}

void TestMistakes()
{
    Problems problems;
    Items items = Read("[items.0]\nlike = 0\n[items.601]\nlike = 602\nfire = 'f'\n[items.602]\nlike = 601\n[items.700]\nlike = 701\n", problems);
    CHECK(problems.size() == 3 && Has(problems, 0, "items.0.like goes round in a circle"));
    CHECK(Has(problems, 1, "test.toml, line 7: items.602.like goes round in a circle") &&
          Has(problems, 2, "items.700.like is an item without first-person animations"));
    CHECK(Is(items[0].events[FPV_EVENT_FIRE], {{"a2", 100}}) && Is(items[601].events[FPV_EVENT_FIRE], {{"f", 100}}));

    items = Read("[items.0]\nlike = 'x'\nfires = 'x'\nfire = 3\naim_in = ['a', 'b', 'c', 'd', 'e']\naim_out = ['a', '']\n"
                 "idle = [{file = 'a'}]\nreload = [{file = 'a', up_to = 101}]\ndraw = ['a', {file = 'b', up_to = 100}]\n"
                 "[items.32768]\nfire = 'x'\n[things]\n", problems);
    CHECK(problems.size() == 10 && items.size() == 4);
    CHECK(Is(items[0].events[FPV_EVENT_FIRE], {{"a2", 100}}) && Is(items[0].events[FPV_EVENT_DRAW], {{"a8", 100}}));
}

// The table that `text` makes of `stock` against the original's.
void TestConverted(const char *table, const char *text, const char *stock)
{
    Problems problems;
    g_original = WholeFile(table);
    const Items wanted = Read("", problems);
    g_original = stock ? WholeFile(stock) : "";
    const Items got = Read(WholeFile(text), problems);
    for (const std::string &problem : problems)
        std::printf("%s\n", problem.c_str());
    CHECK(problems.empty() && !wanted.empty());
    int same = 0;
    for (const auto &item : wanted) {
        const auto found = got.find(item.first);
        if (!CHECK(found != got.end()))
            continue;
        for (int event = 0; event < FPV_EVENT_COUNT; ++event) {
            const S_Event &original = item.second.events[event], &made = found->second.events[event];
            for (int i = 0; i < fpv_anim_table::VARIANTS; ++i) {
                if (CHECK(original.files[i] == made.files[i] && original.ratios[i] == made.ratios[i]))
                    same += !made.files[i].empty();
                else
                    std::printf("  item %d, event %d: %s %d, not %s %d\n", item.first, event, made.files[i].c_str(), made.ratios[i],
                                original.files[i].c_str(), original.ratios[i]);
            }
        }
    }
    CHECK(got.size() == wanted.size());
    std::printf("%s: %d items, %d animations, each the same\n", table, static_cast<int>(wanted.size()), same);
}

}  // namespace

int main(int argc, char **argv)
{
    TestOriginal();
    TestChanges();
    TestMistakes();
    if (argc >= 3)
        TestConverted(argv[1], argv[2], argc > 3 ? argv[3] : nullptr);
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

// The tables' checksums (see table_checksums.h).
#include "game/table_checksums.h"

#include <vector>

#include "common/c_str.h"
#include "game/data_tables.h"
#include "game/game_tables.h"
#include "game/game_texts.h"
#include "game/items_module.h"
#include "game/material_table.h"
#include "game/tyre_table.h"

namespace {

const char *const NAMES[CHECKED_TABLES] = {"items", "materials", "tyres", "rules"};
constexpr int TEXT_OTHER_TABLES = 24118, TEXT_NAMES[CHECKED_TABLES] = {24119, 24120, 24121, 24123};

uint32_t Items()
{
    ItemTable table;
    std::vector<std::string> problems;
    const uint32_t checksum = ReadGameItemTable(table, problems) ? ItemTableChecksum(table) : 0;
    data_tables::Report(problems);                      // (who is refused for them never loads the items)
    return checksum;
}

uint32_t Materials()
{
    S_MaterialTable table;
    std::vector<std::string> problems;
    const uint32_t checksum = ReadGameMaterialTable(table, problems) ? MaterialTableChecksum(table) : 0;
    data_tables::Report(problems);
    return checksum;
}

uint32_t Tyres()
{
    std::vector<tyre_table::S_Type> types;
    std::vector<std::string> problems;
    const uint32_t checksum = tyre_table::Read(types, problems) ? tyre_table::Checksum(types) : 0;
    data_tables::Report(problems);
    return checksum;
}

template <class F> std::string List(int tables, F name)
{
    std::string text;
    for (int i = 0; i < CHECKED_TABLES; ++i) {
        if (tables & 1 << i)
            text += (text.empty() ? "" : ", ") + std::string(name(i));
    }
    return text;
}

}  // namespace

S_TableChecksums ReadTableChecksums()
{
    S_TableChecksums checksums = {};
    checksums.sums[CHECKED_ITEMS] = Items();
    checksums.sums[CHECKED_MATERIALS] = Materials();
    checksums.sums[CHECKED_TYRES] = Tyres();
    checksums.sums[CHECKED_RULES] = game_tables::Checksum();
    return checksums;
}

int CompareTables(const S_TableChecksums &first, const S_TableChecksums &second)
{
    int different = 0;
    for (int i = 0; i < CHECKED_TABLES; ++i) {
        if (first.sums[i] != second.sums[i])
            different |= 1 << i;
    }
    return different;
}

std::string TableNames(int tables)
{
    return List(tables, [](int table) { return NAMES[table]; });
}

std::vector<std::string> OtherTablesLines(int tables)
{
    const std::string names = List(tables, [](int table) {
        return std::string(g_texts.Get(TEXT_NAMES[table]).c_str());
    });
    std::string text = g_texts.Get(TEXT_OTHER_TABLES).c_str();
    const size_t at = text.find("%s");
    if (at != std::string::npos)
        text.replace(at, 2, names);
    // (Indented as the original's lines are.)
    constexpr size_t LONGEST_LINE = 30;
    std::vector<std::string> lines;
    while (!text.empty()) {
        size_t end = text.size();
        if (end > LONGEST_LINE) {
            end = text.rfind(' ', LONGEST_LINE);
            if (end == std::string::npos || end == 0)
                end = LONGEST_LINE;
        }
        lines.push_back("  " + text.substr(0, end));
        text.erase(0, end < text.size() && text[end] == ' ' ? end + 1 : end);
    }
    return lines;
}

// hd2mod schema: what the game's tables can have, as JSON for programs that edit them. schema.md describes it.
#include <cstdio>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "commands.h"
#include "convert.h"
#include "game_folder.h"
#include "game/combat_tables.h"
#include "game/entry_names.h"
#include "game/game_version.h"
#include "game/item_table.h"
#include "game/material_table.h"
#include "game/media_tables.h"
#include "game/menu_tables.h"
#include "game/mp_table.h"
#include "game/soldier_tables.h"
#include "game/table_schema.h"

namespace {

namespace ts = table_schema;                            // (convert.h has an S_Field of its own)

// It goes up when a program that knows the last one could not read this one, and not for what is only new.
constexpr int INTERFACE = 1;

// A JSON object or list, in one line or with a line for each of its parts.
class C_Json {
public:
    explicit C_Json(char open, int indent = -1) : m_text(1, open), m_close(open == '{' ? '}' : ']'), m_indent(indent) {}

    C_Json &Add(const std::string &value)
    {
        m_text += m_empty ? "" : m_indent < 0 ? ", " : ",";
        if (m_indent >= 0)
            m_text += "\n" + std::string(static_cast<size_t>(m_indent) + 2, ' ');
        m_text += value;
        m_empty = false;
        return *this;
    }
    C_Json &Add(const char *key, const std::string &value) { return Add(Quoted(key) + ": " + value); }
    C_Json &AddText(const char *key, const std::string &text) { return Add(key, Quoted(text)); }
    C_Json &AddNumber(const char *key, int number) { return Add(key, std::to_string(number)); }

    std::string Text() const
    {
        return m_text + (m_indent >= 0 && !m_empty ? "\n" + std::string(static_cast<size_t>(m_indent), ' ') : "") + m_close;
    }

private:
    std::string m_text;
    char m_close;
    int m_indent;
    bool m_empty = true;
};

std::string TextList(const std::vector<std::string> &texts)
{
    C_Json list('[');
    for (const std::string &text : texts)
        list.Add(Quoted(text));
    return list.Text();
}

const char *TypeText(ts::E_Type type)
{
    switch (type) {
    case ts::FLAG: return "flag";
    case ts::WHOLE: return "whole";
    case ts::NUMBER: return "number";
    case ts::TEXT: return "text";
    case ts::NAME: return "name";
    case ts::COLOR: return "color";
    case ts::ITEM_TEXT: return "item_text";
    }
    return "";
}

// A whole number without a point, as the limits of whole ones are.
std::string LimitText(const ts::S_Field &field, float limit)
{
    return field.type == ts::NUMBER ? NumberText(limit) : std::to_string(static_cast<long long>(limit));
}

std::string FieldText(const ts::S_Field &field, entry_names::E_Kind kind)
{
    C_Json text('{');
    text.AddText("key", field.key).AddText("type", TypeText(field.type)).AddText("use", field.rule ? "rule" : "look");
    if (kind != entry_names::KIND_COUNT)
        text.AddText("ref", entry_names::Describe(kind).name);
    if (!field.names.empty())
        text.Add("names", TextList(field.names));
    if (!field.numbers.empty()) {
        C_Json numbers('[');
        for (const int number : field.numbers)
            numbers.Add(std::to_string(number));
        text.Add("numbers", numbers.Text());
    }
    if (field.limited) {
        const bool isText = field.type == ts::TEXT;
        text.Add(isText ? "min_length" : "min", LimitText(field, field.smallest));
        text.Add(isText ? "max_length" : "max", LimitText(field, field.largest));
    }
    if (field.plain)
        text.Add("plain", "true");
    if (field.list) {
        C_Json list('{');
        list.AddNumber("min", static_cast<int>(field.fewest));
        if (field.most)
            list.AddNumber("max", static_cast<int>(field.most));
        if (field.single)
            list.Add("single", "true");
        if (field.order != ts::ANY_ORDER)
            list.AddText("order", field.order == ts::DISTINCT ? "distinct" : field.order == ts::RISING ? "rising" : "not_falling");
        text.Add("list", list.Text());
    }
    if (field.stored) {
        C_Json original('{');
        original.AddNumber("offset", field.offset).AddText("as", field.stored);
        text.Add("original", original.Text());
        if (field.type != ts::TEXT)
            text.Add("default", field.type == ts::FLAG ? FlagText(field.start != 0.0f) : LimitText(field, field.start));
    }
    return text.Text();
}

// A node without its path: many have the same.
std::string NodeText(const std::string &table, const ts::S_Node &node)
{
    std::string text;
    if (!node.condition.empty())
        text += ",\n          \"when\": " + C_Json('{').AddText(node.condition.c_str(), node.value).Text();
    if (node.part) {
        C_Json part('{');
        part.AddText("part", node.part);
        if (std::string(node.part) != "record")
            part.AddNumber("number", node.number);
        if (node.size || std::string(node.part) == "component")
            part.AddNumber("size", node.size);
        text += ",\n          \"original\": " + part.Text();
    }
    C_Json fields('[', 10);
    for (const ts::S_Field &field : node.fields)
        fields.Add(FieldText(field, entry_names::KindAt(table, node.path + "." + field.key, false)));
    return text + ",\n          \"fields\": " + fields.Text();
}

std::string TableText(const ts::S_Table &table)
{
    C_Json text('{', 4);
    for (const S_Converter &converter : Converters()) {
        if (table.name == converter.table)
            text.Add("original", TextList(PlacesOf(converter)));
    }
    if (!table.entries.empty()) {
        C_Json entries('[', 6);
        for (const ts::S_Entries &one : table.entries) {
            C_Json entry('{');
            entry.AddText("path", one.path);
            const entry_names::E_Kind kind = entry_names::KindAt(table.name, one.path, true);
            if (kind != entry_names::KIND_COUNT)
                entry.AddText("ref", entry_names::Describe(kind).name);
            if (!one.names.empty())
                entry.Add("names", TextList(one.names));
            if (one.limit)
                entry.AddNumber("max", one.limit - 1);
            if (!one.newBy.empty())
                entry.AddText("new_by", one.newBy);
            entries.Add(entry.Text());
        }
        text.Add("entries", entries.Text());
    }
    std::vector<std::pair<std::string, std::vector<std::string>>> nodes;     // what they have, and the paths of it
    for (const ts::S_Node &node : table.nodes) {
        const std::string has = NodeText(table.name, node);
        auto same = nodes.begin();
        while (same != nodes.end() && same->first != has)
            ++same;
        if (same == nodes.end())
            same = nodes.insert(nodes.end(), {has, {}});
        same->second.push_back(node.path);
    }
    C_Json all('[', 6);
    for (const auto &node : nodes)
        all.Add("{\n          \"paths\": " + TextList(node.second) + node.first + "\n        }");
    return text.Add("nodes", all.Text()).Text();
}

}  // namespace

int ShowSchema(const S_Options &options)
{
    if (!options.words.empty())
        throw S_Stop{"schema needs nothing behind it: hd2mod schema"};
    ts::S_Schema schema;
    DescribeItems(schema);
    DescribeMaterials(schema);
    combat_tables::Describe(schema);
    media_tables::Describe(schema);
    menu_tables::Describe(schema);
    mp_table::Describe(schema);
    soldier_tables::Describe(schema);

    C_Json kinds('{', 2), tables('{', 2);
    for (int i = 0; i < entry_names::KIND_COUNT; ++i) {
        const entry_names::S_KindText kind = entry_names::Describe(static_cast<entry_names::E_Kind>(i));
        C_Json text('{');
        text.AddText("table", kind.table);
        if (kind.section)
            text.AddText("section", kind.section);
        text.AddText("new_by", kind.key).AddNumber("first_named", kind.first).AddNumber("max", kind.limit - 1);
        kinds.Add(kind.name, text.Text());
    }
    for (const ts::S_Table &table : schema.tables)
        tables.Add(table.name.c_str(), TableText(table));
    C_Json all('{', 0);
    all.AddNumber("interface", INTERFACE);
    all.Add("openhd2", C_Json('{').AddText("version", std::to_string(GAME_VERSION_MAJOR) + "." + std::to_string(GAME_VERSION_MINOR) +
                               (GAME_VERSION_PATCH ? "." + std::to_string(GAME_VERSION_PATCH) : "")).Text());
    all.Add("kinds", kinds.Text()).Add("tables", tables.Text());
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);               // (the same bytes on every system)
#endif
    std::printf("%s\n", all.Text().c_str());
    return 0;
}

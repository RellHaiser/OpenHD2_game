// TOML files (see toml_file.h).
#include "common/toml_file.h"

#include <algorithm>
#include <utility>

#include "common/double_precision.h"

// No exceptions, no text output, no SSE2 (the 32-bit builds are for processors without it), no Windows headers.
#define TOML_HEADER_ONLY 1
#define TOML_EXCEPTIONS 0
#define TOML_ENABLE_FORMATTERS 0
#define TOML_ENABLE_SIMD 0
#define TOML_ENABLE_WINDOWS_COMPAT 0
#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#include "../../third_party/tomlplusplus/toml.hpp"
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace toml_file {

namespace {

// Tables and arrays in each other: more than any of the game's files has.
constexpr int MAX_DEPTH = 16;

using FileName = std::shared_ptr<const std::string>;

bool Convert(const toml::node &node, const FileName &file, int depth, S_Value &value)
{
    value.file = file;
    value.line = static_cast<int>(node.source().begin.line);
    if (depth > MAX_DEPTH)
        return false;
    if (const toml::table *table = node.as_table()) {
        value.kind = TABLE;
        for (const auto &[key, entry] : *table) {
            value.entries.push_back({std::string(key.str()), S_Value()});
            if (!Convert(entry, file, depth + 1, value.entries.back().value))
                return false;
        }
    } else if (const toml::array *array = node.as_array()) {
        value.kind = ARRAY;
        for (const toml::node &element : *array) {
            value.elements.emplace_back();
            if (!Convert(element, file, depth + 1, value.elements.back()))
                return false;
        }
    } else if (const auto *text = node.as_string()) {
        value.kind = TEXT;
        value.text = text->get();
    } else if (const auto *integer = node.as_integer()) {
        value.kind = INTEGER;
        value.integer = integer->get();
        value.number = static_cast<double>(value.integer);
    } else if (const auto *number = node.as_floating_point()) {
        value.kind = NUMBER;
        value.number = number->get();
    } else if (const auto *flag = node.as_boolean()) {
        value.kind = FLAG;
        value.flag = flag->get();
    } else {
        value.kind = OTHER;
    }
    return true;
}

std::string PlaceOf(const std::string &file, int line)
{
    return line > 0 ? file + ", line " + std::to_string(line) : file;
}

}  // namespace

const S_Value *S_Value::Find(const std::string &key) const
{
    for (const S_Entry &entry : entries) {
        if (entry.key == key)
            return &entry.value;
    }
    return nullptr;
}

S_Value *S_Value::Find(const std::string &key)
{
    return const_cast<S_Value *>(static_cast<const S_Value *>(this)->Find(key));
}

std::string S_Value::Place() const
{
    return file ? PlaceOf(*file, line) : std::string();
}

bool Parse(const std::string &text, const std::string &file, S_Value &table, std::string &error)
{
    const C_DoublePrecision precision;                  // (toml++ multiplies each number by its sign)
    const toml::parse_result result = toml::parse(std::string_view(text));
    if (!result) {
        const toml::parse_error &wrong = result.error();
        error = PlaceOf(file, static_cast<int>(wrong.source().begin.line)) + ": " + std::string(wrong.description());
        return false;
    }
    table = S_Value();
    if (!Convert(result.table(), std::make_shared<const std::string>(file), 0, table)) {
        table = S_Value();
        error = file + ": tables more than " + std::to_string(MAX_DEPTH) + " deep";
        return false;
    }
    return true;
}

void Merge(S_Value &table, S_Value &&over)
{
    for (S_Entry &entry : over.entries) {
        S_Value *old = table.Find(entry.key);
        if (!old)
            table.entries.push_back(std::move(entry));
        else if (old->kind == TABLE && entry.value.kind == TABLE)
            Merge(*old, std::move(entry.value));
        else
            *old = std::move(entry.value);
    }
}

bool Same(const S_Value &first, const S_Value &second)
{
    if (first.kind != second.kind) {
        const auto isNumber = [](const S_Value &value) { return value.kind == INTEGER || value.kind == NUMBER; };
        return isNumber(first) && isNumber(second) && first.number == second.number;
    }
    switch (first.kind) {
    case TABLE:
        return first.entries.size() == second.entries.size() &&
               std::all_of(first.entries.begin(), first.entries.end(), [&second](const S_Entry &entry) {
                   const S_Value *other = second.Find(entry.key);
                   return other && Same(entry.value, *other);
               });
    case ARRAY:
        return first.elements.size() == second.elements.size() &&
               std::equal(first.elements.begin(), first.elements.end(), second.elements.begin(), Same);
    case INTEGER:
        return first.integer == second.integer;
    case NUMBER:
        return first.number == second.number;
    case FLAG:
        return first.flag == second.flag;
    default:
        return first.text == second.text;
    }
}

void RemoveSame(S_Value &table, const S_Value &from)
{
    std::vector<S_Entry> left;
    for (S_Entry &entry : table.entries) {
        const S_Value *other = from.Find(entry.key);
        if (other && Same(entry.value, *other))
            continue;
        if (other && entry.value.kind == TABLE && other->kind == TABLE) {
            RemoveSame(entry.value, *other);
            if (entry.value.entries.empty())
                continue;
        }
        left.push_back(std::move(entry));
    }
    table.entries.swap(left);
}

}  // namespace toml_file

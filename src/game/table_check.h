// (Port) What the checks of the port's tables have in common (data_tables.h's CheckFunction): a wrong value is said, with
// its file and line, and taken out.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "common/toml_file.h"

namespace table_check {

using Problems = std::vector<std::string>;

inline void Say(Problems &problems, const toml_file::S_Value &value, const std::string &name, const std::string &what)
{
    problems.push_back(value.Place() + ": " + name + " " + what);
}

// Keeps the entries of `table` that `isRight` finds right; it says itself what is wrong.
template <class F> void Keep(toml_file::S_Value &table, F isRight)
{
    std::vector<toml_file::S_Entry> right;
    for (toml_file::S_Entry &entry : table.entries) {
        if (isRight(entry.key, entry.value))
            right.push_back(std::move(entry));
    }
    table.entries.swap(right);
}

inline bool IsRight(bool right, const toml_file::S_Value &value, const std::string &name, const std::string &wanted,
                    Problems &problems)
{
    if (!right)
        Say(problems, value, name, "has to be " + wanted);
    return right;
}

inline bool IsTable(const toml_file::S_Value &value, const std::string &name, Problems &problems)
{
    if (value.kind == toml_file::TABLE)
        return true;
    Say(problems, value, name, "is not a table");
    return false;
}

// A number that a float holds.
inline bool IsNumber(const toml_file::S_Value &value)
{
    return (value.kind == toml_file::NUMBER || value.kind == toml_file::INTEGER) && std::isfinite(value.number) &&
           std::fabs(value.number) <= static_cast<double>(std::numeric_limits<float>::max());
}

inline bool IsNumberIn(const toml_file::S_Value &value, float smallest, float largest)
{
    // (As the float that it becomes: 0.05 is not below the limit 0.05f, which is a little more.)
    if (!IsNumber(value))
        return false;
    const double number = value.kind == toml_file::INTEGER ? value.number : static_cast<double>(static_cast<float>(value.number));
    return number >= static_cast<double>(smallest) && number <= static_cast<double>(largest);
}

inline bool IsInt32(const toml_file::S_Value &value)
{
    return value.kind == toml_file::INTEGER && value.integer >= std::numeric_limits<int32_t>::min() &&
           value.integer <= std::numeric_limits<int32_t>::max();
}

// A text that is shown: in one line, and not empty.
inline bool IsShownText(const toml_file::S_Value &value)
{
    return value.kind == toml_file::TEXT && !value.text.empty() &&
           std::all_of(value.text.begin(), value.text.end(), [](char c) {
               return static_cast<unsigned char>(c) >= ' ' && c != 0x7F;
           });
}

// File and frame names: plain characters.
inline bool IsName(const toml_file::S_Value &value, size_t longest)
{
    return value.kind == toml_file::TEXT && value.text.size() <= longest &&
           std::all_of(value.text.begin(), value.text.end(), [](char c) { return c >= ' ' && c < 0x7F; });
}

inline std::string NumberText(float number)
{
    char text[32];
    // (Large ones whole, not as 3.6e+06.)
    const bool large = number >= 100000.0f || number <= -100000.0f;
    std::snprintf(text, sizeof text, large ? "%.0f" : "%g", static_cast<double>(number));
    return text;
}

// The names in the original's tables are in a code page, ours in UTF-8: what is no plain character in either does not count.
inline bool SameName(const std::string &name, const std::string &other)
{
    const auto plain = [](std::string text) {
        text.erase(std::remove_if(text.begin(), text.end(), [](char c) { return static_cast<unsigned char>(c) >= 0x80; }), text.end());
        return text;
    };
    return plain(name) == plain(other);
}

// The number of an entry from its key ("61"), under `limit`: -1 for anything else, 061 included.
inline int EntryNumber(const std::string &key, int limit)
{
    if (key.empty() || key.size() > 6 || key.find_first_not_of("0123456789") != std::string::npos)
        return -1;
    const int number = std::atoi(key.c_str());
    return std::to_string(number) == key && number < limit ? number : -1;
}

}  // namespace table_check

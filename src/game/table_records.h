// (Port) Changes of a list of records of the original's tables, by the records' numbers ([effects.110]): what is new, what takes
// another's place, and what is changed.
#pragma once

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/toml_file.h"
#include "game/table_check.h"

namespace table_records {

// The entries of a (checked) numbered table by their numbers, the smallest first. (The file's are by their keys: "10" before "2".)
inline std::vector<std::pair<int, const toml_file::S_Value *>> ByNumber(const toml_file::S_Value *table, int limit)
{
    std::vector<std::pair<int, const toml_file::S_Value *>> entries;
    if (table) {
        for (const toml_file::S_Entry &entry : table->entries)
            entries.emplace_back(table_check::EntryNumber(entry.key, limit), &entry.value);
    }
    std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    return entries;
}

// What Change does with a kind of records, each called by its number.
struct S_Records {
    const char *what = "";                              // what a message calls one: "effect"
    const char *key = "name";                           // what a new one has to have
    std::function<bool(int)> has;                       // whether the original's table has it
    std::function<void(int)> add;                       // makes it, empty
    // Its name, whether it is in use, and it made empty. (Null: the records have no names.)
    std::function<std::string(int)> name;
    std::function<bool(int)> used;
    std::function<void(int)> clear;
    std::function<void(int from, int to)> copy;         // (null: they have no `like`)
    std::function<void(int, const toml_file::S_Value &)> change;
};

// The check of `like`.
inline bool IsLike(const toml_file::S_Value &value, const std::string &name, int limit, table_check::Problems &problems)
{
    const bool right = value.kind == toml_file::INTEGER && value.integer >= 0 && value.integer < limit;
    return table_check::IsRight(right, value, name, "the number of another one", problems);
}

// Takes the table `section`, null for none, over.
inline void Change(const S_Records &records, const toml_file::S_Value *table, const std::string &section, int limit,
                   table_check::Problems &problems)
{
    const auto entries = ByNumber(table, limit);
    enum E_State { UNDER_WAY, DONE };                   // (not there: not yet, or none)
    std::map<int, E_State> states;
    // (One that is like another has what the other has in the end: that one first.)
    const std::function<void(int, const toml_file::S_Value &)> change = [&](int number, const toml_file::S_Value &value) {
        if (states.count(number))
            return;
        const toml_file::S_Value *called = value.Find(records.key), *like = value.Find("like");
        const std::string name = section + "." + std::to_string(number);
        const bool old = records.has(number);
        if (!old && !called) {
            // (One for another mod's is not to make one when that mod is not there.)
            table_check::Say(problems, value, name, std::string("is a new ") + records.what + " and has no \"" + records.key + "\"");
            return;
        }
        states[number] = UNDER_WAY;
        if (like) {
            const int other = static_cast<int>(like->integer);
            for (const auto &entry : entries) {
                if (entry.first == other)
                    change(other, *entry.second);
            }
            const auto state = states.find(other);
            const bool circle = state != states.end() && state->second == UNDER_WAY;
            if (circle || (!records.has(other) && state == states.end())) {
                table_check::Say(problems, *like, name + ".like", circle ? "goes round in a circle" : std::string("is no ") + records.what);
                like = nullptr;
            }
        }
        if (!old) {
            records.add(number);
        } else if (called && records.name && !table_check::SameName(called->text, records.name(number))) {
            // Another one: nothing of the old one's stays.
            if (records.used(number))
                table_check::Say(problems, *called, name, "\"" + called->text + "\" takes the place of \"" + records.name(number) + "\"");
            records.clear(number);
        }
        if (like)
            records.copy(static_cast<int>(like->integer), number);
        records.change(number, value);
        states[number] = DONE;
    };
    for (const auto &entry : entries)
        change(entry.first, *entry.second);
}

// The same for the numbered parts of a record ([effects.110.kinds.0]): a new one needs no name and comes after the others,
// whatever its number, and `present = false` takes one out.
template <class T>
void ChangeParts(std::vector<std::unique_ptr<T>> &parts, const toml_file::S_Value *table, int limit,
                 const std::function<void(T &, const toml_file::S_Value &)> &change)
{
    const size_t original = parts.size();
    for (const auto &entry : ByNumber(table, limit)) {
        const toml_file::S_Value *present = entry.second->Find("present");
        const bool there = !present || present->flag;
        auto number = static_cast<size_t>(entry.first);
        if (number >= original) {
            if (!there)
                continue;
            number = parts.size();
            parts.push_back(std::make_unique<T>());
        }
        if (there)
            change(*parts[number], *entry.second);
        else
            parts[number].reset();
    }
    parts.erase(std::remove(parts.begin(), parts.end(), nullptr), parts.end());
}

}  // namespace table_records

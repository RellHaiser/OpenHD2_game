// (Port) Tables of named values: a struct and the list of its members with their keys in the file, for which the functions
// here check a layer (data_tables.h), take its values over and add them to a checksum. items.toml and materials.toml, which
// change tables of the original's, have code of their own.
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#include "common/fnv.h"
#include "common/toml_file.h"
#include "game/table_check.h"

namespace table_fields {

enum E_Use {
    USE_LOOK,           // what this machine alone shows, or single player alone has
    USE_RULE,           // what the machines of a network game have to have alike
};

// A member of T: one of the pointers is set.
template <class T> struct S_Field {
    const char *key = nullptr;
    float smallest = 0.0f, largest = 0.0f;              // of numbers; the most characters of a text
    E_Use use = USE_LOOK;
    float T::*number = nullptr;
    float (T::*numbers)[2] = nullptr;
    int T::*integer = nullptr;
    uint32_t T::*bits = nullptr;
    int (T::*integers)[3] = nullptr;
    std::vector<int> T::*list = nullptr;
    bool T::*flag = nullptr;
    std::string T::*text = nullptr;
};

template <class T> using Fields = std::vector<S_Field<T>>;

// A number, a whole number, or some of them, from `smallest` to `largest`.
template <class T, class M> S_Field<T> Field(const char *key, M T::*member, float smallest, float largest, E_Use use = USE_LOOK)
{
    S_Field<T> field;
    field.key = key;
    field.smallest = smallest;
    field.largest = largest;
    field.use = use;
    if constexpr (std::is_same_v<M, float>)
        field.number = member;
    else if constexpr (std::is_same_v<M, float[2]>)
        field.numbers = member;
    else if constexpr (std::is_same_v<M, int>)
        field.integer = member;
    else if constexpr (std::is_same_v<M, uint32_t>)
        field.bits = member;
    else if constexpr (std::is_same_v<M, int[3]>)
        field.integers = member;
    else
        field.list = member;
    return field;
}
template <class T> S_Field<T> Flag(const char *key, bool T::*member, E_Use use = USE_LOOK)
{
    S_Field<T> field;
    field.key = key;
    field.use = use;
    field.flag = member;
    return field;
}
// (A file's name: only for the look.)
template <class T> S_Field<T> Text(const char *key, std::string T::*member)
{
    S_Field<T> field;
    field.key = key;
    field.largest = 63.0f;
    field.text = member;
    return field;
}

template <class T> const S_Field<T> *Find(const Fields<T> &fields, const std::string &key)
{
    for (const S_Field<T> &field : fields) {
        if (key == field.key)
            return &field;
    }
    return nullptr;
}

// Whether `value` is what the field takes; `wanted` says it.
template <class T> bool IsFieldValue(const S_Field<T> &field, const toml_file::S_Value &value, std::string &wanted)
{
    using namespace table_check;
    if (field.flag) {
        wanted = "true or false";
        return value.kind == toml_file::FLAG;
    }
    if (field.text) {
        wanted = "a text of at most " + NumberText(field.largest) + " plain characters";
        return IsName(value, static_cast<size_t>(field.largest));
    }
    const std::string range = " from " + NumberText(field.smallest) + " to " + NumberText(field.largest);
    const bool whole = !field.number && !field.numbers;
    const auto isRight = [&](const toml_file::S_Value &one) {
        return (!whole || one.kind == toml_file::INTEGER) && IsNumberIn(one, field.smallest, field.largest);
    };
    if (field.number || field.integer || field.bits) {
        wanted = (whole ? "a whole number" : "a number") + range;
        return isRight(value);
    }
    const size_t count = field.numbers ? 2 : field.integers ? 3 : value.elements.size();
    wanted = std::string(field.numbers ? "two numbers" : field.integers ? "three whole numbers" : "whole numbers") + range +
             ", as " + (field.numbers ? "[1, 2]" : "[1, 2, 3]");
    return value.kind == toml_file::ARRAY && value.elements.size() == count &&
           std::all_of(value.elements.begin(), value.elements.end(), isRight);
}

// Takes what is not right out of `table`; false when it is none.
template <class T>
bool Check(toml_file::S_Value &table, const std::string &name, const Fields<T> &fields, table_check::Problems &problems)
{
    if (!table_check::IsTable(table, name, problems))
        return false;
    table_check::Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
        std::string wanted;
        if (const S_Field<T> *field = Find(fields, key))
            return table_check::IsRight(IsFieldValue(*field, value, wanted), value, name + "." + key, wanted, problems);
        table_check::Say(problems, value, name + "." + key, "is not known");
        return false;
    });
    return true;
}

// Takes the values of the (checked) table, null for none, over; the others stay.
template <class T> void Apply(T &object, const toml_file::S_Value *table, const Fields<T> &fields)
{
    if (!table)
        return;
    for (const toml_file::S_Entry &entry : table->entries) {
        const S_Field<T> &field = *Find(fields, entry.key);
        const toml_file::S_Value &value = entry.value;
        if (field.number)
            object.*field.number = static_cast<float>(value.number);
        else if (field.integer)
            object.*field.integer = static_cast<int>(value.integer);
        else if (field.bits)
            object.*field.bits = static_cast<uint32_t>(value.integer);
        else if (field.flag)
            object.*field.flag = value.flag;
        else if (field.text)
            object.*field.text = value.text;
        else if (field.list)
            (object.*field.list).clear();
        for (size_t i = 0; i < value.elements.size(); ++i) {
            if (field.numbers)
                (object.*field.numbers)[i] = static_cast<float>(value.elements[i].number);
            else if (field.integers)
                (object.*field.integers)[i] = static_cast<int>(value.elements[i].integer);
            else
                (object.*field.list).push_back(static_cast<int>(value.elements[i].integer));
        }
    }
}

// Adds the values of USE_RULE: numbers and flags.
template <class T> void AddTo(C_Fnv &sum, const T &object, const Fields<T> &fields)
{
    for (const S_Field<T> &field : fields) {
        if (field.use != USE_RULE)
            continue;
        uint32_t bits = 0;
        if (field.number)
            std::memcpy(&bits, &(object.*field.number), sizeof bits);
        else if (field.integer)
            bits = static_cast<uint32_t>(object.*field.integer);
        else if (field.flag)
            bits = object.*field.flag;
        sum.Add(bits);
    }
}

}  // namespace table_fields

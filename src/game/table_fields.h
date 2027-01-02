// (Port) Tables of named values: a struct and the list of its members with their keys in the file, for which the functions
// here check a layer (data_tables.h), take its values over and add them to a checksum. items.toml and materials.toml, which
// change tables of the original's, have code of their own.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "common/double_precision.h"
#include "common/fnv.h"
#include "common/toml_file.h"
#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/table_schema.h"
#include "game/table_values.h"

namespace table_fields {

enum E_Use {
    USE_LOOK,           // what this machine alone shows, or single player alone has
    USE_RULE,           // what the machines of a network game have to have alike
};

enum E_FieldKind {
    FIELD_FLOAT,
    FIELD_DOUBLE,       // (where the original multiplies by a double)
    FIELD_WHOLE,        // int or uint32_t
    FIELD_SPAN,         // S_Span
    FIELD_LIMITS,       // S_Limits
    FIELD_FLAG,
    FIELD_TEXT,
    FIELD_NAME,                                         // one of `names`: an int, its place there
    FIELD_LIST,         // any number of whole ones: std::vector<int>
    FIELD_NAMES,        // the same, in the file by their names: std::vector<int> of places in `names`
    FIELD_TEXTS,        // any number of texts: std::vector<std::string>
    FIELD_COLOR,        // uint32_t, in the file as 0xAARRGGBB
    FIELD_CHARS,        // a text in an array of characters, which ends with a 0
    FIELD_FLOATS,       // one number or up to `count` of them, the last one for all after it: std::vector<float>
    FIELD_WHOLES,       // the same of whole ones: std::vector<int>
};

// A member of T, or some of one kind one after the other.
template <class T> struct S_Field {
    const char *key = nullptr;
    E_FieldKind kind = FIELD_FLOAT;
    size_t count = 0;                                   // of an array; 0: a single value
    float smallest = 0.0f, largest = 0.0f;              // of numbers; the characters of a text; the fewest of FIELD_NAMES
    E_Use use = USE_LOOK;
    double scale = 1.0;                                 // of floats: the file's number times this is the member's
    bool rising = false;                                // of an array: none smaller than the one before
    std::vector<std::string> names;
    std::function<void *(T &)> place;                   // the (first) value's
};

template <class T> using Fields = std::vector<S_Field<T>>;

template <class M> constexpr E_FieldKind KindOf()
{
    if constexpr (std::is_same_v<M, float>)
        return FIELD_FLOAT;
    else if constexpr (std::is_same_v<M, double>)
        return FIELD_DOUBLE;
    else if constexpr (std::is_same_v<M, S_Span>)
        return FIELD_SPAN;
    else if constexpr (std::is_same_v<M, S_Limits>)
        return FIELD_LIMITS;
    else if constexpr (std::is_same_v<M, bool>)
        return FIELD_FLAG;
    else if constexpr (std::is_same_v<M, std::string>)
        return FIELD_TEXT;
    else if constexpr (std::is_same_v<M, std::vector<int>>)
        return FIELD_LIST;
    else if constexpr (std::is_same_v<M, std::vector<std::string>>)
        return FIELD_TEXTS;
    else
        return FIELD_WHOLE;
}

// A number, a whole number, or some of them, from `smallest` to `largest`.
template <class T, class M> S_Field<T> Field(const char *key, M T::*member, float smallest, float largest, E_Use use = USE_LOOK)
{
    using Value = std::remove_extent_t<M>;
    static_assert(std::is_same_v<Value, float> || std::is_same_v<Value, double> || std::is_same_v<Value, int> ||
                  std::is_same_v<Value, uint32_t> || std::is_same_v<M, S_Span> || std::is_same_v<M, S_Limits> ||
                  std::is_same_v<M, std::vector<int>>);
    S_Field<T> field;
    field.key = key;
    field.kind = KindOf<Value>();
    field.count = std::extent_v<M>;
    field.smallest = smallest;
    field.largest = largest;
    field.use = use;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
template <class T> S_Field<T> Flag(const char *key, bool T::*member, E_Use use = USE_LOOK)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_FLAG;
    field.use = use;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// (A file's name, or a server's: nothing that the machines of a network game need alike.) `least`: the fewest characters.
template <class T> S_Field<T> Text(const char *key, std::string T::*member, int least = 0, float most = 63.0f)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_TEXT;
    field.smallest = static_cast<float>(least);
    field.largest = most;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// (What only this machine shows.)
template <class T> S_Field<T> Color(const char *key, uint32_t T::*member)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_COLOR;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// Texts of one character at least, any number of them. (Files too.)
template <class T> S_Field<T> Texts(const char *key, std::vector<std::string> T::*member, float most = 63.0f)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_TEXTS;
    field.smallest = 1.0f;
    field.largest = most;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// One of `names`.
template <class T> S_Field<T> Name(const char *key, int T::*member, const std::vector<std::string> &names, E_Use use = USE_LOOK)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_NAME;
    field.use = use;
    field.names = names;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// Some of `names`, in any order, each once at most.
template <class T> S_Field<T> Names(const char *key, std::vector<int> T::*member, const std::vector<std::string> &names, E_Use use = USE_LOOK)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_NAMES;
    field.use = use;
    field.names = names;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}

// Two numbers, the second no smaller.
template <class T, class M> S_Field<T> Pair(const char *key, M (T::*member)[2], float smallest, float largest, E_Use use = USE_LOOK)
{
    S_Field<T> field = Field(key, member, smallest, largest, use);
    field.rising = true;
    return field;
}
// A number, or up to `most` of them: the last one counts for all after it.
template <class T, class M>
S_Field<T> List(const char *key, std::vector<M> T::*member, int most, float smallest, float largest, E_Use use = USE_LOOK)
{
    static_assert(std::is_same_v<M, float> || std::is_same_v<M, int>);
    S_Field<T> field;
    field.key = key;
    field.kind = std::is_same_v<M, float> ? FIELD_FLOATS : FIELD_WHOLES;
    field.count = static_cast<size_t>(most);
    field.smallest = smallest;
    field.largest = largest;
    field.use = use;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}

// Three floats, an S_vector.
template <class T, class V> S_Field<T> Vector(const char *key, V T::*member, float smallest, float largest, E_Use use = USE_LOOK)
{
    static_assert(sizeof(V) == 3 * sizeof(float) && std::is_same_v<decltype(V::x), float>);
    S_Field<T> field;
    field.key = key;
    field.count = 3;
    field.smallest = smallest;
    field.largest = largest;
    field.use = use;
    field.place = [member](T &object) -> void * { return &(object.*member); };
    return field;
}
// An angle or a turn: degrees in the file, radians in the member.
template <class T> S_Field<T> Angle(const char *key, float T::*member, float smallest, float largest, E_Use use = USE_LOOK)
{
    S_Field<T> field = Field(key, member, smallest, largest, use);
    field.scale = 0.017453292519943295;
    return field;
}
// (A record's text, in the original's files.)
template <class T, size_t N> S_Field<T> Chars(const char *key, char (T::*member)[N], int least = 0)
{
    S_Field<T> field;
    field.key = key;
    field.kind = FIELD_CHARS;
    field.count = N;
    field.smallest = static_cast<float>(least);
    field.largest = static_cast<float>(N - 1);
    field.place = [member](T &object) -> void * { return &(object.*member); };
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

// The place of a text in `names`; -1: none of them.
inline int NameNumber(const std::vector<std::string> &names, const toml_file::S_Value &value)
{
    for (size_t i = 0; value.kind == toml_file::TEXT && i < names.size(); ++i) {
        if (names[i] == value.text)
            return static_cast<int>(i);
    }
    return -1;
}

// Whether `value` is what the field takes; `wanted` says it.
template <class T> bool IsFieldValue(const S_Field<T> &field, const toml_file::S_Value &value, std::string &wanted)
{
    using namespace table_check;
    if (field.kind == FIELD_FLAG) {
        wanted = "true or false";
        return value.kind == toml_file::FLAG;
    }
    if (field.kind == FIELD_COLOR) {
        wanted = "a colour, as 0xFF000000: how solid it is, red, green, blue";
        return value.kind == toml_file::INTEGER && value.integer >= 0 && value.integer <= 0xFFFFFFFFll;
    }
    if (field.kind == FIELD_TEXT || field.kind == FIELD_CHARS) {
        wanted = "a text of " + (field.smallest > 0.0f ? NumberText(field.smallest) + " to " : std::string("at most ")) +
                 NumberText(field.largest) + " plain characters";
        return IsName(value, static_cast<size_t>(field.largest)) && value.text.size() >= static_cast<size_t>(field.smallest);
    }
    if (field.kind == FIELD_TEXTS) {
        wanted = "texts of " + NumberText(field.smallest) + " to " + NumberText(field.largest) + " plain characters, as [\"one\", \"two\"]";
        return value.kind == toml_file::ARRAY && std::all_of(value.elements.begin(), value.elements.end(), [&](const toml_file::S_Value &one) {
                   return IsName(one, static_cast<size_t>(field.largest)) && one.text.size() >= static_cast<size_t>(field.smallest);
               });
    }
    if (field.kind == FIELD_NAME || field.kind == FIELD_NAMES) {
        wanted = field.kind == FIELD_NAME ? "one of these:" : field.smallest > 0.0f ? "one or more of these, each once:" : "some of these, each once:";
        for (const std::string &name : field.names)
            wanted += (&name == &field.names.front() ? " \"" : ", \"") + name + "\"";
        if (field.kind == FIELD_NAME)
            return NameNumber(field.names, value) >= 0;
        std::vector<bool> used(field.names.size());
        return value.kind == toml_file::ARRAY && value.elements.size() >= static_cast<size_t>(field.smallest) &&
               std::all_of(value.elements.begin(), value.elements.end(), [&](const toml_file::S_Value &one) {
                   const int number = NameNumber(field.names, one);
                   if (number < 0 || used[static_cast<size_t>(number)])
                       return false;
                   used[static_cast<size_t>(number)] = true;
                   return true;
               });
    }
    const std::string range = " from " + NumberText(field.smallest) + " to " + NumberText(field.largest);
    const bool whole = field.kind == FIELD_WHOLE || field.kind == FIELD_LIST || field.kind == FIELD_LIMITS ||
                       field.kind == FIELD_WHOLES;
    const auto isRight = [&](const toml_file::S_Value &one) {
        return (!whole || one.kind == toml_file::INTEGER) && IsNumberIn(one, field.smallest, field.largest);
    };
    if (field.kind == FIELD_SPAN) {
        wanted = "two numbers" + range + ", the second no smaller, as [1, 2]";
        return value.kind == toml_file::ARRAY && value.elements.size() == 2 && isRight(value.elements[0]) && isRight(value.elements[1]) &&
               value.elements[0].number <= value.elements[1].number;
    }
    if (field.kind == FIELD_LIMITS) {
        wanted = "two whole numbers" + range + ", the second larger, as [1, 2]";
        return value.kind == toml_file::ARRAY && value.elements.size() == 2 && isRight(value.elements[0]) && isRight(value.elements[1]) &&
               value.elements[0].integer < value.elements[1].integer;
    }
    if (field.kind == FIELD_FLOATS || field.kind == FIELD_WHOLES) {
        wanted = (whole ? "a whole number" : "a number") + range + ", or up to " + std::to_string(field.count) + " of them, as [1, 2]";
        return value.kind != toml_file::ARRAY ? isRight(value)
                                              : !value.elements.empty() && value.elements.size() <= field.count &&
                                                    std::all_of(value.elements.begin(), value.elements.end(), isRight);
    }
    if (field.kind != FIELD_LIST && field.count == 0) {
        wanted = (whole ? "a whole number" : "a number") + range;
        return isRight(value);
    }
    static const char *const COUNTS[] = {"", "one ", "two ", "three ", "four ", "five ", "six ", "seven "};
    static_assert(sizeof COUNTS / sizeof *COUNTS == 8);
    const size_t count = field.kind == FIELD_LIST ? value.elements.size() : field.count;
    std::string example = "1";
    for (size_t i = 2; i <= (field.kind == FIELD_LIST ? 3 : field.count); ++i)
        example += ", " + std::to_string(i);
    wanted = std::string(field.count < 8 ? COUNTS[field.count] : "") + (whole ? "whole numbers" : "numbers") + range + (field.rising ? ", none smaller than the one before" : "") + ", as [" + example + "]";
    return value.kind == toml_file::ARRAY && value.elements.size() == count &&
           std::all_of(value.elements.begin(), value.elements.end(), isRight) &&
           (!field.rising || std::is_sorted(value.elements.begin(), value.elements.end(),
                                            [](const toml_file::S_Value &a, const toml_file::S_Value &b) { return a.number < b.number; }));
}

// What a table has besides its fields: whether `key` is known to it, and its value right (else it has been said).
enum E_Other { OTHER_UNKNOWN, OTHER_WRONG, OTHER_RIGHT };
using OtherCheck = std::function<E_Other(const std::string &key, toml_file::S_Value &value, const std::string &name)>;

// Takes what is not right out of `table`; false when it is none.
template <class T>
bool Check(toml_file::S_Value &table, const std::string &name, const Fields<T> &fields, table_check::Problems &problems,
           const OtherCheck &other = nullptr)
{
    if (!table_check::IsTable(table, name, problems))
        return false;
    table_check::Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
        std::string wanted;
        if (const S_Field<T> *field = Find(fields, key))
            return table_check::IsRight(IsFieldValue(*field, value, wanted), value, name + "." + key, wanted, problems);
        const E_Other found = other ? other(key, value, name + "." + key) : OTHER_UNKNOWN;
        if (found != OTHER_UNKNOWN)
            return found == OTHER_RIGHT;
        table_check::Say(problems, value, name + "." + key, "is not known");
        return false;
    });
    return true;
}

// Takes the values of the (checked) table, null for none, over; the others stay. (What is no field is for who checked it.)
template <class T> void Apply(T &object, const toml_file::S_Value *table, const Fields<T> &fields)
{
    if (!table)
        return;
    for (const toml_file::S_Entry &entry : table->entries) {
        const S_Field<T> *const found = Find(fields, entry.key);
        if (!found)
            continue;
        const S_Field<T> &field = *found;
        const toml_file::S_Value &value = entry.value;
        void *const place = field.place(object);
        if (field.kind == FIELD_FLAG) {
            *static_cast<bool *>(place) = value.flag;
        } else if (field.kind == FIELD_COLOR) {
            *static_cast<uint32_t *>(place) = static_cast<uint32_t>(value.integer);
        } else if (field.kind == FIELD_TEXT) {
            *static_cast<std::string *>(place) = value.text;
        } else if (field.kind == FIELD_CHARS) {
            std::memset(place, 0, field.count);
            std::memcpy(place, value.text.data(), std::min(value.text.size(), field.count - 1));
        } else if (field.kind == FIELD_TEXTS) {
            std::vector<std::string> &list = *static_cast<std::vector<std::string> *>(place);
            list.clear();
            for (const toml_file::S_Value &one : value.elements)
                list.push_back(one.text);
        } else if (field.kind == FIELD_SPAN) {
            const double from = value.elements[0].number;
            *static_cast<S_Span *>(place) = {static_cast<float>(from), static_cast<float>(value.elements[1].number - from)};
        } else if (field.kind == FIELD_LIMITS) {
            *static_cast<S_Limits *>(place) = {static_cast<int>(value.elements[0].integer), static_cast<int>(value.elements[1].integer)};
        } else if (field.kind == FIELD_NAME) {
            *static_cast<int *>(place) = NameNumber(field.names, value);
        } else if (field.kind == FIELD_LIST || field.kind == FIELD_NAMES) {
            std::vector<int> &list = *static_cast<std::vector<int> *>(place);
            list.clear();
            for (const toml_file::S_Value &one : value.elements)
                list.push_back(field.kind == FIELD_LIST ? static_cast<int>(one.integer) : NameNumber(field.names, one));
        } else if (field.kind == FIELD_FLOATS || field.kind == FIELD_WHOLES) {
            const std::vector<toml_file::S_Value> alone(value.kind == toml_file::ARRAY ? 0 : 1, value);
            const std::vector<toml_file::S_Value> &all = alone.empty() ? value.elements : alone;
            if (field.kind == FIELD_FLOATS) {
                std::vector<float> &list = *static_cast<std::vector<float> *>(place);
                list.clear();
                for (const toml_file::S_Value &one : all)
                    list.push_back(static_cast<float>(one.number * field.scale));
            } else {
                std::vector<int> &list = *static_cast<std::vector<int> *>(place);
                list.clear();
                for (const toml_file::S_Value &one : all)
                    list.push_back(static_cast<int>(one.integer));
            }
        } else {
            for (size_t i = 0; i < std::max<size_t>(field.count, 1); ++i) {
                const toml_file::S_Value &one = field.count ? value.elements[i] : value;
                if (field.kind == FIELD_FLOAT)
                    static_cast<float *>(place)[i] = static_cast<float>(one.number * field.scale);
                else if (field.kind == FIELD_DOUBLE)
                    static_cast<double *>(place)[i] = one.number;
                else
                    static_cast<int *>(place)[i] = static_cast<int>(one.integer);
            }
        }
    }
}

// The fields' values of `from` into `to`. (Numbers, flags and arrays of characters alone.)
template <class T> void CopyFields(T &to, const T &from, const Fields<T> &fields)
{
    for (const S_Field<T> &field : fields) {
        const size_t size = field.kind == FIELD_FLAG ? sizeof(bool) : field.kind == FIELD_DOUBLE ? sizeof(double) : field.kind == FIELD_CHARS ? 1 : 4;
        std::memcpy(field.place(to), field.place(const_cast<T &>(from)), size * std::max<size_t>(field.count, 1));
    }
}

// Adds the values of USE_RULE.
template <class T> void AddTo(C_Fnv &sum, const T &object, const Fields<T> &fields)
{
    for (const S_Field<T> &field : fields) {
        if (field.use != USE_RULE)
            continue;
        const void *const place = field.place(const_cast<T &>(object));
        if (field.kind == FIELD_FLAG) {
            sum.Add(static_cast<uint32_t>(*static_cast<const bool *>(place)));
        } else if (field.kind == FIELD_TEXT) {
            for (const char c : *static_cast<const std::string *>(place) + '\0')
                sum.Add(static_cast<uint32_t>(static_cast<unsigned char>(c)));
        } else if (field.kind == FIELD_TEXTS) {
            // (None is of a rule: see Texts.)
        } else if (field.kind == FIELD_CHARS) {
            // (Nor of these.)
        } else if (field.kind == FIELD_FLOATS) {
            const std::vector<float> &list = *static_cast<const std::vector<float> *>(place);
            sum.Add(static_cast<uint32_t>(list.size()));
            for (const float one : list) {
                uint32_t bits;
                std::memcpy(&bits, &one, sizeof bits);
                sum.Add(bits);
            }
        } else if (field.kind == FIELD_LIST || field.kind == FIELD_NAMES || field.kind == FIELD_WHOLES) {
            const std::vector<int> &list = *static_cast<const std::vector<int> *>(place);
            sum.Add(static_cast<uint32_t>(list.size()));
            for (const int one : list)
                sum.Add(static_cast<uint32_t>(one));
        } else if (field.kind == FIELD_SPAN) {
            sum.Add(place, sizeof(S_Span));
        } else if (field.kind == FIELD_LIMITS) {
            sum.Add(place, sizeof(S_Limits));
        } else {
            // (Floats and whole numbers have 32 bits, doubles two times as many.)
            const size_t words = std::max<size_t>(field.count, 1) * (field.kind == FIELD_DOUBLE ? 2 : 1);
            for (size_t i = 0; i < words; ++i) {
                uint32_t bits;
                std::memcpy(&bits, static_cast<const char *>(place) + i * sizeof bits, sizeof bits);
                sum.Add(bits);
            }
        }
    }
}

// The file's tables: `check(name, table)` for those it knows, which says what is wrong; false for others.
template <class F> void CheckTables(toml_file::S_Value &layer, table_check::Problems &problems, F check)
{
    table_check::Keep(layer, [&](const std::string &key, toml_file::S_Value &value) {
        if (check(key, value))
            return value.kind == toml_file::TABLE;
        table_check::Say(problems, value, key, "is not known");
        return false;
    });
}

// A table of numbered ones, from `first` up to `limit`, each with `fields`.
template <class T>
void CheckNumbered(toml_file::S_Value &table, const std::string &name, int first, int limit, const Fields<T> &fields,
                   table_check::Problems &problems, const OtherCheck &other = nullptr)
{
    if (!table_check::IsTable(table, name, problems))
        return;
    table_check::Keep(table, [&](const std::string &key, toml_file::S_Value &value) {
        if (table_check::EntryNumber(key, limit) >= first)
            return Check(value, name + "." + key, fields, problems, other);
        table_check::Say(problems, value, name + "." + key, "is not known");
        return false;
    });
}

// A file with a table for each of a struct's structs. Its namespace has ForEach(T &, section), which calls
// `section(name, struct, fields)` for each; those of a group have its name and a dot before theirs.
template <class T> void CheckFile(toml_file::S_Value &layer, table_check::Problems &problems)
{
    T names;
    // Checks `value` as the table `wanted`; false: there is none of that name.
    const auto check = [&](const std::string &wanted, toml_file::S_Value &value) {
        bool known = false;
        ForEach(names, [&](const std::string &name, auto &, const auto &fields) {
            if (name != wanted)
                return;
            Check(value, name, fields, problems);
            known = true;
        });
        return known;
    };
    CheckTables(layer, problems, [&](const std::string &key, toml_file::S_Value &table) {
        if (check(key, table))
            return true;
        bool group = false;
        ForEach(names, [&](const std::string &name, auto &, const auto &) { group = group || name.compare(0, key.size() + 1, key + ".") == 0; });
        if (!group || !table_check::IsTable(table, key, problems))
            return group;
        table_check::Keep(table, [&](const std::string &part, toml_file::S_Value &value) {
            const std::string name = key + "." + part;
            if (check(name, value))
                return value.kind == toml_file::TABLE;
            table_check::Say(problems, value, name, "is not known");
            return false;
        });
        return true;
    });
}

template <class T> void ReadFile(const char *file, T &table, table_check::Problems &problems)
{
    const toml_file::S_Value values = data_tables::Read(file, &CheckFile<T>, problems);
    ForEach(table, [&](const std::string &name, auto &object, const auto &fields) {
        const size_t dot = name.find('.');
        const toml_file::S_Value *entry = values.Find(name.substr(0, dot));
        if (entry && dot != std::string::npos)
            entry = entry->Find(name.substr(dot + 1));
        Apply(object, entry, fields);
    });
}

// What the field takes, for hd2mod (table_schema.h): the same as IsFieldValue finds right.
template <class T> table_schema::S_Field DescribeField(const S_Field<T> &field)
{
    table_schema::S_Field about;
    about.key = field.key;
    about.rule = field.use == USE_RULE;
    about.limited = true;
    about.smallest = field.smallest;
    about.largest = field.largest;
    const auto list = [&about](table_schema::E_Type type, size_t fewest, size_t most, table_schema::E_Order order) {
        about.type = type;
        about.list = true;
        about.fewest = fewest;
        about.most = most;
        about.order = order;
    };
    switch (field.kind) {
    case FIELD_FLAG:
        about.type = table_schema::FLAG;
        about.limited = false;
        break;
    case FIELD_COLOR:
        about.type = table_schema::COLOR;
        about.limited = false;
        break;
    case FIELD_TEXT:
    case FIELD_CHARS:
        about.type = table_schema::TEXT;
        about.plain = true;
        break;
    case FIELD_TEXTS:
        list(table_schema::TEXT, 0, 0, table_schema::ANY_ORDER);
        about.plain = true;
        break;
    case FIELD_NAME:
        about.type = table_schema::NAME;
        about.names = field.names;
        about.limited = false;
        break;
    case FIELD_NAMES:
        list(table_schema::NAME, static_cast<size_t>(field.smallest), field.names.size(), table_schema::DISTINCT);
        about.names = field.names;
        about.limited = false;
        break;
    case FIELD_SPAN:
        list(table_schema::NUMBER, 2, 2, table_schema::NOT_FALLING);
        break;
    case FIELD_LIMITS:
        list(table_schema::WHOLE, 2, 2, table_schema::RISING);
        break;
    case FIELD_LIST:
        list(table_schema::WHOLE, 0, 0, field.rising ? table_schema::NOT_FALLING : table_schema::ANY_ORDER);
        break;
    case FIELD_FLOATS:
    case FIELD_WHOLES:
        list(field.kind == FIELD_FLOATS ? table_schema::NUMBER : table_schema::WHOLE, 1, field.count, table_schema::ANY_ORDER);
        about.single = true;
        break;
    case FIELD_FLOAT:
    case FIELD_DOUBLE:
    case FIELD_WHOLE:
        about.type = field.kind == FIELD_WHOLE ? table_schema::WHOLE : table_schema::NUMBER;
        if (field.count)
            list(about.type, field.count, field.count, field.rising ? table_schema::NOT_FALLING : table_schema::ANY_ORDER);
        break;
    }
    return about;
}

// The table that ReadFile reads from `file`.
template <class T> void DescribeFile(const char *file, table_schema::S_Schema &schema)
{
    table_schema::S_Table about;
    about.name = file;
    const auto table = std::make_unique<T>();
    ForEach(*table, [&about](const std::string &name, auto &, const auto &fields) {
        table_schema::S_Node node;
        node.path = name;
        for (const auto &field : fields)
            node.fields.push_back(DescribeField(field));
        about.nodes.push_back(std::move(node));
    });
    schema.tables.push_back(std::move(about));
}

// Adds the struct's values of USE_RULE.
template <class T> void AddRules(C_Fnv &sum, const T &table)
{
    ForEach(const_cast<T &>(table), [&](const std::string &, const auto &object, const auto &fields) { AddTo(sum, object, fields); });
}

// The tables that have been read, as the functions that read them again (C_Table::Reload).
inline std::vector<void (*)()> &ReadTables()
{
    static std::vector<void (*)()> tables;
    return tables;
}

// A table, read once, and again when the player asks for it (table_reload.h).
template <class T, void (*READ)(T &, table_check::Problems &)> class C_Table {
public:
    static const T &Get()
    {
        if (!Place()) {
            const C_DoublePrecision precision;          // (spans, angles: the same on every machine)
            auto table = std::make_unique<T>();
            table_check::Problems problems;
            READ(*table, problems);
            data_tables::Report(problems);
            Place() = std::move(table);
            if (std::find(ReadTables().begin(), ReadTables().end(), &Reload) == ReadTables().end())
                ReadTables().push_back(&Reload);
        }
        return *Place();
    }
    static void Reload()
    {
        if (!Place())
            return;
        // (The old one stays: something may have a reference to it or a text of it.)
        static std::vector<std::unique_ptr<T>> old;
        old.push_back(std::move(Place()));
        Get();
    }
    static void Forget() { Place().reset(); }

private:
    static std::unique_ptr<T> &Place()
    {
        static std::unique_ptr<T> table;
        return table;
    }
};

}  // namespace table_fields

// (Port) TOML files (https://toml.io) as a tree of values that know the file and the line they are from. The parser is
// toml++ (third_party/tomlplusplus), which toml_file.cpp alone includes.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace toml_file {

enum E_Kind {
    TABLE,
    ARRAY,
    TEXT,
    INTEGER,
    NUMBER,
    FLAG,
    OTHER,              // a date or a time: nothing uses them
};

struct S_Entry;

struct S_Value {
    E_Kind kind = TABLE;
    std::string text;                           // UTF-8
    int64_t integer = 0;
    double number = 0.0;                        // (an integer's value too)
    bool flag = false;
    std::vector<S_Value> elements;              // an array's
    std::vector<S_Entry> entries;               // a table's, by key
    std::shared_ptr<const std::string> file;    // null: made by the code
    int line = 0;

    const S_Value *Find(const std::string &key) const;
    S_Value *Find(const std::string &key);
    // "<file>, line <n>"
    std::string Place() const;
};

struct S_Entry {
    std::string key;
    S_Value value;
};

// `text` as a table; false and what is wrong, with its place, when it is not TOML.
bool Parse(const std::string &text, const std::string &file, S_Value &table, std::string &error);

// Puts `over`'s values into `table`: a table in both is merged in the same way, anything else takes the place of what
// was there.
void Merge(S_Value &table, S_Value &&over);

// The same value: numbers by what they are worth (1 and 1.0), a table's entries in any order.
bool Same(const S_Value &first, const S_Value &second);

// Takes the values out of `table` that `from` has the same, and the tables in it that are empty then.
void RemoveSame(S_Value &table, const S_Value &from);

}  // namespace toml_file

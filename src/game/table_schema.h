// (Port) What the port's tables can have, as data: "hd2mod schema" writes it for programs that edit the tables, such as the
// mod editor. Each table's own file describes it from the lists of keys that its check uses, so the two are the same. The
// game itself calls nothing of it.
//
// A path is as in entry_names.cpp: the keys with dots between them, * for any. What a check says beside the lists, such as
// that one value needs another, is not described: "hd2mod check" has the last word.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace table_schema {

enum E_Type {
    FLAG,
    WHOLE,              // a whole number of 32 bits; with `numbers` also one of the names, which stand for these
    NUMBER,             // that a float holds
    TEXT,
    NAME,               // one of the names
    COLOR,              // 0xAARRGGBB
    ITEM_TEXT,          // items.toml's `text`: a text's number, a name, or a table of names by language
};
enum E_Order { ANY_ORDER, NOT_FALLING, RISING, DISTINCT };

struct S_Field {
    std::string key;
    E_Type type = FLAG;
    bool rule = false;                                  // the players of a network game need the same
    bool limited = false;                               // the numbers, or a text's characters, are `smallest` to `largest`
    float smallest = 0.0f, largest = 0.0f;
    bool plain = false;                                 // a text of plain characters alone
    std::vector<std::string> names;
    std::vector<int> numbers;
    // A list of such values; one of them without a list is right too with `single`.
    bool list = false, single = false;
    size_t fewest = 0, most = 0;                        // 0: any number
    E_Order order = ANY_ORDER;
    // Where the original's table has it, from the start of the node's part, and as what; null: it has not.
    const char *stored = nullptr;
    int offset = 0;
    float start = 0.0f;                                 // a new entry's value
};

// The keys of the tables at a path. Several can have the same one: then an entry has those whose condition is met.
struct S_Node {
    std::string path;
    std::string condition, value;                       // the entry's key `condition` is, or has in it, this; empty: always
    std::vector<S_Field> fields;
    // The part of the original's record that the fields' offsets are from: "record" the whole, "component" and "type" what
    // the record has of that number. Null: the original has none of it.
    const char *part = nullptr;
    int number = 0, size = 0;                           // size: of a component
};

// The entries of a section, when they are not all known by their keys alone.
struct S_Entries {
    std::string path;                                   // "items.*"
    std::vector<std::string> names;                     // what they can be called, or
    int limit = 0;                                      // the numbers 0 to below this
    std::string newBy;                                  // what a new one has to have; empty: there are no new ones
};

struct S_Table {
    std::string name;
    std::vector<S_Entries> entries;
    std::vector<S_Node> nodes;
};
struct S_Schema {
    std::vector<S_Table> tables;
};

}  // namespace table_schema

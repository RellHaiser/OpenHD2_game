// (Port) The item table as the game reads it: Tables\items.sav's records, changed by the items.toml files
// (docs/Data_Tables.md), and with what items.sav has no room for. No engine and no files here: the items module
// (items_module.cpp) makes the definitions of it.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "common/toml_file.h"
#include "game/item_defs.h"

// Tables\items.sav: 500 slots; a slot is an int (0 = empty) or 508 bytes (the int, the
// record type, the definition's 500-byte stream). What follows them is no items (the original's
// tool filled the file up). The item types after these are only in items.toml.
constexpr int ITEMS_TABLE_SIZE = 0x3D860;
constexpr int ITEMS_TABLE_SLOTS = 500;
constexpr int ITEM_SLOT_SIZE = 508;
constexpr int ITEM_RECORD_HEADER = 8;
constexpr int ITEM_RECORD_STREAM = 500;
// The number of the text that is an item's name in items.toml itself, from here on by item type: no text file has them, nor
// the campaign packs (FIRST_PACK_TEXT).
constexpr int FIRST_ITEM_TEXT = 0x20000000;

namespace table_schema {
struct S_Schema;
}

struct S_ItemRecord {
    bool present = false;
    int type = ITEM_AMMO;                               // E_ItemRecordType
    std::vector<uint8_t> stream;                        // ITEM_RECORD_STREAM bytes (present)
    S_ItemRules rules;
    // The name that items.toml has itself, in UTF-8: by language, "" for all of them. None: the text of the stream's number.
    std::map<std::string, std::string> names;
};

// By item type: ITEMS_TABLE_SLOTS of them, or as many as the highest type of items.toml needs.
using ItemTable = std::vector<S_ItemRecord>;

// items.sav's records, without any rules of the port's.
ItemTable ReadItemTable(const uint8_t *data, size_t size);

// Takes what items.toml does not have, and values that are not what they should be, out of a file's `layer`; each is said
// in `problems`.
void CheckItemLayer(toml_file::S_Value &layer, std::vector<std::string> &problems);
// Changes `table` by the files' values together (checked), and makes it longer for the types it is too short for. What does
// not fit an item is said and left out.
void ApplyItemLayers(ItemTable &table, const toml_file::S_Value &values, std::vector<std::string> &problems);

// The name of an item that has names (of its own) in a language, by its folder in Text: that language's, else the English
// one, else any.
std::string ItemName(const S_ItemRecord &record, const std::string &language);

// A number for all that must be the same on the machines of a network game.
uint32_t ItemTableChecksum(const ItemTable &table);

// What items.toml can have (table_schema.h), for hd2mod.
void DescribeItems(table_schema::S_Schema &schema);

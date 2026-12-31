// What the converters (convert_*.cpp) have in common: the original's tables as bytes and chunks, and their values as TOML.
#pragma once

#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Ends a command, with what is wrong.
struct S_Stop {
    std::string what;
};

using Problems = std::vector<std::string>;
using Bytes = std::string_view;

// --- bytes ---------------------------------------------------------------------------------------------------------

// `size` bytes from `at` on, or those that there are.
Bytes Part(Bytes data, size_t at, size_t size = Bytes::npos);
// The bytes before the first NUL.
Bytes UpToNul(Bytes data);
// The value at `at`, which has to be there.
template <class T> T Get(Bytes data, size_t at = 0)
{
    if (at > data.size() || data.size() - at < sizeof(T))
        throw S_Stop{"the file ends too early"};
    T value;
    std::memcpy(&value, data.data() + at, sizeof value);
    return value;
}
// The same, or `none` when it is not whole.
template <class T> T GetOr(Bytes data, T none)
{
    return data.size() < sizeof(T) ? none : Get<T>(data);
}
std::string Hex(uint32_t number);                       // "0x1f"

// The chunks of the original's tables (src/common/chunk.h) that follow each other in `data`.
struct S_Chunk {
    int id;
    Bytes content;
};
std::vector<S_Chunk> Chunks(Bytes data, const std::string &where, Problems &problems);
// The last one of an id; empty when there is none.
Bytes FindChunk(const std::vector<S_Chunk> &chunks, int id);
bool HasChunk(const std::vector<S_Chunk> &chunks, int id);

// --- values as TOML ------------------------------------------------------------------------------------------------

// The shortest text that is the same number again.
std::string DoubleText(double value);
std::string NumberText(float value);
// A number of degrees that the game makes these radians of (table_fields.h's Angle).
std::string DegreesText(float value);
inline std::string FlagText(bool value) { return value ? "true" : "false"; }
// A text, given in UTF-8, between quotes.
std::string Quoted(const std::string &text);
// A key, between quotes when it needs them.
std::string TomlKey(const std::string &key);
// The bytes of a name for people, in a Windows code page: 1250 or 1252.
std::string NoteText(Bytes text, int codePage);
// A name that has other bytes than those of a file's, which are in ASCII.
bool IsPlain(Bytes name);
// "[a, b]"
std::string ListText(const std::vector<std::string> &values);
// A file's name of at most 63 plain characters, empty when it is another one, which is said.
std::string FileText(Bytes data, const std::string &where, Problems &problems);

// A value as TOML, or a table of them. In their order; what is compared are the texts.
struct S_Entry;
struct S_Values {
    std::vector<S_Entry> entries;

    const S_Entry *Find(const std::string &key) const;
    S_Entry *Find(const std::string &key);
    bool Has(const std::string &key) const { return Find(key) != nullptr; }
    // The text of a key, empty without one.
    std::string Text(const std::string &key) const;
    void Set(const std::string &key, const std::string &text);
    S_Values &Table(const std::string &key);            // made when there is none
    void Remove(const std::string &key);
    void Add(const S_Values &other);                    // its values too, in the place of the same ones
    bool operator==(const S_Values &other) const;       // in any order
    bool operator!=(const S_Values &other) const { return !(*this == other); }
};
struct S_Entry {
    std::string key;
    std::string text;
    bool isTable = false;
    S_Values table;
};

// A file's parts: [a.b] and its values.
struct S_Section {
    std::vector<std::string> path;
    S_Values values;
};
using Sections = std::vector<S_Section>;

// The original's files, by their names in small letters ("items.sav").
using Files = std::map<std::string, std::string>;

// What a converter makes of them.
struct S_Converted {
    Sections sections;
    Problems problems;
    std::string what;                                   // "items"
    size_t count = 0;                                   // how many of them
};

// The TOML of the sections, below a comment. It is read again and compared, and stops when it is not the same.
std::string TomlText(const Sections &sections, const std::string &title, size_t *count = nullptr);
// The sections of a table and of the tables in it.
void AddSections(Sections &sections, const std::vector<std::string> &path, const S_Values &values);

// --- tables of numbered records, as particles.toml's -----------------------------------------------------------------

enum E_FieldKind { FIELD_FLOAT, FIELD_INT, FIELD_BOOL, FIELD_DEGREES, FIELD_VECTOR };
struct S_Field {
    const char *key;
    E_FieldKind kind;
    double smallest, largest;
    const char *without;                                // what it is without a value, or with a wrong one
};
// The values of `data`, one after the other.
void ReadFields(S_Values &values, Bytes data, const S_Field *fields, size_t count, const std::string &where, Problems &problems);
template <size_t N> void ReadFields(S_Values &values, Bytes data, const S_Field (&fields)[N], const std::string &where, Problems &problems)
{
    ReadFields(values, data, fields, N, where, problems);
}

// The records by their numbers.
using Records = std::map<int, S_Values>;
struct S_RecordRules {
    const char *nameKey = nullptr;                      // one of another name is another record, of which nothing stays
    S_Values gone;                                      // what an entry of these tables is that is not there any more
    const char *newName = nullptr;                      // records without names: what a new one is called
};
// What makes `values` of `old`.
S_Values Difference(const S_Values &values, const S_Values &old, const S_Values &gone, const std::string &within = "");
// The sections of the records, or of what is different from `base`'s.
Sections RecordSections(const std::string &table, const Records &records, const Records *base, const S_RecordRules &rules, Problems &problems);
size_t CountRecords(const Sections &sections);          // how many there is something of

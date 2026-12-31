// The original's tables as TOML (see table_text.h).
#include "table_text.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

#include "common/toml_file.h"

namespace {

constexpr size_t CHUNK_HEADER = 6;                      // its id and its size, which counts the header too
constexpr double DEGREES = 0.017453292519943295;        // table_fields.h's

// Windows-1250's and 1252's characters from 0x80 on; 0: none.
const uint16_t CODE_PAGE_1250[128] = {
    0x20AC, 0, 0x201A, 0, 0x201E, 0x2026, 0x2020, 0x2021, 0, 0x2030, 0x0160, 0x2039,
    0x015A, 0x0164, 0x017D, 0x0179, 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0, 0x2122, 0x0161, 0x203A, 0x015B, 0x0165, 0x017E, 0x017A, 0x00A0, 0x02C7, 0x02D8, 0x0141,
    0x00A4, 0x0104, 0x00A6, 0x00A7, 0x00A8, 0x00A9, 0x015E, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x017B,
    0x00B0, 0x00B1, 0x02DB, 0x0142, 0x00B4, 0x00B5, 0x00B6, 0x00B7, 0x00B8, 0x0105, 0x015F, 0x00BB,
    0x013D, 0x02DD, 0x013E, 0x017C, 0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E, 0x0110, 0x0143, 0x0147, 0x00D3,
    0x00D4, 0x0150, 0x00D6, 0x00D7, 0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
    0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7, 0x010D, 0x00E9, 0x0119, 0x00EB,
    0x011B, 0x00ED, 0x00EE, 0x010F, 0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
    0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9,
};
// (From 0xA0 on 1252 is Unicode.)
const uint16_t CODE_PAGE_1252[32] = {
    0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
    0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178,
};

void AddUtf8(std::string &text, uint32_t code)
{
    if (code < 0x80) {
        text += static_cast<char>(code);
    } else if (code < 0x800) {
        text += static_cast<char>(0xC0 | code >> 6);
        text += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        text += static_cast<char>(0xE0 | code >> 12);
        text += static_cast<char>(0x80 | (code >> 6 & 0x3F));
        text += static_cast<char>(0x80 | (code & 0x3F));
    }
}

// Two names, as TOML, that the game sees as the same: it leaves out the characters that are not plain.
bool SameName(const std::string &name, const std::string &other)
{
    const auto plain = [](std::string text) {
        text.erase(std::remove_if(text.begin(), text.end(), [](char c) { return static_cast<unsigned char>(c) >= 0x80; }), text.end());
        return text;
    };
    return plain(name) == plain(other);
}

size_t CountValues(const toml_file::S_Value &value)
{
    if (value.kind != toml_file::TABLE)
        return 1;
    size_t count = 0;
    for (const toml_file::S_Entry &entry : value.entries)
        count += CountValues(entry.value);
    return count;
}

}  // namespace

Bytes Part(Bytes data, size_t at, size_t size) { return at >= data.size() ? Bytes() : data.substr(at, size); }
Bytes UpToNul(Bytes data) { return data.substr(0, data.find('\0')); }

std::string Hex(uint32_t number)
{
    char text[16];
    std::snprintf(text, sizeof text, "0x%x", number);
    return text;
}

std::vector<S_Chunk> Chunks(Bytes data, const std::string &where, Problems &problems)
{
    std::vector<S_Chunk> chunks;
    for (size_t at = 0; at < data.size();) {
        const size_t left = data.size() - at;
        const uint32_t size = left >= CHUNK_HEADER ? Get<uint32_t>(data, at + 2) : 0;
        if (size < CHUNK_HEADER || size > left) {
            problems.push_back(where + " ends within a chunk: its last " + std::to_string(left) + " bytes are left out");
            break;
        }
        chunks.push_back({Get<uint16_t>(data, at), data.substr(at + CHUNK_HEADER, size - CHUNK_HEADER)});
        at += size;
    }
    return chunks;
}

Bytes FindChunk(const std::vector<S_Chunk> &chunks, int id)
{
    const auto found = std::find_if(chunks.rbegin(), chunks.rend(), [id](const S_Chunk &chunk) { return chunk.id == id; });
    return found == chunks.rend() ? Bytes() : found->content;
}

bool HasChunk(const std::vector<S_Chunk> &chunks, int id)
{
    return std::any_of(chunks.begin(), chunks.end(), [id](const S_Chunk &chunk) { return chunk.id == id; });
}

std::string DoubleText(double value)
{
    if (value == 0.0)
        return std::signbit(value) ? "-0.0" : "0.0";
    char text[40];
    int digits = 1;
    for (; digits < 17; ++digits) {
        std::snprintf(text, sizeof text, "%.*e", digits - 1, value);
        const volatile double again = std::strtod(text, nullptr);
        if (again == value)
            break;
    }
    std::snprintf(text, sizeof text, "%.*e", digits - 1, value);
    // The digits, and the place of the point after the first `whole` of them.
    std::string number;
    const char *at = text;
    const std::string sign = *at == '-' ? (++at, "-") : "";
    for (; *at != 'e'; ++at) {
        if (*at >= '0' && *at <= '9')
            number += *at;
    }
    const int exponent = std::atoi(at + 1);
    if (exponent < -4 || exponent >= 16) {
        std::snprintf(text, sizeof text, "e%c%02d", exponent < 0 ? '-' : '+', std::abs(exponent));
        return sign + number.substr(0, 1) + (number.size() > 1 ? "." + number.substr(1) : "") + text;
    }
    if (exponent < 0)
        return sign + "0." + std::string(static_cast<size_t>(-exponent - 1), '0') + number;
    const size_t whole = static_cast<size_t>(exponent) + 1;
    if (number.size() <= whole)
        return sign + number + std::string(whole - number.size(), '0') + ".0";
    return sign + number.substr(0, whole) + "." + number.substr(whole);
}

std::string NumberText(float value)
{
    char text[40];
    double number = 0.0;
    for (int digits = 1; digits <= 9; ++digits) {
        std::snprintf(text, sizeof text, "%.*g", digits, static_cast<double>(value));
        number = std::strtod(text, nullptr);
        const float again = static_cast<float>(number);
        if (std::memcmp(&again, &value, sizeof again) == 0)
            break;
    }
    return DoubleText(number);
}

std::string DegreesText(float value)
{
    const volatile double degrees = static_cast<double>(value) / DEGREES;
    char text[40];
    for (int digits = 1; digits <= 17; ++digits) {
        std::snprintf(text, sizeof text, "%.*g", digits, degrees);
        const double number = std::strtod(text, nullptr);
        const volatile double radians = number * DEGREES;
        const float again = static_cast<float>(radians);
        if (std::memcmp(&again, &value, sizeof again) == 0 || (number == 0.0 && value == 0.0f))
            return DoubleText(number);
    }
    return DoubleText(degrees);
}

std::string Quoted(const std::string &text)
{
    std::string quoted = "\"";
    for (const char c : text) {
        const auto code = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            quoted += '\\';
            quoted += c;
        } else if (c == '\n' || c == '\r' || c == '\t' || c == '\b' || c == '\f') {
            quoted += '\\';
            quoted += c == '\n' ? 'n' : c == '\r' ? 'r' : c == '\t' ? 't' : c == '\b' ? 'b' : 'f';
        } else if (code < 0x20 || code == 0x7F) {
            char escape[8];
            std::snprintf(escape, sizeof escape, code == 0x7F ? "\\u%04X" : "\\u%04x", static_cast<unsigned>(code));
            quoted += escape;
        } else {
            quoted += c;
        }
    }
    return quoted + '"';
}

std::string TomlKey(const std::string &key)
{
    const bool plain = !key.empty() && std::all_of(key.begin(), key.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
    return plain ? key : Quoted(key);
}

std::string NoteText(Bytes text, int codePage)
{
    std::string utf8;
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        const uint32_t code = byte < 0x80 ? byte : codePage == 1250 ? CODE_PAGE_1250[byte - 0x80] : byte < 0xA0 ? CODE_PAGE_1252[byte - 0x80] : byte;
        if (code || !byte) {
            AddUtf8(utf8, code);
        } else {
            char escape[8];
            std::snprintf(escape, sizeof escape, "\\x%02x", static_cast<unsigned>(byte));
            utf8 += escape;
        }
    }
    return Quoted(utf8);
}

bool IsPlain(Bytes name)
{
    return std::all_of(name.begin(), name.end(), [](char c) { return c >= 0x20 && c < 0x7F; });
}

std::string ListText(const std::vector<std::string> &values)
{
    std::string text;
    for (const std::string &value : values)
        text += (text.empty() ? "" : ", ") + value;
    return "[" + text + "]";
}

std::string FileText(Bytes data, const std::string &where, Problems &problems)
{
    const Bytes name = UpToNul(data);
    if (name.size() > 63 || !IsPlain(name)) {
        problems.push_back(where + ": a file's name has more than 63 characters or other than plain ones: left out");
        return "\"\"";
    }
    return Quoted(std::string(name));
}

// --- S_Values -------------------------------------------------------------------------------------------------------

const S_Entry *S_Values::Find(const std::string &key) const
{
    const auto found = std::find_if(entries.begin(), entries.end(), [&key](const S_Entry &entry) { return entry.key == key; });
    return found == entries.end() ? nullptr : &*found;
}

S_Entry *S_Values::Find(const std::string &key) { return const_cast<S_Entry *>(static_cast<const S_Values *>(this)->Find(key)); }

std::string S_Values::Text(const std::string &key) const
{
    const S_Entry *entry = Find(key);
    return entry ? entry->text : std::string();
}

void S_Values::Set(const std::string &key, const std::string &text)
{
    S_Entry *entry = Find(key);
    if (!entry) {
        entries.push_back({key, "", false, {}});
        entry = &entries.back();
    }
    entry->text = text;
    entry->isTable = false;
    entry->table.entries.clear();
}

S_Values &S_Values::Table(const std::string &key)
{
    S_Entry *entry = Find(key);
    if (!entry) {
        entries.push_back({key, "", true, {}});
        entry = &entries.back();
    }
    return entry->table;
}

void S_Values::Remove(const std::string &key)
{
    entries.erase(std::remove_if(entries.begin(), entries.end(), [&key](const S_Entry &entry) { return entry.key == key; }), entries.end());
}

void S_Values::Add(const S_Values &other)
{
    for (const S_Entry &entry : other.entries) {
        if (S_Entry *same = Find(entry.key))
            *same = entry;
        else
            entries.push_back(entry);
    }
}

bool S_Values::operator==(const S_Values &other) const
{
    return entries.size() == other.entries.size() && std::all_of(entries.begin(), entries.end(), [&other](const S_Entry &entry) {
               const S_Entry *same = other.Find(entry.key);
               return same && same->isTable == entry.isTable && same->text == entry.text && same->table == entry.table;
           });
}

// --- the file -------------------------------------------------------------------------------------------------------

std::string TomlText(const Sections &sections, const std::string &title, size_t *count)
{
    std::string text = "# " + title + "\n";
    size_t values = 0;
    for (const S_Section &section : sections) {
        std::string path;
        for (const std::string &part : section.path)
            path += (path.empty() ? "" : ".") + TomlKey(part);
        text += "\n[" + path + "]\n";
        for (const S_Entry &entry : section.values.entries)
            text += entry.key + " = " + entry.text + "\n";
    }
    // Read again: every value is there, and there are no others.
    toml_file::S_Value read;
    std::string error;
    bool same = toml_file::Parse(text, title, read, error);
    for (const S_Section &section : sections) {
        const toml_file::S_Value *table = &read;
        for (const std::string &part : section.path)
            table = table ? table->Find(part) : nullptr;
        for (const S_Entry &entry : section.values.entries) {
            toml_file::S_Value wanted;
            const toml_file::S_Value *found = table ? table->Find(entry.key) : nullptr;
            same = same && found && toml_file::Parse("v = " + entry.text, title, wanted, error) && toml_file::Same(*found, *wanted.Find("v"));
            if (const toml_file::S_Value *value = wanted.Find("v"))
                values += CountValues(*value);
        }
    }
    if (!same || CountValues(read) != values)
        throw S_Stop{"it is not the same when it is read again" + (error.empty() ? "" : ": " + error)};
    if (count)
        *count = values;
    return text;
}

void AddSections(Sections &sections, const std::vector<std::string> &path, const S_Values &values)
{
    S_Values own;
    for (const S_Entry &entry : values.entries) {
        if (!entry.isTable)
            own.entries.push_back(entry);
    }
    if (!own.entries.empty())
        sections.push_back({path, std::move(own)});
    for (const S_Entry &entry : values.entries) {
        if (!entry.isTable)
            continue;
        std::vector<std::string> inner = path;
        inner.push_back(entry.key);
        AddSections(sections, inner, entry.table);
    }
}

// --- numbered records ------------------------------------------------------------------------------------------------

void ReadFields(S_Values &values, Bytes data, const S_Field *fields, size_t count, const std::string &where, Problems &problems)
{
    size_t at = 0;
    for (const S_Field *field = fields; field != fields + count; ++field) {
        const size_t size = field->kind == FIELD_BOOL ? 1 : field->kind == FIELD_VECTOR ? 12 : 4;
        const Bytes part = Part(data, at, size);
        at += size;
        if (part.size() < size) {
            values.Set(field->key, field->without);
            continue;
        }
        if (field->kind == FIELD_BOOL) {
            values.Set(field->key, FlagText(part[0] != 0));
            continue;
        }
        std::vector<std::string> texts;
        bool right = true;
        for (size_t i = 0; i < size; i += 4) {
            const bool whole = field->kind == FIELD_INT;
            const float number = whole ? 0.0f : Get<float>(part, i);
            if (!std::isfinite(number)) {
                texts.push_back(std::isnan(number) ? "nan" : number < 0 ? "-inf" : "inf");
                right = false;
                continue;
            }
            texts.push_back(whole ? std::to_string(Get<int32_t>(part, i)) : field->kind == FIELD_DEGREES ? DegreesText(number) : NumberText(number));
            const double value = std::strtod(texts.back().c_str(), nullptr);
            right = right && value >= field->smallest && value <= field->largest;
        }
        if (right) {
            values.Set(field->key, texts.size() == 1 ? texts[0] : ListText(texts));
            continue;
        }
        const std::string list = ListText(texts);
        values.Set(field->key, field->without);
        char range[80];
        std::snprintf(range, sizeof range, " is not from %.9g to %.9g: ", field->smallest, field->largest);
        problems.push_back(where + "." + field->key + ": " + list.substr(1, list.size() - 2) + range + field->without + " in its place");
    }
}

S_Values Difference(const S_Values &values, const S_Values &old, const S_Values &gone, const std::string &within)
{
    S_Values found;
    for (const S_Entry &entry : values.entries) {
        const S_Entry *before = old.Find(entry.key);
        if (!before) {
            found.entries.push_back(entry);
        } else if (entry.isTable) {
            S_Values part = Difference(entry.table, before->table, gone, entry.key);
            if (!part.entries.empty())
                found.entries.push_back({entry.key, "", true, std::move(part)});
        } else if (before->isTable || before->text != entry.text) {
            found.entries.push_back(entry);
        }
    }
    if (const S_Entry *rule = gone.Find(within)) {
        for (const S_Entry &entry : old.entries) {
            if (!values.Has(entry.key))
                found.entries.push_back({entry.key, rule->text, rule->isTable, rule->table});
        }
    }
    return found;
}

Sections RecordSections(const std::string &table, const Records &records, const Records *base, const S_RecordRules &rules, Problems &problems)
{
    Sections sections;
    for (const auto &record : records) {
        S_Values values = record.second;
        const S_Values *old = base && base->count(record.first) ? &base->at(record.first) : nullptr;
        if (old && rules.nameKey && !SameName(values.Text(rules.nameKey), old->Text(rules.nameKey)))
            old = nullptr;
        if (old) {
            values = Difference(values, *old, rules.gone);
        } else if (rules.newName) {
            S_Values named;
            named.Set("name", Quoted(std::string(rules.newName) + " " + std::to_string(record.first)));
            named.Add(values);
            values = std::move(named);
        }
        AddSections(sections, {table, std::to_string(record.first)}, values);
    }
    std::string missing;
    if (base) {
        for (const auto &record : *base) {
            if (!records.count(record.first))
                missing += (missing.empty() ? "" : ", ") + std::to_string(record.first);
        }
    }
    if (!missing.empty())
        problems.push_back(table + " has no " + missing + ", which the other table has: a file cannot take these out");
    return sections;
}

size_t CountRecords(const Sections &sections)
{
    std::set<std::string> numbers;
    for (const S_Section &section : sections)
        numbers.insert(section.path[1]);
    return numbers.size();
}

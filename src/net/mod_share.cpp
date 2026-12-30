// What a server says of its mods (see mod_share.h).
#include "net/mod_share.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "common/toml_file.h"

namespace mod_share {

namespace {

constexpr size_t MAX_FILE_NAME = 80, MAX_ID = 64, MAX_NAME = 80, MAX_VERSION = 32;
constexpr size_t HASH_LENGTH = 64;

bool IsLetterOrDigit(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

char Small(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
}

// A text in quotation marks, as TOML has them. (What is not ASCII in a file's name need not be UTF-8: "?".)
std::string Quoted(const std::string &text, bool asciiOnly)
{
    std::string quoted = "\"";
    for (const char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\')
            quoted += '\\';
        if (byte < 0x20 || byte == 0x7F)
            quoted += ' ';
        else
            quoted += asciiOnly && byte >= 0x80 ? '?' : c;
    }
    return quoted + "\"";
}

// A text of the list, on one line and no longer than `longest` bytes (whole characters).
std::string TextOf(const toml_file::S_Value &mod, const char *key, size_t longest)
{
    const toml_file::S_Value *const value = mod.Find(key);
    if (!value || value->kind != toml_file::TEXT)
        return std::string();
    std::string text = value->text;
    for (char &c : text) {
        if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F)
            c = ' ';
    }
    if (text.size() > longest) {
        size_t end = longest;
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80)
            --end;
        text.resize(end);
    }
    return text;
}

uint32_t Turned(uint32_t value, int by)
{
    return value >> by | value << (32 - by);
}

}  // namespace

bool S_Mod::CanBeFetched() const
{
    return given && IsFileName(file) && IsHash(hash) && size > 0 && size <= MAX_MOD_SIZE;
}

std::string WriteList(const std::vector<S_Mod> &mods)
{
    std::string text = "# The mods that this server uses, the one that is searched first first.\n";
    for (const S_Mod &mod : mods) {
        text += "\n[[mods]]\nfile = " + Quoted(mod.file, true) + "\n";
        if (!mod.id.empty())
            text += "id = " + Quoted(mod.id, false) + "\n";
        if (!mod.name.empty())
            text += "name = " + Quoted(mod.name, false) + "\n";
        if (!mod.version.empty())
            text += "version = " + Quoted(mod.version, false) + "\n";
        if (!mod.hash.empty())
            text += "size = " + std::to_string(mod.size) + "\nsha256 = \"" + mod.hash + "\"\n";
        text += std::string("download = ") + (mod.CanBeFetched() ? "true" : "false") + "\n";
    }
    return text;
}

bool ReadList(const std::string &text, std::vector<S_Mod> &mods, std::string &error)
{
    mods.clear();
    if (text.size() > MAX_LIST_SIZE) {
        error = "the list is too long";
        return false;
    }
    toml_file::S_Value list;
    if (!toml_file::Parse(text, "the server's list", list, error))
        return false;
    const toml_file::S_Value *const entries = list.Find("mods");
    if (!entries)                                       // (a server without mods)
        return true;
    if (entries->kind != toml_file::ARRAY || entries->elements.size() > MAX_MODS) {
        error = "the list is not one of mods";
        return false;
    }
    for (const toml_file::S_Value &entry : entries->elements) {
        S_Mod mod;
        if (entry.kind == toml_file::TABLE) {
            mod.file = TextOf(entry, "file", MAX_FILE_NAME);
            mod.id = TextOf(entry, "id", MAX_ID);
            mod.name = TextOf(entry, "name", MAX_NAME);
            mod.version = TextOf(entry, "version", MAX_VERSION);
            const toml_file::S_Value *const size = entry.Find("size");
            const std::string hash = TextOf(entry, "sha256", HASH_LENGTH);
            if (size && size->kind == toml_file::INTEGER && size->integer > 0 && IsHash(hash)) {
                mod.size = static_cast<uint64_t>(size->integer);
                mod.hash = hash;
            }
            const toml_file::S_Value *const given = entry.Find("download");
            mod.given = given && given->kind == toml_file::FLAG && given->flag;
        }
        if (mod.file.empty()) {
            mods.clear();
            error = "a mod in the list has no file";
            return false;
        }
        mods.push_back(mod);
    }
    return true;
}

bool IsFileName(const std::string &name)
{
    constexpr size_t ENDING = 4;                        // (".dta")
    if (name.size() <= ENDING || name.size() > MAX_FILE_NAME)
        return false;
    std::string small = name;
    std::transform(small.begin(), small.end(), small.begin(), Small);
    if (small.compare(small.size() - ENDING, ENDING, ".dta") != 0)
        return false;
    // (Not '-', '+' or '#' first, which mean something in load_order.txt; '.' hides a file.)
    if (!IsLetterOrDigit(name[0]) && name[0] != '_')
        return false;
    if (!std::all_of(name.begin(), name.end(), [](char c) { return IsLetterOrDigit(c) || std::strchr(" _-+.()", c) != nullptr; }))
        return false;
    const char last = name[name.size() - ENDING - 1];
    if (last == ' ' || last == '.')
        return false;
    // Windows' devices, which have these names with any ending.
    const std::string stem = small.substr(0, small.find_first_of(". "));
    for (const char *device : {"con", "prn", "aux", "nul", "conin$", "conout$"}) {
        if (stem == device)
            return false;
    }
    return !(stem.size() == 4 && (stem.compare(0, 3, "com") == 0 || stem.compare(0, 3, "lpt") == 0) && stem[3] >= '0' &&
             stem[3] <= '9');
}

bool IsHash(const std::string &text)
{
    return text.size() == HASH_LENGTH &&
           std::all_of(text.begin(), text.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// ---- SHA-256 (FIPS 180-4) --------------------------------------------------------------------------------------------

void C_Sha256::Block(const uint8_t *data)
{
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
        0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
        0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
        0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = static_cast<uint32_t>(data[i * 4]) << 24 | static_cast<uint32_t>(data[i * 4 + 1]) << 16 |
               static_cast<uint32_t>(data[i * 4 + 2]) << 8 | data[i * 4 + 3];
    for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = Turned(w[i - 15], 7) ^ Turned(w[i - 15], 18) ^ w[i - 15] >> 3;
        const uint32_t s1 = Turned(w[i - 2], 17) ^ Turned(w[i - 2], 19) ^ w[i - 2] >> 10;
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t v[8];
    std::memcpy(v, m_state, sizeof v);
    for (int i = 0; i < 64; ++i) {
        const uint32_t s1 = Turned(v[4], 6) ^ Turned(v[4], 11) ^ Turned(v[4], 25);
        const uint32_t t1 = v[7] + s1 + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
        const uint32_t s0 = Turned(v[0], 2) ^ Turned(v[0], 13) ^ Turned(v[0], 22);
        const uint32_t t2 = s0 + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        std::memmove(v + 1, v, 7 * sizeof v[0]);
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; ++i)
        m_state[i] += v[i];
}

void C_Sha256::Add(const void *data, size_t size)
{
    const auto *bytes = static_cast<const uint8_t *>(data);
    while (size > 0) {
        const auto held = static_cast<size_t>(m_size % sizeof m_rest);
        if (held == 0 && size >= sizeof m_rest) {
            Block(bytes);
            bytes += sizeof m_rest;
            size -= sizeof m_rest;
            m_size += sizeof m_rest;
            continue;
        }
        const size_t taken = std::min(size, sizeof m_rest - held);
        std::memcpy(m_rest + held, bytes, taken);
        bytes += taken;
        size -= taken;
        m_size += taken;
        if (held + taken == sizeof m_rest)
            Block(m_rest);
    }
}

std::string C_Sha256::Finish()
{
    const uint64_t bits = m_size * 8;
    const uint8_t mark = 0x80, none = 0;
    Add(&mark, 1);
    while (m_size % sizeof m_rest != sizeof m_rest - 8)
        Add(&none, 1);
    uint8_t length[8];
    for (int i = 0; i < 8; ++i)
        length[i] = static_cast<uint8_t>(bits >> (56 - 8 * i));
    Add(length, sizeof length);
    std::string text;
    for (const uint32_t word : m_state) {
        char digits[9];
        std::snprintf(digits, sizeof digits, "%08x", static_cast<unsigned>(word));
        text += digits;
    }
    return text;
}

bool HashFile(const std::string &path, const std::atomic<bool> &stop, uint64_t &size, std::string &hash)
{
    std::FILE *const file = std::fopen(path.c_str(), "rb");
    if (!file)
        return false;
    C_Sha256 sum;
    size = 0;
    std::vector<char> buffer(256 * 1024);
    size_t got;
    while (!stop && (got = std::fread(buffer.data(), 1, buffer.size(), file)) > 0) {
        sum.Add(buffer.data(), got);
        size += got;
    }
    const bool whole = !stop && !std::ferror(file);
    std::fclose(file);
    if (whole)
        hash = sum.Finish();
    return whole;
}

}  // namespace mod_share

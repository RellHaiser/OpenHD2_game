// (Port) What a server says of its mods, and gives of them, to players who do not have them (docs/Mods.md, "Mods of a server").
//
// It is HTTP on a TCP port of its own (mod_server.h, mod_client.h), apart from the game's UDP ports, so that an operator can
// limit, move or close it without touching the game:
//
//   GET /mods.toml       the list: a table [[mods]] for each mod that the server uses, in their order
//   GET /mods/<file>     a mod's archive, when the server gives it out
//
// Here is what both sides share: the list, the names a file may have, and the checksum.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mod_share {

// The download port of a server that names none: its session's port and this. (The game has UDP ports up to + 3.)
constexpr int PORT_OFFSET = 4;

constexpr size_t MAX_MODS = 256;
constexpr size_t MAX_LIST_SIZE = 256 * 1024;
// The largest archive: rw_data reads them with 32-bit places.
constexpr uint64_t MAX_MOD_SIZE = 0x7FFFFFFF;

struct S_Mod {
    std::string file;               // the archive's name in the Mods folder, "MyMod.dta" (or a folder's, "MyMod")
    std::string id, name, version;  // as its mod.toml has them, or empty
    uint64_t size = 0;              // the archive's bytes; 0: not known (a folder)
    std::string hash;               // its SHA-256 in small hexadecimal digits; empty: not known (a folder)
    bool given = false;             // the server gives it out

    // The archive can be fetched and stored: what a server says of itself is not trusted.
    bool CanBeFetched() const;
};

// The list as the server sends it, and read by the player's game: false, and why, when it is not one. What is too long in it
// is cut, control characters are taken out.
std::string WriteList(const std::vector<S_Mod> &mods);
bool ReadList(const std::string &text, std::vector<S_Mod> &mods, std::string &error);

// A name that an archive may have when it comes from a server: letters, digits and a few marks, ending in ".dta"; no
// folders, nothing that means something else to Windows or to load_order.txt.
bool IsFileName(const std::string &name);
// A SHA-256 as S_Mod has it.
bool IsHash(const std::string &text);

class C_Sha256 {
public:
    void Add(const void *data, size_t size);
    // The checksum of all that was added; nothing can be added after it.
    std::string Finish();

private:
    void Block(const uint8_t *data);

    uint32_t m_state[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t m_rest[64] = {};
    uint64_t m_size = 0;
};

// The size and the checksum of a file on the disk. False when it cannot be read, or `stop` was set meanwhile.
bool HashFile(const std::string &path, const std::atomic<bool> &stop, uint64_t &size, std::string &hash);

}  // namespace mod_share

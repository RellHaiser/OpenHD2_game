// (Port enhancement, LS3DF.ini LightmapDirections) The light directions computed for the lightmaps (light_directions.h), kept
// on disk, so that a surface is computed once and not each time its level is played. Two files:
//   LightDirections.idx   a header, then an entry for each surface: its key and where in the other its texels are;
//   LightDirections.dat   the texels, packed.
// A key is a hash of all that the directions are computed from, so changed lamps or lightmaps are computed again. What
// cannot be read (cut short, damaged, of another version) counts as not there. Deleting the files is always safe.
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ls3d::i3d {

// FNV-1a, by 8 bytes (then the rest) at a time.
uint64_t HashBytes(uint64_t hash, const void *data, size_t size);
constexpr uint64_t kHashStart = 0xcbf29ce484222325ull;

// Texels 0x..RRGGBB as three planes of differences to the texel before, runs of zeros shortened.
std::vector<uint8_t> PackDirections(const std::vector<uint32_t> &texels);
// `count` texels (their top byte 0xff); false when `data` is not that many.
bool UnpackDirections(const uint8_t *data, size_t size, size_t count, std::vector<uint32_t> *texels);

class C_directionStore {
public:
    // `path`: the files' without extension; `mostBytes`: when the texels' would grow beyond it, both start anew.
    explicit C_directionStore(std::string path, uint64_t mostBytes = 512ull << 20);
    // The texels kept for `key`, which must be `count`.
    bool Find(uint64_t key, size_t count, std::vector<uint32_t> *texels);
    // Keeps them. (Not written: they are computed again next time.)
    void Add(uint64_t key, const std::vector<uint32_t> &texels);
    size_t Size() const { return entries.size(); }

private:
    struct S_entry {
        uint64_t key, offset;
        uint32_t size, count;               // packed bytes; texels
        uint64_t check;                     // the packed bytes' hash
    };
    static_assert(sizeof(S_entry) == 32);

    bool StartAnew();

    std::string index, data;
    uint64_t most;
    std::unordered_map<uint64_t, S_entry> entries;
    bool writable = true;                   // false after a write that failed
};

}  // namespace ls3d::i3d

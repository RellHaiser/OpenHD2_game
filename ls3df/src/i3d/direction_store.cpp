// See direction_store.h.
#include "i3d/direction_store.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <utility>

namespace ls3d::i3d {

namespace {

// (The number: that of what the directions are computed by. A change there needs a new one.)
constexpr char kHeader[32] = "OpenHD2 light directions 1";

struct S_close {
    void operator()(FILE *f) const { std::fclose(f); }
};
using File = std::unique_ptr<FILE, S_close>;

File Open(const std::string &path, const char *mode) { return File(std::fopen(path.c_str(), mode)); }

// (Files beyond 2 GB are not made: C_directionStore's limit.)
bool Seek(FILE *f, uint64_t offset) { return offset <= 0x7fffffff && std::fseek(f, static_cast<long>(offset), SEEK_SET) == 0; }

}  // namespace

uint64_t HashBytes(uint64_t hash, const void *data, size_t size)
{
    const auto *p = static_cast<const uint8_t *>(data);
    const auto mix = [&hash](uint64_t v) {
        hash = (hash ^ v) * 0x100000001b3ull;
        hash ^= hash >> 32;                 // (the product carries upwards only)
    };
    for (; size >= 8; size -= 8, p += 8) {
        uint64_t v;
        std::memcpy(&v, p, 8);
        mix(v);
    }
    for (; size; --size, ++p)
        mix(*p);
    return hash;
}

std::vector<uint8_t> PackDirections(const std::vector<uint32_t> &texels)
{
    // A byte below 0x80: that many + 1 differences follow; from 0x80: that many - 0x7f zeros.
    std::vector<uint8_t> out;
    size_t literal = 0;                     // where the open run of differences began
    int length = 0;                         // ... and how many it has (0: none open)
    for (int shift = 16; shift >= 0; shift -= 8) {
        uint8_t last = 0x80;
        for (size_t i = 0; i < texels.size();) {
            const auto at = [&](size_t k) { return static_cast<uint8_t>(texels[k] >> shift); };
            size_t zeros = 0;
            while (i + zeros < texels.size() && zeros < 128 && at(i + zeros) == last)
                ++zeros;
            // (A single zero between differences costs less among them.)
            if (zeros > 1 || (zeros && !length)) {
                out.push_back(static_cast<uint8_t>(0x7f + zeros));
                length = 0;
                i += zeros;
                continue;
            }
            if (!length || length == 128) {
                literal = out.size();
                length = 0;
                out.push_back(0);
            }
            out.push_back(static_cast<uint8_t>(at(i) - last));
            out[literal] = static_cast<uint8_t>(length++);
            last = at(i++);
        }
    }
    return out;
}

bool UnpackDirections(const uint8_t *data, size_t size, size_t count, std::vector<uint32_t> *texels)
{
    texels->assign(count, 0xff000000);
    const uint8_t *const end = data + size;
    int left = 0;                           // of the open run of differences
    for (int shift = 16; shift >= 0; shift -= 8) {
        uint8_t value = 0x80;
        for (size_t i = 0; i < count;) {
            if (left) {
                if (data == end)
                    return false;
                value = static_cast<uint8_t>(value + *data++);
                (*texels)[i++] |= static_cast<uint32_t>(value) << shift;
                --left;
                continue;
            }
            if (data == end)
                return false;
            const int control = *data++;
            if (control < 0x80) {
                left = control + 1;
                continue;
            }
            const size_t zeros = static_cast<size_t>(control) - 0x7f;
            if (zeros > count - i)
                return false;
            for (size_t k = 0; k < zeros; ++k)
                (*texels)[i++] |= static_cast<uint32_t>(value) << shift;
        }
    }
    return data == end && !left;
}

C_directionStore::C_directionStore(std::string path, uint64_t mostBytes)
    : index(path + ".idx"), data(std::move(path) + ".dat"), most(mostBytes < 0x7fffffff ? mostBytes : 0x7fffffff)
{
    char header[sizeof kHeader];
    const File f = Open(index, "rb");
    if (!f || std::fread(header, sizeof header, 1, f.get()) != 1 || std::memcmp(header, kHeader, sizeof header) != 0)
        return;
    S_entry e;
    size_t n;
    while ((n = std::fread(&e, 1, sizeof e, f.get())) == sizeof e)
        entries[e.key] = e;
    // (The entry a crash cut short: the next ones would not be read. All anew.)
    if (n)
        entries.clear();
}

bool C_directionStore::StartAnew()
{
    entries.clear();
    if (!Open(data, "wb"))
        return false;
    const File f = Open(index, "wb");
    return f && std::fwrite(kHeader, sizeof kHeader, 1, f.get()) == 1;
}

bool C_directionStore::Find(uint64_t key, size_t count, std::vector<uint32_t> *texels)
{
    const auto found = entries.find(key);
    if (found == entries.end())
        return false;
    const S_entry e = found->second;
    if (e.count == count && e.size <= count * 6 + 16) {
        std::vector<uint8_t> packed(e.size);
        const File f = Open(data, "rb");
        if (f && Seek(f.get(), e.offset) && std::fread(packed.data(), 1, packed.size(), f.get()) == packed.size() &&
            HashBytes(kHashStart, packed.data(), packed.size()) == e.check &&
            UnpackDirections(packed.data(), packed.size(), count, texels))
            return true;
    }
    entries.erase(found);                   // (damaged: computed and added again)
    return false;
}

void C_directionStore::Add(uint64_t key, const std::vector<uint32_t> &texels)
{
    if (!writable)
        return;
    const std::vector<uint8_t> packed = PackDirections(texels);
    if (packed.size() > most)
        return;
    writable = false;
    if (entries.empty() && !StartAnew())
        return;
    for (int attempt = 0; attempt < 2; ++attempt) {
        const File f = Open(data, "ab");
        if (!f || std::fseek(f.get(), 0, SEEK_END) != 0)
            return;
        const long at = std::ftell(f.get());
        if (at < 0)
            return;
        if (static_cast<uint64_t>(at) + packed.size() > most) {
            if (!StartAnew())
                return;
            continue;
        }
        if (std::fwrite(packed.data(), 1, packed.size(), f.get()) != packed.size() || std::fflush(f.get()) != 0)
            return;
        const S_entry e = {key, static_cast<uint64_t>(at), static_cast<uint32_t>(packed.size()),
                           static_cast<uint32_t>(texels.size()), HashBytes(kHashStart, packed.data(), packed.size())};
        const File i = Open(index, "ab");
        if (!i || std::fwrite(&e, sizeof e, 1, i.get()) != 1)
            return;
        entries[key] = e;
        writable = true;
        return;
    }
}

}  // namespace ls3d::i3d

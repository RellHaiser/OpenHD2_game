// The mods in a saved game (see saved_mods.h).
#include "game/saved_mods.h"

#include <cstdint>
#include <utility>

#include "common/chunk.h"

namespace saved_mods {

namespace {

enum : uint16_t {
    CHUNK_SAVED_GAME = 0x4E8C,                          // a quick save's, around all the others (game_app.h)
    CHUNK_MODS = 0x4F48,
    CHUNK_MOD = 1,                                      // one for each, in their order
    CHUNK_MOD_FILE = 2,
    CHUNK_MOD_ID = 3,
    CHUNK_MOD_NAME = 4,
    CHUNK_MOD_VERSION = 5,
};
constexpr size_t MAX_MODS = 256;

// Enters the next chunk in the one that is entered. False at its end, and in a damaged file, whose chunk is shorter than its
// own header and would be read again and again.
bool Next(C_chunk &chunk, uint16_t &id)
{
    return chunk.RemainingSize() > 0 && chunk.Descend(id) && chunk.RemainingSize() >= 0;
}

S_Mod ReadMod(C_chunk &chunk)
{
    S_Mod mod;
    uint16_t id = 0;
    while (Next(chunk, id)) {
        char text[256];
        std::string *const part = id == CHUNK_MOD_FILE      ? &mod.file
                                  : id == CHUNK_MOD_ID      ? &mod.id
                                  : id == CHUNK_MOD_NAME    ? &mod.name
                                  : id == CHUNK_MOD_VERSION ? &mod.version
                                                            : nullptr;
        if (part && chunk.ReadString(text, sizeof(text)))
            *part = text;
        chunk.Ascend();
    }
    return mod;
}

mod_share::S_Mod Described(const std::string &file, const std::string &id, const std::string &version)
{
    mod_share::S_Mod mod;
    mod.file = file;
    mod.id = id;
    mod.version = version;
    return mod;
}

}  // namespace

std::vector<S_Mod> InUse(const std::vector<mods::S_Listed> &mods)
{
    std::vector<S_Mod> used;
    for (const mods::S_Listed &mod : mods) {
        if (mod.file.mounted && used.size() < MAX_MODS)
            used.push_back({mod.file.file, mod.about.id, mod.about.name, mod.about.version});
    }
    return used;
}

void Write(C_chunk &chunk, const std::vector<S_Mod> &mods)
{
    if (mods.empty())
        return;
    chunk.Begin(CHUNK_MODS);
    for (const S_Mod &mod : mods) {
        chunk.Begin(CHUNK_MOD);
        chunk.WriteStringChunk(CHUNK_MOD_FILE, mod.file.c_str());
        chunk.WriteStringChunk(CHUNK_MOD_ID, mod.id.c_str());
        chunk.WriteStringChunk(CHUNK_MOD_NAME, mod.name.c_str());
        chunk.WriteStringChunk(CHUNK_MOD_VERSION, mod.version.c_str());
        chunk.Ascend();
    }
    chunk.Ascend();
}

std::vector<S_Mod> Read(const char *fileName)
{
    std::vector<S_Mod> mods;
    C_chunk chunk;
    uint16_t id = 0;
    if (!chunk.Open(fileName, false) || !chunk.Descend(id) || chunk.RemainingSize() < 0)
        return mods;
    // A quick save's are in its chunk with the others; another saved game's are the file's own second one.
    bool found = false;
    if (id == CHUNK_SAVED_GAME) {
        while (!found && Next(chunk, id)) {
            found = id == CHUNK_MODS;
            if (!found)
                chunk.Ascend();
        }
    } else {
        chunk.Ascend();
        found = chunk.Descend(id) && id == CHUNK_MODS;
    }
    while (found && mods.size() < MAX_MODS && Next(chunk, id)) {
        if (id == CHUNK_MOD) {
            S_Mod mod = ReadMod(chunk);
            if (!mod.file.empty())
                mods.push_back(std::move(mod));
        }
        chunk.Ascend();
    }
    return mods;
}

std::vector<S_Changed> FindChanged(const std::vector<S_Mod> &saved, const std::vector<mods::S_Listed> &mods)
{
    std::vector<mod_share::S_Mod> then;
    for (const S_Mod &mod : saved)
        then.push_back(Described(mod.file, mod.id, mod.version));
    // (What is in use counts, not what load_order.txt says for the next start. Without a path they are told apart by version.)
    std::vector<S_ModFile> own;
    std::vector<C_ModClient::S_Own> described;
    for (const mods::S_Listed &mod : mods) {
        own.push_back(mod.file);
        own.back().enabled = mod.file.mounted;
        described.push_back({Described(mod.file.file, mod.about.id, mod.about.version), std::string()});
    }
    const mod_comparison::S_Comparison comparison = mod_comparison::Compare(then, own, described);
    std::vector<S_Changed> changed;
    for (size_t i = 0; i < saved.size(); ++i) {         // (the comparison has these first, in their order)
        if (comparison.lines[i].state != mod_comparison::SAME)
            changed.push_back({saved[i], comparison.lines[i].state});
    }
    return changed;
}

}  // namespace saved_mods

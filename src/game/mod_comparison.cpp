// A server's mods beside the player's (see mod_comparison.h).
#include "game/mod_comparison.h"

#include <algorithm>
#include <utility>

namespace mod_comparison {

namespace {

// A mod's file name as load_order.txt compares it: without ".dta", which a folder has not, and in small letters.
std::string Stem(const std::string &file)
{
    std::string stem = file;
    std::transform(stem.begin(), stem.end(), stem.begin(),
                   [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; });
    if (stem.size() > 4 && stem.compare(stem.size() - 4, 4, ".dta") == 0)
        stem.resize(stem.size() - 4);
    return stem;
}

bool IsSameMod(const mod_share::S_Mod &first, const mod_share::S_Mod &second)
{
    if (!first.id.empty() && !second.id.empty())
        return first.id == second.id;
    return Stem(first.file) == Stem(second.file);
}

// The two hold the same. (A folder has no checksum: its version has to do.)
bool IsSameContent(const mod_share::S_Mod &servers, const C_ModClient::S_Own &own)
{
    if (!servers.hash.empty() && !own.path.empty())
        return servers.hash == own.mod.hash;
    return IsSameMod(servers, own.mod) && servers.version == own.mod.version;
}

std::string FreeName(const mod_share::S_Mod &mod, const std::vector<S_ModFile> &taken)
{
    const auto isTaken = [&taken](const std::string &name) {
        return std::any_of(taken.begin(), taken.end(), [&name](const S_ModFile &file) { return Stem(file.file) == Stem(name); });
    };
    std::string name = mod.file;
    const std::string stem = mod.file.substr(0, mod.file.size() - 4);
    for (size_t digits = 8; isTaken(name) && digits <= mod.hash.size(); digits += 8)
        name = stem + "-" + mod.hash.substr(0, digits) + ".dta";
    return name;
}

}  // namespace

bool S_Line::CanChoose() const
{
    switch (state) {
    case SAME: return false;
    case MISSING:
    case OTHER_VERSION: return mod.CanBeFetched();
    default: return true;
    }
}

bool S_Comparison::Differs() const
{
    return otherOrder || std::any_of(lines.begin(), lines.end(), [](const S_Line &line) { return line.state != SAME; });
}

S_Comparison Compare(const std::vector<mod_share::S_Mod> &servers, const std::vector<S_ModFile> &own,
                     const std::vector<C_ModClient::S_Own> &described)
{
    S_Comparison comparison;
    const size_t count = std::min(own.size(), described.size());
    std::vector<bool> found(count);
    size_t last = 0;                                    // the place after the last that both use
    for (const mod_share::S_Mod &mod : servers) {
        S_Line line;
        line.mod = mod;
        std::vector<size_t> same, others;
        for (const bool enabled : {true, false}) {
            for (size_t i = 0; i < count; ++i) {
                if (found[i] || own[i].enabled != enabled)
                    continue;
                if (IsSameContent(mod, described[i]))
                    same.push_back(i);
                else if (IsSameMod(mod, described[i].mod))
                    others.push_back(i);
            }
        }
        if (!same.empty()) {
            line.state = own[same[0]].enabled ? SAME : TURNED_OFF;
            line.own.push_back(same[0]);
            if (line.state == SAME) {
                comparison.otherOrder = comparison.otherOrder || same[0] < last;
                last = std::max(last, same[0] + 1);
            }
        } else {
            line.state = others.empty() ? MISSING : OTHER_VERSION;
        }
        line.own.insert(line.own.end(), others.begin(), others.end());
        for (const size_t i : line.own)
            found[i] = true;
        line.chosen = line.CanChoose();
        comparison.lines.push_back(std::move(line));
    }
    for (size_t i = 0; i < count; ++i) {
        if (found[i] || !own[i].enabled)
            continue;
        S_Line line;
        line.state = NOT_THERE;
        line.mod = described[i].mod;
        line.own.push_back(i);
        comparison.lines.push_back(std::move(line));
    }
    return comparison;
}

uint64_t S_Plan::Size() const
{
    uint64_t size = 0;
    for (const S_Fetched &fetched : fetch)
        size += fetched.mod.size;
    return size;
}

S_Plan Plan(const S_Comparison &comparison, const std::vector<S_ModFile> &own)
{
    S_Plan plan;
    std::vector<S_ModFile> mods = own, taken = own;
    std::vector<bool> placed(own.size());
    for (const S_Line &line : comparison.lines) {
        if (line.state == NOT_THERE) {
            if (line.chosen)
                mods[line.own[0]].enabled = false;
            continue;
        }
        if (line.IsFetched() && line.CanChoose()) {
            S_ModFile file;
            file.file = FreeName(line.mod, taken);
            file.enabled = true;
            taken.push_back(file);
            plan.fetch.push_back({line.mod, file.file});
            plan.order.push_back(file);
        }
        // (The one that is used, or turned on; with it, or another fetched, those of other versions are off.)
        const bool replaced = line.IsFetched() || line.state == SAME || (line.state == TURNED_OFF && line.chosen);
        for (size_t i = 0; i < line.own.size(); ++i) {
            S_ModFile &file = mods[line.own[i]];
            if (i == 0 && !line.IsFetched()) {
                file.enabled = file.enabled || (line.state == TURNED_OFF && line.chosen);
                plan.order.push_back(file);
                placed[line.own[i]] = true;
            } else if (replaced && line.state != SAME) {
                file.enabled = false;
            }
        }
    }
    for (size_t i = 0; i < mods.size(); ++i) {
        if (!placed[i])
            plan.order.push_back(mods[i]);
    }
    return plan;
}

}  // namespace mod_comparison

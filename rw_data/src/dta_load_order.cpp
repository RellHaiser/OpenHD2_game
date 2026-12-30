// (port only) Mods/load_order.txt (see dta_load_order.h).
#include "dta_load_order.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

bool SameName(const std::string &a, const std::string &b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
}

bool HasDtaExtension(const std::string &name)
{
    return name.size() >= 4 && SameName(name.substr(name.size() - 4), ".dta");
}

// "Name" -> "Name.dta"; a name that already ends with ".dta" is kept.
std::string WithDtaExtension(const std::string &name)
{
    return HasDtaExtension(name) ? name : name + ".dta";
}

std::string Lower(std::string text)
{
    for (char &c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

namespace {

std::string Trim(const std::string &text)
{
    const char *const space = " \t\r\n\v\f";
    const size_t first = text.find_first_not_of(space);
    if (first == std::string::npos)
        return std::string();
    return text.substr(first, text.find_last_not_of(space) - first + 1);
}

// What a line says.
struct S_OrderLine {
    std::string name;                                  // of a mod, with ".dta"; empty: the line names none
    char mark = 0;                                     // '+', '-' or none
    bool isSetting = false;                            // prefer_archives = value
    std::string value;
};

S_OrderLine ReadLine(const std::string &text)
{
    S_OrderLine line;
    const std::string said = Trim(text.substr(0, text.find('#')));
    if (said.empty())
        return line;
    // Settings: "name = value". Only known setting names are taken as settings, so an archive
    // whose name holds '=' still works.
    const size_t equals = said.find('=');
    if (equals != std::string::npos && SameName(Trim(said.substr(0, equals)), "prefer_archives")) {
        line.isSetting = true;
        line.value = Trim(said.substr(equals + 1));
        return line;
    }
    const bool marked = said[0] == '-' || said[0] == '+';
    const std::string name = marked ? Trim(said.substr(1)) : said;
    if (!name.empty()) {
        line.mark = marked ? said[0] : '\0';
        line.name = WithDtaExtension(name);
    }
    return line;
}

// The text's lines, without their ends.
std::vector<std::string> Lines(const std::string &text)
{
    std::vector<std::string> lines;
    for (size_t start = 0; start < text.size();) {
        const size_t end = std::min(text.find('\n', start), text.size());
        lines.push_back(text.substr(start, end - start));
        if (!lines.back().empty() && lines.back().back() == '\r')
            lines.back().pop_back();
        start = end + 1;
    }
    return lines;
}

} // namespace

const S_LoadOrder::S_Mod *S_LoadOrder::Find(const std::string &name) const
{
    const auto mod = std::find_if(mods.begin(), mods.end(), [&](const S_Mod &m) { return SameName(m.name, name); });
    return mod == mods.end() ? nullptr : &*mod;
}

bool S_LoadOrder::IsDisabled(const std::string &name) const
{
    const S_Mod *const mod = Find(name);
    return mod != nullptr ? mod->disabled : othersOff;
}

S_LoadOrder ParseLoadOrder(const std::string &text, std::vector<std::string> *problems, const std::string &fileName)
{
    S_LoadOrder order;
    int number = 0;
    for (const std::string &said : Lines(text)) {
        ++number;
        const S_OrderLine line = ReadLine(said);
        if (line.isSetting) {
            const std::string value = Lower(line.value);
            if (value == "yes" || value == "true" || value == "on" || value == "1")
                order.preferArchives = 1;
            else if (value == "no" || value == "false" || value == "off" || value == "0")
                order.preferArchives = 0;
            else if (problems != nullptr)
                problems->push_back(fileName + " line " + std::to_string(number) +
                                    ": prefer_archives must be yes or no, not '" + line.value + "'");
            continue;
        }
        if (line.name.empty())
            continue;
        auto mod = std::find_if(order.mods.begin(), order.mods.end(),
                                [&](const S_LoadOrder::S_Mod &m) { return SameName(m.name, line.name); });
        if (mod == order.mods.end())
            mod = order.mods.insert(mod, {line.name, false, false});
        mod->prefer = mod->prefer || line.mark == '+';
        mod->disabled = mod->disabled || line.mark == '-';
    }
    return order;
}

std::string ParseProfileName(const std::string &text)
{
    for (const std::string &line : Lines(text)) {
        const std::string name = Trim(line.substr(0, line.find('#')));
        if (!name.empty())
            return name;
    }
    return std::string();
}

bool IsProfileName(const std::string &name)
{
    return !name.empty() && name[0] != '.' && name.find_first_of("/\\:*?\"<>|#") == std::string::npos &&
           std::none_of(name.begin(), name.end(), [](char c) { return static_cast<unsigned char>(c) < ' '; });
}

std::string ChangeLoadOrder(const std::string &old, const std::vector<S_ModChoice> &mods)
{
    const char *const newLine = old.find("\r\n") != std::string::npos || old.empty() ? "\r\n" : "\n";
    const S_LoadOrder order = ParseLoadOrder(old, nullptr);
    std::vector<S_ModChoice> chosen;
    for (const S_ModChoice &mod : mods) {
        const S_OrderLine line = ReadLine(mod.file);
        if (line.mark == 0 && line.name == WithDtaExtension(mod.file))
            chosen.push_back(mod);
    }
    const auto isChosen = [&](const std::string &name) {
        return std::any_of(chosen.begin(), chosen.end(),
                           [&](const S_ModChoice &m) { return SameName(WithDtaExtension(m.file), name); });
    };

    // The lines that stay, with an empty place for each line of a mod in the list, and those lines' comments.
    struct S_Kept {
        std::string text;
        bool isPlace;
    };
    std::vector<S_Kept> kept;
    std::vector<std::pair<std::string, std::string>> comments;   // the mod, what is behind its name
    size_t places = 0, end = 0;
    for (const std::string &text : Lines(old)) {
        const S_OrderLine line = ReadLine(text);
        if (line.name.empty() || !isChosen(line.name)) {
            kept.push_back({text, false});
            continue;
        }
        const size_t comment = text.find('#');
        const bool again = std::any_of(kept.begin(), kept.end(),
                                       [&](const S_Kept &k) { return k.isPlace && SameName(k.text, line.name); });
        if (comment != std::string::npos)
            comments.emplace_back(line.name, text.substr(comment));
        if (again)
            continue;                                   // (named twice, as with '+' and '-')
        kept.push_back({line.name, true});
        ++places;
        end = kept.size();
    }
    if (places == 0) {
        if (old.empty())
            kept.push_back({"# The order of the mods: the first one has its way. A '-' before the name turns a mod off.", false});
        end = kept.size();
    }
    // (More mods than places: behind the last one.)
    kept.insert(kept.begin() + static_cast<std::ptrdiff_t>(end), chosen.size() - places, S_Kept{std::string(), true});

    std::string text;
    size_t next = 0;
    for (const S_Kept &line : kept) {
        if (!line.isPlace) {
            text += line.text + newLine;
            continue;
        }
        const S_ModChoice &mod = chosen[next++];
        const std::string name = WithDtaExtension(mod.file);
        std::string comment;
        for (const auto &known : comments) {
            if (SameName(known.first, name))
                comment += "  " + known.second;
        }
        const S_LoadOrder::S_Mod *const before = order.Find(name);
        const bool prefer = before != nullptr && before->prefer;
        // (Off and with a '+': a line for each, so that it is not forgotten.)
        if (prefer && !mod.enabled)
            text += '+' + mod.file + newLine;
        text += (!mod.enabled ? "-" : prefer ? "+" : "") + mod.file + comment + newLine;
    }
    return text;
}

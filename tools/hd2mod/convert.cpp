// hd2mod convert: a mod's whole tables of the original's as small files of what they change.
#include "convert.h"

#include <algorithm>
#include <cstdio>

#include "commands.h"
#include "game_folder.h"

const std::vector<S_Converter> &Converters()
{
    static const std::vector<S_Converter> converters = {
        {"items", {"Tables\\items.sav"}, ConvertItems},
        {"fpv_animations", {"Tables\\FpvAnims.sav"}, ConvertFpvAnimations},
        {"sounds", {"Tables\\IngameSounds.def"}, ConvertSounds},
        {"maps", {"mpmaplist.txt", "GameData\\mpmaplist.txt"}, ConvertMaps},
        {"campaigns", {"GameData\\miss_itm.def"}, ConvertCampaigns},        // (and Gamedata00.gdt ...: PlacesOf)
        {"loadouts", {"GameData\\presets.def"}, ConvertLoadouts},
        {"particles", {"Tables\\effects.def"}, ConvertParticles},
        {"car_effects", {"Tables\\effects_car.def"}, ConvertCarEffects},
        {"materials", {"Tables\\hdmaterials.def"}, ConvertMaterials},
        {"animations", {"Tables\\anim.sav", "Tables\\dog_anim.sav"}, ConvertAnimations},
        {"cameras", {"Tables\\gamecam.set"}, ConvertCameras},
        {"fire_support", {"Tables\\airsupport.tbl"}, ConvertAirSupport},
        {"roster", {"Tables\\HumanStore.def"}, ConvertRoster},
        {"speech", {"Tables\\speech.set"}, ConvertSpeech},
        {"morphs", {"Tables\\morph.sav"}, ConvertMorphs},
        {"tyres", {"Tables\\tyres.bin"}, ConvertTyres},
    };
    return converters;
}

const std::string &TheFile(const Files &files, const char *name)
{
    const auto file = files.find(name);
    if (file == files.end())
        throw S_Stop{std::string("there is no ") + name};
    return file->second;
}

namespace {

struct S_Written {
    fs::path path;
    std::string text, about;
};

// "1 item", "2 items"
std::string Count(size_t count, const std::string &what) { return std::to_string(count) + " " + (count == 1 ? what.substr(0, what.size() - 1) : what); }

// The files' names as the game's documents write them.
std::string NamesOf(const S_Converter &converter, const Files &files)
{
    std::string names;
    for (const auto &file : files) {
        for (const std::string &place : PlacesOf(converter)) {
            const std::string name = place.substr(place.rfind('\\') + 1);
            if (SameName(name, file.first)) {
                names += (names.empty() ? "" : ", ") + name;
                break;
            }
        }
    }
    return names;
}

}  // namespace

int Convert(const S_Options &options)
{
    if (options.words.size() != 1)
        throw S_Stop{"convert what? A mod's folder, its .dta or one of its tables: hd2mod convert MyMod"};
    if (options.all && !options.base.empty())
        throw S_Stop{"--all writes every value: it goes with no --base"};
    if (!options.table.empty() && std::none_of(Converters().begin(), Converters().end(), [&](const S_Converter &one) { return options.table == one.table; }))
        throw S_Stop{"--table: no table \"" + options.table + "\" is made of one of the original's"};
    const bool hasGame = FindGame(options.game);
    const fs::path path = FindMod(options.words[0]);
    S_Source source = ReadSource(path, options.table);
    if (source.tables.empty())
        throw S_Stop{path.string() + " has none of the original's tables: there is nothing to convert"};
    // (What a mod for another mod is compared with. Of the tables which that one does not have, the game's.)
    const S_Source base = options.base.empty() ? S_Source() : ReadSource(FindMod(options.base), options.table);
    const bool needsGame = !options.all && std::any_of(source.tables.begin(), source.tables.end(), [&base](const auto &one) { return !base.tables.count(one.first); });
    if (needsGame && !hasGame)
        throw S_Stop{"the game was not found, whose tables these are compared with: say where it is with --game FOLDER, compare with another\n"
                     "table with --base, or write every value with --all"};
    std::error_code error;
    const bool isFolder = fs::is_directory(path, error);

    // Where they go.
    fs::path output = options.output.empty() ? fs::path() : Absolute(options.output);
    const bool oneFile = SameName(output.extension().string(), ".toml");
    if (oneFile && source.tables.size() > 1)
        throw S_Stop{"--output: there are " + std::to_string(source.tables.size()) + " tables, so it has to be a folder (or pick one with --table)"};
    bool isMod = isFolder && source.isMod;
    if (!output.empty()) {
        isMod = !FindInside(output, "mod.toml").empty() || !FindInside(output, "Tables").empty();
    } else {
        // (Not into a folder of the archive's name: in Mods the game would take that in the archive's place.)
        output = isMod ? path : isFolder || source.tables.size() == 1 ? Absolute(".") : Absolute(path.stem().string() + "-tables");
    }
    if (isMod)
        output = output / "Tables" / "OpenHD2";

    if (needsGame)
        MountGame(false);
    std::vector<S_Written> written;
    bool problems = false;
    for (const S_Converter &converter : Converters()) {
        const auto found = source.tables.find(converter.table);
        if (found == source.tables.end())
            continue;
        const Files &files = found->second;
        Files others;
        std::string from;
        if (!options.all) {
            const auto other = base.tables.find(converter.table);
            if (hasGame && needsGame)
                others = ReadGameTable(converter, from);
            if (other != base.tables.end()) {
                for (const auto &file : other->second)
                    others[file.first] = file.second;
                from = options.base;
            }
        }
        // (Of several files, what is not there has nothing to compare with.)
        const bool compared = std::any_of(files.begin(), files.end(), [&others](const auto &file) { return others.count(file.first); });
        const std::string names = NamesOf(converter, files);
        S_Converted made;
        size_t values = 0;
        S_Written one;
        try {
            made = converter.convert(files, compared ? &others : nullptr, options.codePage);
            one.text = TomlText(made.sections, compared ? Utf8("What " + path.filename().string() + " changes of " + from + ", by hd2mod convert.")
                                                        : Utf8("All of " + path.filename().string() + "'s " + names + ", by hd2mod convert."), &values);
        } catch (const S_Stop &stop) {
            throw S_Stop{names + ": " + stop.what};
        }
        for (const std::string &problem : made.problems)
            Say("%s: %s\n", names.c_str(), problem.c_str());
        problems = problems || !made.problems.empty();
        const std::string with = compared ? " (compared with " + from + ")" : options.all ? "" : " (all of it: there is nothing to compare it with)";
        if (made.sections.empty()) {
            Say("%s: nothing is different%s, so it needs no file\n", names.c_str(), with.c_str());
            continue;
        }
        one.path = oneFile ? output : output / (std::string(converter.table) + ".toml");
        one.about = names + with + ": " + Count(made.count, made.what) + ", " + Count(values, "values");
        written.push_back(std::move(one));
    }
    for (const S_Written &one : written) {
        if (!options.force && fs::exists(one.path, error))
            throw S_Stop{one.path.string() + " is there already, so nothing was written: --force writes over it, --output FOLDER goes elsewhere"};
    }
    for (const S_Written &one : written) {
        WriteDiskFile(one.path, one.text);
        Say("%s\n    from %s\n", one.path.string().c_str(), one.about.c_str());
    }
    if (problems)
        Say("\nWhat is said above is not in the files, or not as it was.\n");
    if (isMod && !written.empty() && options.output.empty())
        Say("\nTake the whole tables out of the mod now: while they are there, they still take the place of other mods'.\n");
    return 0;
}

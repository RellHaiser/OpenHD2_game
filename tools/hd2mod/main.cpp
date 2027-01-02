// hd2mod: the tool for those who make mods for OpenHD2 (docs/Mods.md, "The tool hd2mod"). It is in the game's folder, beside the game,
// and needs nothing else.
#include <cstdio>
#include <exception>

#ifdef _WIN32
#include <windows.h>
#endif

#include "commands.h"
#include "game_folder.h"

namespace {

const char *const HELP = R"(hd2mod: makes, converts, checks and packs mods for OpenHD2

  hd2mod new MyMod             a folder for a new mod, in the game's Mods folder
      --id ID                  what other mods call it (as a rule its name in small letters)
      --name "MY MOD"          the name that players see

  hd2mod convert MyMod         a mod's whole tables (Tables\items.sav, FpvAnims.sav, IngameSounds.def, mpmaplist.txt ...) as small
                               files with only what it changes. Also one table, or a .dta
      --base OTHER             compared with this mod or table, not with the game's
      --all                    compared with nothing: every value
      --table items            only this table; or what a file of another name is
      --output FOLDER          where to (a .toml's name for one table)
      --force                  writes over what is there
      --encoding 1252          the code page of the names in it (as a rule 1250)

  hd2mod check [MyMod]         reads all tables as the game does and says what is wrong with the mods, or with one of them
  hd2mod values [items.27]     what the mods change: each value with its file and line, and which lower mods' it hides
      --mod MyMod              only what this mod has a value for

  hd2mod pack MyMod [X.dta]    packs the folder into an archive, for players
      --compression none       not compressed
      --force                  writes over X.dta

  hd2mod schema                what the tables can have, as JSON, for programs that edit them (tools/hd2mod/schema.md)

  --game FOLDER                the game's folder, when hd2mod is neither in it nor started there
  --profile NAME               check and values: with the mods of this profile

A mod is a path, or a name in the game's Mods folder. The guides: docs/Mods.md and docs/Data_Tables.md of OpenHD2.
)";

S_Options ReadOptions(int count, char **arguments)
{
    S_Options options;
    for (int i = 0; i < count; ++i) {
        const std::string word = arguments[i];
        if (word.compare(0, 2, "--") != 0) {
            options.words.push_back(word);
            continue;
        }
        if (word == "--all" || word == "--force") {
            (word == "--all" ? options.all : options.force) = true;
            continue;
        }
        std::string encoding;
        std::string *const value = word == "--game" ? &options.game : word == "--base" ? &options.base : word == "--output" || word == "--out" ? &options.output
                                 : word == "--table" ? &options.table : word == "--profile" ? &options.profile : word == "--id" ? &options.id
                                 : word == "--name" || word == "--mod" ? &options.name : word == "--compression" ? &options.compression
                                 : word == "--encoding" ? &encoding : nullptr;
        if (!value)
            throw S_Stop{word + " is not known: hd2mod without anything shows what there is"};
        if (++i == count)
            throw S_Stop{word + " needs something behind it"};
        *value = arguments[i];
        if (word == "--encoding") {
            if (encoding != "1250" && encoding != "1252" && encoding != "cp1250" && encoding != "cp1252")
                throw S_Stop{"--encoding is 1250 or 1252"};
            options.codePage = encoding.back() == '0' ? 1250 : 1252;
        }
    }
    return options;
}

// Started by a double click: its window closes with it.
bool HasOwnWindow()
{
#ifdef _WIN32
    DWORD processes[2];
    return GetConsoleProcessList(processes, 2) == 1;
#else
    return false;
#endif
}

int Run(int count, char **arguments)
{
    const std::string command = count > 1 ? arguments[1] : "";
    if (command.empty() || command == "help" || command == "--help" || command == "-h" || command == "/?") {
        std::fputs(HELP, stdout);
        return 0;
    }
    struct S_Command {
        const char *name;
        int (*run)(const S_Options &);
    };
    for (const S_Command &one : {S_Command{"new", NewMod}, {"convert", Convert}, {"check", Check}, {"values", ShowValues}, {"pack", Pack}, {"schema", ShowSchema}}) {
        if (command == one.name)
            return one.run(ReadOptions(count - 2, arguments + 2));
    }
    throw S_Stop{"there is no command " + command + ": hd2mod without anything shows what there is"};
}

}  // namespace

int main(int count, char **arguments)
{
    int result = 2;
#ifdef _WIN32
    // (The names of new entries and the texts are UTF-8.)
    const UINT codePage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        result = Run(count, arguments);
    } catch (const S_Stop &stop) {
        std::fflush(stdout);
        std::fprintf(stderr, "hd2mod: %s\n", Utf8(stop.what).c_str());
    } catch (const std::exception &error) {
        std::fflush(stdout);
        std::fprintf(stderr, "hd2mod: %s\n", Utf8(error.what()).c_str());
    }
#ifdef _WIN32
    SetConsoleOutputCP(codePage);
#endif
    if (HasOwnWindow()) {
        std::printf("\nhd2mod is for the command line: open one in the game's folder. Press Enter to close this window.\n");
        std::getchar();
    }
    return result;
}

// Tables\IngameSounds.def (see convert.h), as sound_table.cpp reads it.
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "convert.h"

namespace {

constexpr int TABLE = 1000, LINES = 0x41A, CHAPTER = 0x44C, GROUP = 0x4B0, GROUP_NAME = 0x4BA, SAMPLE = 0x514, ALWAYS = 0x51E, FILE_NAME = 0x578;
const char *const CHAPTERS[] = {"puppet_movement", "object_manipulation", "weapon_shooting", "weapon_manipulation", "bullet_hit", "falling_hit",
                                "explosion", "version", "vehicle_not_car", "speech", "interface", "action", "music", "weapon_shooting_dist"};
constexpr size_t CHAPTER_COUNT = sizeof CHAPTERS / sizeof CHAPTERS[0], GROUPS = 0x8000, LONGEST_FILE = 63;

// The numbers of a file: the chunk, what the game takes when there is none, and what a new sound of a sounds.toml has.
struct S_Number {
    const char *key;
    int id;
    const char *without, *start;
    int smallest, largest;
};
const S_Number NUMBERS[] = {
    {"near", 0x58C, "0.0", "0.0", 0, 100000},        {"far", 0x596, "20.0", "20.0", 0, 100000},
    {"volume", 0x5AA, "1.0", "1.0", 0, 100},         {"chance", 0x582, "100", "100", 0, 100},
    {"unknown_10", 0x5A0, "0.5", "0.0", -1000, 1000}, {"unknown_18", 0x5BE, "0.5", "0.0", -1000, 1000},
};
constexpr size_t NUMBER_COUNT = sizeof NUMBERS / sizeof NUMBERS[0];

struct S_SoundFile {
    std::string name;
    std::string numbers[NUMBER_COUNT];                  // as TOML
};
struct S_Group {
    std::string name;
    bool always = false;
    std::vector<S_SoundFile> files;
};
struct S_Table {
    std::vector<S_Group> chapters[CHAPTER_COUNT];
    std::map<int, int> lines;                           // how long each spoken line takes, in ms
};

bool ReadSoundFile(S_SoundFile &file, Bytes data, const std::string &where, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    const Bytes name = UpToNul(FindChunk(parts, FILE_NAME));
    if (name.empty() || name.size() > LONGEST_FILE || !IsPlain(name)) {
        problems.push_back(where + ": a file's name is empty, has more than 63 characters or other than plain ones: left out");
        return false;
    }
    file.name = std::string(name);
    for (size_t i = 0; i < NUMBER_COUNT; ++i) {
        const S_Number &number = NUMBERS[i];
        file.numbers[i] = number.without;
        const Bytes content = FindChunk(parts, number.id);
        if (content.size() < 4)
            continue;
        const float value = Get<float>(content);
        const bool whole = std::string(number.key) == "chance";
        const std::string text = whole ? std::to_string(Get<int32_t>(content)) : std::isfinite(value) ? NumberText(value) : "what is no number";
        const double read = std::strtod(text.c_str(), nullptr);
        if ((whole || std::isfinite(value)) && read >= number.smallest && read <= number.largest)
            file.numbers[i] = text;
        else
            problems.push_back(where + "." + number.key + ": " + text + " is not from " + std::to_string(number.smallest) + " to " +
                               std::to_string(number.largest) + ": " + number.without + " in its place");
    }
    return true;
}

S_Group ReadGroup(Bytes data, const std::string &where, Problems &problems)
{
    S_Group group;
    group.name = "#name error";
    for (const S_Chunk &chunk : Chunks(data, where, problems)) {
        S_SoundFile file;
        if (chunk.id == GROUP_NAME)
            group.name = std::string(UpToNul(chunk.content));
        else if (chunk.id == ALWAYS)
            group.always = !chunk.content.empty() && chunk.content[0] != 0;
        else if (chunk.id == SAMPLE && ReadSoundFile(file, chunk.content, where, problems))
            group.files.push_back(std::move(file));
    }
    return group;
}

S_Table ReadSounds(Bytes data, Problems &problems)
{
    const std::vector<S_Chunk> root = Chunks(data, "the file", problems);
    if (root.empty() || root[0].id != TABLE)
        throw S_Stop{"not a sound table"};
    S_Table table;
    size_t chapter = 0;
    for (const S_Chunk &chunk : Chunks(root[0].content, "the table", problems)) {
        if (chunk.id == LINES) {
            for (size_t at = 0; at + 8 <= chunk.content.size(); at += 8)
                table.lines[Get<int32_t>(chunk.content, at)] = Get<int32_t>(chunk.content, at + 4);
        } else if (chunk.id == CHAPTER) {
            if (chapter == CHAPTER_COUNT) {
                problems.push_back("there are more than 14 chapters: the rest is left out, nothing plays them");
                break;
            }
            std::vector<S_Group> &groups = table.chapters[chapter];
            const std::string name = CHAPTERS[chapter++];
            for (const S_Chunk &group : Chunks(chunk.content, name, problems)) {
                if (group.id == GROUP && groups.size() < GROUPS)
                    groups.push_back(ReadGroup(group.content, name + "." + std::to_string(groups.size()), problems));
            }
        }
    }
    for (auto line = table.lines.begin(); line != table.lines.end();) {
        if (line->first >= 0 && line->first < 1000000000 && line->second >= 0 && line->second <= 3600000) {
            ++line;
            continue;
        }
        problems.push_back("the spoken line " + std::to_string(line->first) + " takes " + std::to_string(line->second) + " ms: left out");
        line = table.lines.erase(line);
    }
    return table;
}

// As the game sees the names: without the characters that are not plain.
bool SameSound(std::string name, std::string other)
{
    for (std::string *text : {&name, &other})
        text->erase(std::remove_if(text->begin(), text->end(), [](char c) { return static_cast<unsigned char>(c) >= 0x80; }), text->end());
    return name == other;
}

std::vector<std::string> FileNames(const S_Group &group)
{
    std::vector<std::string> names;
    for (const S_SoundFile &file : group.files)
        names.push_back(Quoted(file.name));
    return names;
}

// All of a group, or what makes it of `old`. (`all`: also what a new one has without a word.)
S_Values GroupValues(const S_Group &group, const S_Group *old, bool all, int codePage)
{
    static const S_Group none;
    S_Values values;
    const bool isNew = !old || !SameSound(group.name, old->name);
    if (all || isNew || group.name != old->name)
        values.Set("name", NoteText(group.name.empty() ? "?" : group.name, codePage));
    if (isNew)
        old = &none;                                    // (nothing of another sound stays)
    if (all || FileNames(group) != FileNames(*old))
        values.Set("files", ListText(FileNames(group)));
    for (size_t i = 0; i < NUMBER_COUNT; ++i) {
        std::vector<std::string> numbers, kept;
        for (size_t file = 0; file < group.files.size(); ++file) {
            numbers.push_back(group.files[file].numbers[i]);
            // (Files in the place of others keep the numbers of those.)
            kept.push_back(old->files.empty() ? NUMBERS[i].start : old->files[std::min(file, old->files.size() - 1)].numbers[i]);
        }
        if (numbers.empty() || (!all && numbers == kept))
            continue;
        const bool same = std::all_of(numbers.begin(), numbers.end(), [&](const std::string &number) { return number == numbers[0]; });
        values.Set(NUMBERS[i].key, same ? numbers[0] : ListText(numbers));
    }
    if (all || group.always != old->always)
        values.Set("always_audible", FlagText(group.always));
    return values;
}

}  // namespace

S_Converted ConvertSounds(const Files &files, const Files *base, int codePage)
{
    S_Converted made;
    made.what = "sounds";
    const S_Table table = ReadSounds(TheFile(files, "ingamesounds.def"), made.problems);
    Problems none;
    const S_Table other = base ? ReadSounds(TheFile(*base, "ingamesounds.def"), none) : S_Table();
    for (size_t chapter = 0; chapter < CHAPTER_COUNT; ++chapter) {
        const std::vector<S_Group> &groups = table.chapters[chapter], &old = other.chapters[chapter];
        for (size_t number = 0; number < groups.size(); ++number) {
            const S_Values values = GroupValues(groups[number], number < old.size() ? &old[number] : nullptr, !base, codePage);
            if (!values.entries.empty())
                made.sections.push_back({{CHAPTERS[chapter], std::to_string(number)}, values});
        }
        if (old.size() <= groups.size())
            continue;
        made.problems.push_back(std::string(CHAPTERS[chapter]) + " has " + std::to_string(groups.size()) + " sounds, the other table " +
                                std::to_string(old.size()) + ": a file can only make the rest silent");
        for (size_t number = groups.size(); number < old.size(); ++number) {
            if (old[number].files.empty())
                continue;
            made.sections.push_back({{CHAPTERS[chapter], std::to_string(number)}, {}});
            made.sections.back().values.Set("files", "[]");
        }
    }
    made.count = made.sections.size();
    // (A line that has none takes the game 2 seconds, as one of 0.)
    std::map<int, int> lines = table.lines;
    for (const auto &line : other.lines)
        lines.insert({line.first, 0});
    S_Section lengths{{"speech_lengths"}, {}};
    for (const auto &line : lines) {
        const auto old = other.lines.find(line.first);
        if (old == other.lines.end() || old->second != line.second)
            lengths.values.entries.push_back({std::to_string(line.first), std::to_string(line.second), false, {}});
    }
    if (!lengths.values.entries.empty())
        made.sections.push_back(std::move(lengths));
    return made;
}

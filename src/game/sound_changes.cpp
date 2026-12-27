// OpenHD2's changes of the sound table (see sound_changes.h).
#include "game/sound_changes.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>

#include "game/data_tables.h"
#include "game/sound_table.h"
#include "game/table_check.h"

namespace {

using namespace table_check;
using toml_file::S_Value;

// The chapters' names in the file, by E_SoundChapter.
const char *const CHAPTERS[] = {
    "puppet_movement", "object_manipulation", "weapon_shooting", "weapon_manipulation", "bullet_hit", "falling_hit", "explosion",
    "version", "vehicle_not_car", "speech", "interface", "action", "music", "weapon_shooting_dist",
};
static_assert(sizeof CHAPTERS / sizeof *CHAPTERS == SOUND_CHAPTER_COUNT);

// How long the spoken lines take: ms by their numbers.
const char *const LINES = "speech_lengths";
constexpr float LONGEST_LINE = 3600000.0f;

constexpr int MAX_GROUPS = 0x8000;
constexpr size_t LONGEST_FILE = 63;

// The numbers of a group's files: one for all of them, or a list. (A list's last one counts for the files after it.)
struct S_Number {
    const char *key;
    float smallest, largest;
    void (*set)(S_SoundSample &sample, double number);
};
const S_Number NUMBERS[] = {
    {"near", 0.0f, 100000.0f, [](S_SoundSample &sample, double number) { sample.nearRange = static_cast<float>(number); }},
    {"far", 0.0f, 100000.0f, [](S_SoundSample &sample, double number) { sample.farRange = static_cast<float>(number); }},
    {"volume", 0.0f, 100.0f, [](S_SoundSample &sample, double number) { sample.volume = static_cast<float>(number); }},
    {"chance", 0.0f, 100.0f, [](S_SoundSample &sample, double number) { sample.probability = static_cast<int>(number); }},
    {"unknown_10", -1000.0f, 1000.0f, [](S_SoundSample &sample, double number) { sample.unknown10 = static_cast<float>(number); }},
    {"unknown_18", -1000.0f, 1000.0f, [](S_SoundSample &sample, double number) { sample.unknown18 = static_cast<float>(number); }},
};

const S_Number *FindNumber(const std::string &key)
{
    const auto *found = std::find_if(std::begin(NUMBERS), std::end(NUMBERS), [&](const S_Number &number) { return key == number.key; });
    return found != std::end(NUMBERS) ? found : nullptr;
}

// --- checking

bool CheckGroupValue(const std::string &key, const S_Value &value, const std::string &name, Problems &problems)
{
    if (key == "name")
        return IsRight(value.kind == toml_file::TEXT && !value.text.empty(), value, name, "a text", problems);
    if (key == "always_audible")
        return IsRight(value.kind == toml_file::FLAG, value, name, "true or false", problems);
    if (key == "files") {
        const bool right = value.kind == toml_file::ARRAY && std::all_of(value.elements.begin(), value.elements.end(), [](const S_Value &file) {
                               return IsName(file, LONGEST_FILE) && !file.text.empty();
                           });
        return IsRight(right, value, name, "a list of files' names, as [\"one.wav\", \"two.wav\"]", problems);
    }
    if (const S_Number *number = FindNumber(key)) {
        const auto isRight = [number](const S_Value &one) { return IsNumberIn(one, number->smallest, number->largest); };
        const bool right = value.kind == toml_file::ARRAY
                               ? !value.elements.empty() && std::all_of(value.elements.begin(), value.elements.end(), isRight)
                               : isRight(value);
        return IsRight(right, value, name,
                       "a number from " + NumberText(number->smallest) + " to " + NumberText(number->largest) +
                           ", or one for each file, as [1, 2]", problems);
    }
    Say(problems, value, name, "is not known");
    return false;
}

// The number of a spoken line; -1: none.
int LineNumber(const std::string &key)
{
    if (key.empty() || key.size() > 9 || key.find_first_not_of("0123456789") != std::string::npos)
        return -1;
    const int number = std::atoi(key.c_str());
    return std::to_string(number) == key ? number : -1;
}

void CheckSounds(S_Value &layer, Problems &problems)
{
    Keep(layer, [&](const std::string &section, S_Value &table) {
        const bool lines = section == LINES;
        if (!lines && std::find(std::begin(CHAPTERS), std::end(CHAPTERS), section) == std::end(CHAPTERS)) {
            Say(problems, table, section, "is not known");
            return false;
        }
        if (!IsTable(table, section, problems))
            return false;
        Keep(table, [&](const std::string &key, S_Value &value) {
            const std::string name = section + "." + key;
            if (lines) {
                if (LineNumber(key) < 0) {
                    Say(problems, value, name, "is not the number of a spoken line");
                    return false;
                }
                return IsRight(value.kind == toml_file::INTEGER && IsNumberIn(value, 0.0f, LONGEST_LINE), value, name,
                               "a whole number from 0 to " + NumberText(LONGEST_LINE) + " (ms)", problems);
            }
            if (EntryNumber(key, MAX_GROUPS) < 0) {
                Say(problems, value, name, "is not a sound: 0 to " + std::to_string(MAX_GROUPS - 1));
                return false;
            }
            if (!IsTable(value, name, problems))
                return false;
            Keep(value, [&](const std::string &part, S_Value &one) { return CheckGroupValue(part, one, name + "." + part, problems); });
            return true;
        });
        return true;
    });
}

// --- taking over

// The names in the game's table are in a code page, ours in UTF-8: what is no plain character in either does not count.
bool SameName(const std::string &name, const std::string &other)
{
    const auto plain = [](std::string text) {
        text.erase(std::remove_if(text.begin(), text.end(), [](char c) { return static_cast<unsigned char>(c) >= 0x80; }), text.end());
        return text;
    };
    return plain(name) == plain(other);
}

void SetFiles(S_SoundGroup &group, const std::vector<S_Value> &files)
{
    // (Each has the numbers of the one that was in its place, and those past the last one the last one's.)
    std::vector<S_SoundSample *> samples;
    for (size_t i = 0; i < files.size(); ++i) {
        auto *sample = new S_SoundSample;
        if (!group.samples.empty()) {
            const S_SoundSample &old = *group.samples[std::min(i, group.samples.size() - 1)];
            sample->probability = old.probability;
            sample->nearRange = old.nearRange;
            sample->farRange = old.farRange;
            sample->unknown10 = old.unknown10;
            sample->volume = old.volume;
            sample->unknown18 = old.unknown18;
        } else {
            sample->unknown10 = sample->unknown18 = 0.0f;       // (as nearly all of the original's have; nothing reads them)
        }
        sample->fileName = files[i].text.c_str();
        samples.push_back(sample);
    }
    group.Clear();
    group.samples.swap(samples);
}

void ChangeGroup(S_SoundGroup &group, const S_Value &changes)
{
    if (const S_Value *name = changes.Find("name"))
        group.name = name->text.c_str();
    if (const S_Value *always = changes.Find("always_audible"))
        group.alwaysAudible = always->flag;
    if (const S_Value *files = changes.Find("files"))
        SetFiles(group, files->elements);
    for (const S_Number &number : NUMBERS) {
        const S_Value *value = changes.Find(number.key);
        for (size_t i = 0; value && i < group.samples.size(); ++i) {
            const bool list = value->kind == toml_file::ARRAY;
            number.set(*group.samples[i], list ? value->elements[std::min(i, value->elements.size() - 1)].number : value->number);
        }
    }
}

void ChangeChapter(S_SoundChapter &chapter, const std::string &name, const S_Value &changes, Problems &problems)
{
    const size_t original = chapter.groups.size();
    for (const toml_file::S_Entry &entry : changes.entries) {
        const size_t number = static_cast<size_t>(EntryNumber(entry.key, MAX_GROUPS));
        const S_Value *called = entry.value.Find("name");
        if (number >= original) {
            // A new sound. (One for another mod's sound is not to make one when that mod is not there.)
            if (!called) {
                Say(problems, entry.value, name + "." + entry.key, "is a new sound and has no \"name\"");
                continue;
            }
            while (chapter.groups.size() <= number) {
                chapter.groups.push_back(new S_SoundGroup);
                chapter.groups.back()->name = "";
            }
        } else if (called && !SameName(called->text, chapter.groups[number]->name.c_str())) {
            // Another sound: nothing of the old one's stays.
            S_SoundGroup &group = *chapter.groups[number];
            if (!group.samples.empty())
                Say(problems, *called, name + "." + entry.key, "\"" + called->text + "\" takes the place of \"" + group.name.c_str() + "\"");
            group.Clear();
            group.alwaysAudible = false;
        }
        ChangeGroup(*chapter.groups[number], entry.value);
    }
}

}  // namespace

void ApplySoundChanges(C_SoundTable &table, Problems &problems)
{
    const S_Value values = data_tables::Read("sounds", &CheckSounds, problems, {{std::begin(CHAPTERS), std::end(CHAPTERS)}, "name"});
    for (int chapter = 0; chapter < SOUND_CHAPTER_COUNT; ++chapter) {
        if (const S_Value *changes = values.Find(CHAPTERS[chapter]))
            ChangeChapter(*table.GetChapter(chapter), CHAPTERS[chapter], *changes, problems);
    }
    if (const S_Value *lines = values.Find(LINES)) {
        for (const toml_file::S_Entry &line : lines->entries)
            table.SetDubbingSampleSize(LineNumber(line.key), static_cast<int>(line.value.integer));
    }
}

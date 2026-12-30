// The sets of sentences (see speech_table.h).
#include "game/speech_table.h"

#include <algorithm>
#include <cstdint>

#include "common/chunk.h"
#include "game/table_fields.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using table_fields::CheckTables;
using speech_table::S_Set;
using toml_file::S_Value;

// Chunks of Tables\speech.set: CHUNK_SPEECH_SETS holds one chunk per set (any id; the n-th is
// set n), each with the name and the sentences; a sentence chunk's id is the sentence, with one
// chunk per sample.
enum : uint16_t {
    CHUNK_SPEECH_SETS = 1000,
    CHUNK_SET_NAME_SIZE = 0,
    CHUNK_SET_NAME = 1,
    CHUNK_SET_SENTENCES = 2,
};

const char *const SPEECH_SET_FILE = "Tables\\speech.set";

constexpr int MAX_SETS = 1000;
constexpr int SENTENCES = 0x8A;                         // C_SpeechSet::SENTENCE_COUNT
constexpr size_t LONGEST_NAME = 63, MOST_SAMPLES = 100;

// Of C_SpeechSets::Acquire's (0x005afe00).
void ReadOriginal(std::vector<S_Set> &sets)
{
    C_chunk file;
    if (!file.Open(SPEECH_SET_FILE, false))
        return;
    uint16_t chunkId = 0;
    file.Descend(chunkId);
    if (chunkId != CHUNK_SPEECH_SETS) {
        file.Close();
        return;
    }
    // (One for the whole file, as the original's: a sample chunk short of its 4 bytes gives the last sample read
    // again. The original's starts undefined.)
    int sample = 0;
    while (!file.AtEnd() && file.Descend(chunkId)) {
        sets.emplace_back();
        S_Set &set = sets.back();
        while (!file.AtEnd() && file.Descend(chunkId)) {
            if (chunkId == CHUNK_SET_NAME_SIZE) {
                int nameSize = 0;
                file.Read(nameSize);
                file.Ascend();
            } else if (chunkId == CHUNK_SET_NAME) {
                // Fix: the original reads the name (nameSize bytes, unchecked) into a stack buffer
                // it never uses.
                char name[LONGEST_NAME + 1] = {};
                file.ReadString(name, static_cast<int>(sizeof name));
                set.name = name;
                file.Ascend();
            } else if (chunkId == CHUNK_SET_SENTENCES) {
                set.present = true;
                while (!file.AtEnd()) {
                    uint16_t sentence = 0;
                    file.Descend(sentence);
                    if (sentence < SENTENCES) {
                        std::vector<int> samples;
                        while (!file.AtEnd()) {
                            uint16_t sampleChunk;
                            file.Descend(sampleChunk);
                            file.Read(sample);
                            file.Ascend();
                            samples.push_back(sample);
                        }
                        if (!samples.empty())
                            set.sentences.emplace_back(sentence, std::move(samples));
                    }
                    file.Ascend();
                }
                file.Ascend();
            }
            // (Other chunks are not ascended: their content is read as the next chunks.)
        }
        file.Ascend();
    }
    file.Ascend();
    file.Close();
}

void CheckSets(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &section, S_Value &sets) {
        if (section != "sets")
            return false;
        if (!IsTable(sets, section, problems))
            return true;
        Keep(sets, [&](const std::string &number, S_Value &set) {
            const std::string name = section + "." + number;
            if (EntryNumber(number, MAX_SETS) < 0) {
                Say(problems, set, name, "is not known");
                return false;
            }
            if (!IsTable(set, name, problems))
                return false;
            Keep(set, [&](const std::string &key, S_Value &value) {
                const std::string whole = name + "." + key;
                if (key == "name")
                    return IsRight(IsName(value, LONGEST_NAME) && !value.text.empty(), value, whole, "a text of plain characters", problems);
                if (key == "like")
                    return table_records::IsLike(value, whole, MAX_SETS, problems);
                if (key != "sentences") {
                    Say(problems, value, whole, "is not known");
                    return false;
                }
                if (!IsTable(value, whole, problems))
                    return false;
                Keep(value, [&](const std::string &sentence, S_Value &samples) {
                    const std::string place = whole + "." + sentence;
                    if (EntryNumber(sentence, SENTENCES) < 0) {
                        Say(problems, samples, place, "is no sentence: 0 to " + std::to_string(SENTENCES - 1));
                        return false;
                    }
                    const bool right = samples.kind == toml_file::ARRAY && samples.elements.size() <= MOST_SAMPLES &&
                                       std::all_of(samples.elements.begin(), samples.elements.end(),
                                                   [](const S_Value &sample) { return IsInt32(sample) && sample.integer >= 0; });
                    return IsRight(right, samples, place, "a list of samples' numbers, as [91300031, 91300032]", problems);
                });
                return true;
            });
            return true;
        });
        return true;
    });
}

void ChangeSet(S_Set &set, const S_Value &value)
{
    set.present = true;
    if (const S_Value *name = value.Find("name"))
        set.name = name->text;
    for (const auto &change : table_records::ByNumber(value.Find("sentences"), SENTENCES)) {
        const int sentence = change.first;
        const auto isIt = [sentence](const std::pair<int, std::vector<int>> &one) { return one.first == sentence; };
        std::vector<int> samples;
        for (const S_Value &sample : change.second->elements)
            samples.push_back(static_cast<int>(sample.integer));
        // (In the place of the old ones.)
        auto place = std::find_if(set.sentences.begin(), set.sentences.end(), isIt);
        if (!samples.empty()) {
            if (place == set.sentences.end())
                place = set.sentences.insert(place, {sentence, {}});
            place->second = std::move(samples);
            ++place;
        }
        set.sentences.erase(std::remove_if(place, set.sentences.end(), isIt), set.sentences.end());
    }
}

}  // namespace

void speech_table::Read(std::vector<S_Set> &sets, std::vector<std::string> &problems)
{
    sets.clear();
    ReadOriginal(sets);
    const S_Value values = data_tables::Read("speech", &CheckSets, problems, {{"sets"}, "name"});
    const int original = static_cast<int>(sets.size());
    const auto at = [&](int number) -> S_Set & { return sets[static_cast<size_t>(number)]; };
    table_records::S_Records records;
    records.what = "set";
    records.has = [=](int number) { return number < original; };
    records.add = [&](int number) { sets.resize(std::max(sets.size(), static_cast<size_t>(number) + 1)); };
    records.name = [&](int number) { return at(number).name; };
    records.used = [&](int number) { return at(number).present; };
    records.clear = [&](int number) { at(number) = S_Set(); };
    records.copy = [&](int from, int to) { at(to) = S_Set(at(from)); };
    records.change = [&](int number, const S_Value &value) { ChangeSet(at(number), value); };
    table_records::Change(records, values.Find("sets"), "sets", MAX_SETS, problems);
}

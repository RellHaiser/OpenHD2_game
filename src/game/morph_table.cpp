// The faces and hands of the human models (see morph_table.h).
#include "game/morph_table.h"

#include <algorithm>
#include <cstring>

#include "game/table_fields.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using table_fields::CheckTables;
using toml_file::S_Value;

const char *const MORPH_FILE = "Tables\\morph.sav";
// The channels: MORPH_CHANNEL_* in human_morph.cpp; the others as they are numbered.
const char *const CHANNELS[MORPH_CHANNELS] = {"face", "eyes", "channel_2", "grip_2", "grip", "channel_5", "channel_6", "channel_7"};

void CheckGroups(S_Value &layer, Problems &problems)
{
    // A table of numbered tables.
    const auto numbered = [&problems](S_Value &table, const std::string &name, int limit, const auto &check) {
        if (!IsTable(table, name, problems))
            return false;
        Keep(table, [&](const std::string &key, S_Value &value) {
            const std::string whole = name + "." + key;
            if (EntryNumber(key, limit) < 0) {
                Say(problems, value, whole, "is not known: 0 to " + std::to_string(limit - 1));
                return false;
            }
            if (!IsTable(value, whole, problems))
                return false;
            check(value, whole);
            return true;
        });
        return true;
    };
    CheckTables(layer, problems, [&](const std::string &section, S_Value &groups) {
        if (section != "groups")
            return false;
        numbered(groups, section, MORPH_GROUPS, [&](S_Value &group, const std::string &name) {
            Keep(group, [&](const std::string &key, S_Value &states) {
                const std::string whole = name + "." + key;
                if (key != "states") {
                    Say(problems, states, whole, "is not known");
                    return false;
                }
                return numbered(states, whole, MORPH_STATES, [&](S_Value &state, const std::string &place) {
                    Keep(state, [&](const std::string &channel, S_Value &value) {
                        if (std::find(std::begin(CHANNELS), std::end(CHANNELS), channel) == std::end(CHANNELS)) {
                            Say(problems, value, place + "." + channel, "is not known");
                            return false;
                        }
                        const bool right = (value.kind == toml_file::FLAG && !value.flag) ||
                                           (value.kind == toml_file::ARRAY && !value.elements.empty() && value.elements.size() <= MORPH_TARGETS &&
                                            std::all_of(value.elements.begin(), value.elements.end(),
                                                        [](const S_Value &one) { return IsNumberIn(one, -10.0f, 10.0f); }));
                        return IsRight(right, value, place + "." + channel,
                                       "1 to " + std::to_string(MORPH_TARGETS) + " weights, as [0, 0.6, 0.4], or false", problems);
                    });
                });
            });
        });
        return true;
    });
}

}  // namespace

void morph_table::Read(S_MorphTable &table, std::vector<std::string> &problems)
{
    std::memset(&table, 0, sizeof table);
    std::string file;
    if (data_tables::ReadGameFile(MORPH_FILE, file)) {
        std::memcpy(table.weights, file.data(), std::min(file.size(), sizeof table.weights));
        if (file.size() > sizeof table.weights)
            std::memcpy(table.flags, file.data() + sizeof table.weights, std::min(file.size() - sizeof table.weights, sizeof table.flags));
    }
    const S_Value values = data_tables::Read("morphs", &CheckGroups, problems);
    for (const auto &group : table_records::ByNumber(values.Find("groups"), MORPH_GROUPS)) {
        for (const auto &state : table_records::ByNumber(group.second->Find("states"), MORPH_STATES)) {
            const int number = group.first * MORPH_STATES + state.first;
            S_MorphWeights &weights = table.weights[number];
            // (A state of a group that has none: all channels at rest, none set.)
            if (weights.valid != 1) {
                std::memset(weights.weights, 0, sizeof weights.weights);
                weights.valid = 1;
            }
            for (int channel = 0; channel < MORPH_CHANNELS; ++channel) {
                const S_Value *value = state.second->Find(CHANNELS[channel]);
                if (!value)
                    continue;
                table.flags[number].channels[channel] = value->kind == toml_file::ARRAY;
                for (size_t i = 0; value->kind == toml_file::ARRAY && i < MORPH_TARGETS; ++i)
                    weights.weights[channel][i] = i < value->elements.size() ? static_cast<float>(value->elements[i].number) : 0.0f;
            }
        }
    }
}

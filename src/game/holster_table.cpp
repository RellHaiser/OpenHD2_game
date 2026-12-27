// The holsters' table (see holster_table.h).
#include "game/holster_table.h"

#include <algorithm>

#include "game/table_check.h"

namespace equipment {

namespace {

using toml_file::S_Entry;
using toml_file::S_Value;
using namespace table_check;

// ASCII letters alone, as the file names are compared.
std::string Uppercase(std::string text)
{
    for (char &c : text) {
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
    }
    return text;
}

bool IsName(const S_Value &value)
{
    return value.kind == toml_file::TEXT && !value.text.empty() && value.text.size() < 64 &&
           std::all_of(value.text.begin(), value.text.end(), [](char c) { return c > ' ' && c < 0x7F; });
}

void CheckJoints(S_Value &joints, const std::string &name, Problems &problems)
{
    Keep(joints, [&](const std::string &key, S_Value &value) {
        return IsRight(IsName(value), value, name + "." + key, "the name of a joint", problems);
    });
}

// The nation's joints by frame, the model's; a frame's own when neither has it.
std::string JointOf(const std::string &frame, const std::string &joint, const S_Value *nation, const S_Value *model)
{
    for (const S_Value *table : {model, nation}) {
        const S_Value *joints = table ? table->Find("joints") : nullptr;
        if (const S_Value *own = joints ? joints->Find(frame) : nullptr)
            return own->text;
    }
    return joint;
}

}  // namespace

void CheckHolsterLayer(S_Value &layer, Problems &problems)
{
    Keep(layer, [&problems](const std::string &part, S_Value &table) {
        const bool frames = part == "frames", nations = part == "nations", models = part == "models";
        if (!frames && !nations && !models) {
            Say(problems, table, part, "is not known");
            return false;
        }
        if (!IsRight(table.kind == toml_file::TABLE, table, part, "a table", problems))
            return false;
        Keep(table, [&](const std::string &name, S_Value &entry) {
            const std::string full = part + "." + name;
            if (!IsRight(entry.kind == toml_file::TABLE, entry, full, "a table", problems))
                return false;
            Keep(entry, [&](const std::string &key, S_Value &value) {
                const std::string whole = full + "." + key;
                if (frames && key == "slot")
                    return IsRight(value.kind == toml_file::INTEGER && value.integer >= -1 &&
                                       value.integer < HOLSTER_FRAME_SLOTS,
                                   value, whole, "a slot from 0 to 13, or -1 for none", problems);
                if (frames && key == "joint")
                    return IsRight(IsName(value), value, whole, "the name of a joint", problems);
                if (models && key == "nation")
                    return IsRight(IsName(value), value, whole, "the name of a nation", problems);
                if (models && key == "set")
                    return IsRight(IsName(value) || (value.kind == toml_file::TEXT && value.text.empty()), value, whole,
                                   "the name of a model, or \"\" for none", problems);
                if (!frames && key == "joints") {
                    if (!IsRight(value.kind == toml_file::TABLE, value, whole, "a table", problems))
                        return false;
                    CheckJoints(value, whole, problems);
                    return true;
                }
                Say(problems, value, whole, "is not known");
                return false;
            });
            return true;
        });
        // A file's names are the same in any case: one spelling, so that a later layer finds an earlier one's.
        if (models) {
            for (S_Entry &entry : table.entries)
                entry.key = Uppercase(entry.key);
        }
        return true;
    });
}

std::vector<S_HolsterModel> ReadHolsterModels(const S_Value &values, Problems &problems)
{
    std::vector<S_HolsterFrame> frames;
    if (const S_Value *table = values.Find("frames")) {
        for (const S_Entry &entry : table->entries) {
            const S_Value *slot = entry.value.Find("slot"), *joint = entry.value.Find("joint");
            if (!slot || !joint)
                Say(problems, entry.value, "frames." + entry.key, "has no slot or no joint");
            else if (slot->integer >= 0)
                frames.push_back({static_cast<int>(slot->integer), entry.key, joint->text});
        }
    }
    std::sort(frames.begin(), frames.end(), [](const S_HolsterFrame &a, const S_HolsterFrame &b) {
        return a.slot != b.slot ? a.slot < b.slot : a.name < b.name;
    });

    std::vector<S_HolsterModel> models;
    const S_Value *nations = values.Find("nations"), *table = values.Find("models");
    if (!table)
        return models;
    for (const S_Entry &entry : table->entries) {
        S_HolsterModel model;
        model.model = entry.key;
        const S_Value *nation = nullptr;
        if (const S_Value *name = entry.value.Find("nation")) {
            model.nation = name->text;
            nation = nations ? nations->Find(name->text) : nullptr;
            if (!nation)
                Say(problems, *name, "models." + entry.key + ".nation", "is not one of [nations]: " + name->text);
        }
        if (const S_Value *set = entry.value.Find("set"))
            model.set = set->text;
        model.frames = frames;
        for (S_HolsterFrame &frame : model.frames)
            frame.joint = JointOf(frame.name, frame.joint, nation, &entry.value);
        models.push_back(std::move(model));
    }
    return models;
}

}  // namespace equipment

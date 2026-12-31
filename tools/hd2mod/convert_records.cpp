// The original's tables of numbered records: effects, tyres, soldiers, kits, voices, faces, cameras and air support
// (see convert.h).
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "common/toml_file.h"
#include "convert.h"
#include "game/data_tables.h"

namespace {

constexpr double MANY = 100000, LONG = 3600000, WIDE = 10000, TURNS = 36000, UNKNOWN = 10000000;
const char *const ZERO = "[0.0, 0.0, 0.0]";

template <class F> S_Converted ConvertRecords(const Files &files, const Files *base, const char *file, const char *table, const char *what,
                                              const S_RecordRules &rules, F read)
{
    S_Converted made;
    made.what = what;
    const Records records = read(Bytes(TheFile(files, file)), made.problems);
    Problems none;
    Records others;
    if (base)
        others = read(Bytes(TheFile(*base, file)), none);
    made.sections = RecordSections(table, records, base ? &others : nullptr, rules, made.problems);
    made.count = CountRecords(made.sections);
    return made;
}

// The one chunk that has the table.
std::vector<S_Chunk> InTable(Bytes data, int id, const char *what, Problems &problems)
{
    const std::vector<S_Chunk> root = Chunks(data, "the file", problems);
    if (root.empty() || (id >= 0 && root[0].id != id))
        throw S_Stop{std::string("not a table of ") + what};
    return Chunks(root[0].content, "the table", problems);
}

Bytes NameOr(Bytes data, Bytes without)
{
    const Bytes name = UpToNul(data);
    return name.empty() ? without : name;
}

// A name in a place of fixed size, which has other characters than plain ones as "?".
std::string RecordName(Bytes data, size_t size)
{
    std::string name(UpToNul(Part(data, 0, size)).substr(0, size - 1));
    for (char &c : name) {
        if (static_cast<unsigned char>(c) >= 0x80)
            c = '?';
    }
    return Quoted(name.empty() ? "?" : name);
}

// --- effects.def, as particle_table.cpp reads it ---------------------------------------------------------------------------

constexpr int EFFECTS = 1000, EFFECT = 0x3F2, LOOK = 100, EFFECT_NAME = 0x65, TEXTURE = 0x66, KIND = 0x67, RANGE = 0x68, BLEND = 0x69;
constexpr int KIND_PARAMS = 0xC8, KIND_NAME = 0xC9, FRAMES = 0xCA, PHASE = 0xCB, KIND_FLAGS = 0xCC;
constexpr int PHASE_PARAMS = 0x12C, PHASE_NAME = 0x12D, PHASE_UNKNOWN = 0x12E;
const char *const BLENDS[] = {"opaque", "normal", "add", "custom"};

const S_Field KIND_FIELDS[] = {
    {"burst", FIELD_INT, 0, MANY, "0"}, {"burst_more", FIELD_INT, 0, MANY, "0"}, {"rate", FIELD_INT, 0, MANY, "0"},
    {"unknown_30", FIELD_INT, -MANY, MANY, "0"}, {"fade_start", FIELD_INT, 0, LONG, "0"}, {"fade_rate", FIELD_INT, 0, MANY, "0"},
    {"repeat", FIELD_INT, -1, MANY, "0"}, {"delay", FIELD_INT, 0, LONG, "0"}, {"position", FIELD_VECTOR, -WIDE, WIDE, ZERO},
    {"position_spread", FIELD_VECTOR, -WIDE, WIDE, ZERO}, {"size", FIELD_FLOAT, -WIDE, WIDE, "1.0"}, {"size_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"},
    {"speed", FIELD_FLOAT, -WIDE, WIDE, "1.0"}, {"speed_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"}, {"opacity", FIELD_FLOAT, 0, 1, "1.0"},
    {"opacity_spread", FIELD_FLOAT, -1, 1, "0.0"}, {"angle", FIELD_DEGREES, -TURNS, TURNS, "0.0"}, {"angle_spread", FIELD_DEGREES, -TURNS, TURNS, "0.0"},
};
const S_Field PHASE_FIELDS[] = {
    {"direction", FIELD_VECTOR, -WIDE, WIDE, ZERO}, {"direction_spread", FIELD_VECTOR, -WIDE, WIDE, ZERO}, {"duration", FIELD_INT, 0, LONG, "1000"},
    {"duration_spread", FIELD_INT, 0, LONG, "0"}, {"gravity", FIELD_FLOAT, -WIDE, WIDE, "0.0"}, {"spin", FIELD_DEGREES, -TURNS, TURNS, "0.0"},
    {"spin_spread", FIELD_DEGREES, -TURNS, TURNS, "0.0"}, {"end_size", FIELD_FLOAT, -WIDE, WIDE, "1.0"},
    {"end_size_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"}, {"color", FIELD_VECTOR, 0, 1, "[0.5, 0.5, 0.5]"}, {"color_spread", FIELD_VECTOR, -1, 1, ZERO},
    {"end_opacity", FIELD_FLOAT, 0, 1, "0.0"}, {"end_opacity_spread", FIELD_FLOAT, -1, 1, "0.0"}, {"acceleration", FIELD_FLOAT, -WIDE, WIDE, "0.0"},
    {"acceleration_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"},
};
const S_Field PHASE_UNKNOWN_FIELDS[] = {{"unknown_70", FIELD_FLOAT, -MANY, MANY, "1.0"}, {"unknown_74", FIELD_FLOAT, -MANY, MANY, "0.0"}};
const S_Field BLEND_FIELDS[] = {{"source_blend", FIELD_INT, 1, 13, "5"}, {"target_blend", FIELD_INT, 1, 13, "6"}};
const S_Field RANGE_FIELDS[] = {{"range", FIELD_FLOAT, 0, WIDE, "20.0"}, {"unknown_1c", FIELD_FLOAT, -MANY, MANY, "50.0"}};
const S_Field PICTURE_FIELDS[] = {{"0", FIELD_FLOAT, -100, 100, "0.0"}, {"1", FIELD_FLOAT, -100, 100, "0.0"}, {"2", FIELD_FLOAT, -100, 100, "0.0"},
                                  {"3", FIELD_FLOAT, -100, 100, "0.0"}};

// The part of a picture: [left, top, right, bottom].
std::string PictureText(Bytes data, const std::string &where, Problems &problems)
{
    S_Values numbers;
    ReadFields(numbers, data, PICTURE_FIELDS, where, problems);
    std::vector<std::string> texts;
    for (const S_Entry &entry : numbers.entries)
        texts.push_back(entry.text);
    return ListText(texts);
}

S_Values ReadPhase(Bytes data, const std::string &where, int codePage, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    S_Values values;
    const Bytes name = UpToNul(FindChunk(parts, PHASE_NAME));
    if (!name.empty())
        values.Set("name", NoteText(name, codePage));
    ReadFields(values, FindChunk(parts, PHASE_PARAMS), PHASE_FIELDS, where, problems);
    ReadFields(values, FindChunk(parts, PHASE_UNKNOWN), PHASE_UNKNOWN_FIELDS, where, problems);
    return values;
}

S_Values ReadKind(Bytes data, const std::string &where, int codePage, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    S_Values values;
    const Bytes name = UpToNul(FindChunk(parts, KIND_NAME));
    if (!name.empty())
        values.Set("name", NoteText(name, codePage));
    values.Set("world_space", FlagText(GetOr<char>(FindChunk(parts, KIND_FLAGS), 0) != 0));
    ReadFields(values, FindChunk(parts, KIND_PARAMS), KIND_FIELDS, where, problems);
    const Bytes pictures = FindChunk(parts, FRAMES);
    const bool has = pictures.size() >= 12;
    const int loop = has ? Get<int32_t>(pictures) : 0, time = has ? Get<int32_t>(pictures, 4) : 100, count = has ? Get<int32_t>(pictures, 8) : 0;
    std::vector<std::string> frames;
    for (size_t at = 12; static_cast<int>(frames.size()) < count && at + 16 <= pictures.size(); at += 16)
        frames.push_back(PictureText(pictures.substr(at, 16), where + ".frames", problems));
    if (!frames.empty())
        values.Set("frames", ListText(frames));
    const int loopFrame = std::min(std::max(loop, 0), std::max(static_cast<int>(frames.size()) - 1, 0));
    const int frameTime = std::min(std::max(time, 1), static_cast<int>(LONG));
    values.Set("loop_frame", std::to_string(loopFrame));
    values.Set("frame_time", std::to_string(frameTime));
    if (!frames.empty() && (loopFrame != loop || frameTime != time))
        problems.push_back(where + ": loop_frame " + std::to_string(loop) + " or frame_time " + std::to_string(time) + " cannot be");
    S_Values phases;
    for (const S_Chunk &part : parts) {
        if (part.id != PHASE)
            continue;
        const std::string number = std::to_string(phases.entries.size());
        phases.entries.push_back({number, "", true, ReadPhase(part.content, where + ".phases." + number, codePage, problems)});
    }
    values.Table("phases") = std::move(phases);
    return values;
}

S_Values ReadEffect(Bytes data, const std::string &where, int codePage, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    const Bytes look = FindChunk(parts, LOOK);
    const bool lit = look.size() >= 5 && look[0] != 0;
    int blend = look.size() >= 5 ? Get<int32_t>(look, 1) : 1;
    if (blend < 0 || blend >= 4) {
        problems.push_back(where + ": its way to blend, " + std::to_string(blend) + ", is not known: normal in its place");
        blend = 1;
    }
    S_Values values;
    values.Set("name", NoteText(NameOr(FindChunk(parts, EFFECT_NAME), "?"), codePage));
    values.Set("texture", FileText(FindChunk(parts, TEXTURE), where + ".texture", problems));
    values.Set("lit", FlagText(lit));
    values.Set("blend", Quoted(BLENDS[blend]));
    ReadFields(values, FindChunk(parts, BLEND), BLEND_FIELDS, where, problems);
    ReadFields(values, FindChunk(parts, RANGE), RANGE_FIELDS, where, problems);
    S_Values kinds;
    for (const S_Chunk &part : parts) {
        if (part.id != KIND)
            continue;
        const std::string number = std::to_string(kinds.entries.size());
        kinds.entries.push_back({number, "", true, ReadKind(part.content, where + ".kinds." + number, codePage, problems)});
    }
    values.Table("kinds") = std::move(kinds);
    return values;
}

// --- effects_car.def: S_CarEffectDef --------------------------------------------------------------------------------------

constexpr size_t CAR_EFFECT_SIZE = 0xF0, CAR_NAME_SIZE = 0x20, CAR_PICTURE = 0x60, CAR_FLAGS = 0x98;
constexpr uint32_t CAR_SORTED = 0x100;
struct S_CarField {
    size_t at;
    S_Field field;
};
const S_CarField CAR_FIELDS[] = {
    {0x40, {"start_color", FIELD_VECTOR, 0, 1, ZERO}},
    {0x50, {"end_color", FIELD_VECTOR, 0, 1, ZERO}},
    {0x70, {"interval", FIELD_INT, 0, LONG, "0"}},
    {0x74, {"interval_more", FIELD_INT, 0, LONG, "0"}},
    {0x78, {"life", FIELD_INT, 0, LONG, "0"}},
    {0x7C, {"life_more", FIELD_INT, 0, LONG, "0"}},
    {0x80, {"growth_least", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0x84, {"growth_most", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0x88, {"position_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0x8C, {"direction_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0x90, {"turn_interval", FIELD_INT, 0, LONG, "0"}},
    {0x94, {"turn_interval_more", FIELD_INT, 0, LONG, "0"}},
    {0xA0, {"turn_spread", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0xA4, {"fade_in", FIELD_FLOAT, -1, 1, "0.0"}},
    {0xA8, {"fade_out", FIELD_FLOAT, -1, 1, "0.0"}},
    {0xAC, {"opacity", FIELD_FLOAT, 0, 1, "0.0"}},
    {0xB0, {"start_velocity", FIELD_VECTOR, -WIDE, WIDE, ZERO}},
    {0xBC, {"end_velocity", FIELD_VECTOR, -WIDE, WIDE, ZERO}},
    {0xC8, {"spin_least", FIELD_DEGREES, -TURNS, TURNS, "0.0"}},
    {0xCC, {"spin_most", FIELD_DEGREES, -TURNS, TURNS, "0.0"}},
    {0xD4, {"start_size", FIELD_FLOAT, -WIDE, WIDE, "0.0"}},
    {0x9C, {"unknown_9c", FIELD_INT, 0, UNKNOWN, "0"}},
    {0xD0, {"unknown_d0", FIELD_INT, 0, UNKNOWN, "0"}},
    {0xD8, {"unknown_d8", FIELD_INT, 0, UNKNOWN, "0"}},
};

std::string CarTexture(Bytes data, const std::string &where, Problems &problems)
{
    const Bytes name = UpToNul(data.substr(0, CAR_NAME_SIZE));
    if (name.size() >= CAR_NAME_SIZE || !IsPlain(name)) {
        problems.push_back(where + ": a file's name is too long or has other than plain characters: left out");
        return "\"\"";
    }
    return Quoted(std::string(name));
}

S_Values ReadCarEffect(Bytes data, const std::string &where, Problems &problems)
{
    S_Values values;
    values.Set("texture", CarTexture(data, where, problems));
    values.Set("alpha_texture", CarTexture(data.substr(CAR_NAME_SIZE), where, problems));
    for (const S_CarField &field : CAR_FIELDS)
        ReadFields(values, data.substr(field.at), &field.field, 1, where, problems);
    values.Set("picture", PictureText(data.substr(CAR_PICTURE, 16), where + ".picture", problems));
    const uint32_t flags = Get<uint32_t>(data, CAR_FLAGS);
    const uint32_t blend = flags & 7;
    values.Set("blend", Quoted(blend == 1 ? "opaque" : blend == 2 ? "normal" : "add"));
    values.Set("sorted", FlagText((flags & CAR_SORTED) != 0));
    if (blend > 2 || flags & ~(7 | CAR_SORTED))
        problems.push_back(where + ": its flags, " + Hex(flags) + ", are not all known: " + values.Text("blend") + " in their place");
    return values;
}

// --- tyres.bin -------------------------------------------------------------------------------------------------------------

constexpr int TYRE_VERSION = 1, TYRE_MATERIALS = 256, TYRE_MAX_ID = 100000;
constexpr size_t TYRE_NAME_SIZE = 0x20;
const S_Field TYRE_FIELDS[] = {
    {"most_grip", FIELD_FLOAT, 0.001, 1000, "12.0"}, {"peak_slip", FIELD_FLOAT, 0.1, 180, "9.0"}, {"full_slip", FIELD_FLOAT, 0.1, 180, "30.0"},
    {"slide_grip", FIELD_FLOAT, 0, 1, "0.9"}, {"tilt_grip", FIELD_FLOAT, 0, 1, "0.5"}, {"grip_along", FIELD_FLOAT, 0.001, 100, "1.2"},
    {"grip_across", FIELD_FLOAT, 0.001, 100, "1.2"}, {"rolling", FIELD_FLOAT, 0, 100, "0.02"}, {"rim_most_grip", FIELD_FLOAT, 0.001, 1000, "10.0"},
    {"rim_grip_along", FIELD_FLOAT, 0.001, 100, "0.9"}, {"rim_grip_across", FIELD_FLOAT, 0.001, 100, "0.9"}, {"rim_rolling", FIELD_FLOAT, 0, 100, "0.1"},
};

Records ReadTyres(Bytes data, Problems &problems)
{
    if (GetOr<int32_t>(data, 0) != TYRE_VERSION)
        throw S_Stop{"not a table of tyres"};
    const int count = Get<int32_t>(data, 4);
    Records types;
    size_t at = 8;
    for (int i = 0; i < count; ++i) {
        const Bytes name = Part(data, at + 4, TYRE_NAME_SIZE);
        const int number = Get<int32_t>(data, at + 4 + TYRE_NAME_SIZE), entries = Get<int32_t>(data, at + 8 + TYRE_NAME_SIZE);
        at += 12 + TYRE_NAME_SIZE;
        const std::string where = "types." + std::to_string(number);
        S_Values values;
        values.Set("name", RecordName(name, TYRE_NAME_SIZE));
        S_Values &surfaces = values.Table("surfaces");
        for (int entry = 0; entry < entries; ++entry) {
            const int material = Get<int32_t>(data, at);
            const uint32_t size = Get<uint32_t>(data, at + 4);
            S_Values surface;
            ReadFields(surface, Part(data, at + 8, size), TYRE_FIELDS, where + ".surfaces." + std::to_string(material), problems);
            at += 8 + size;
            if (material >= 0 && material < TYRE_MATERIALS)
                surfaces.Table(std::to_string(material)) = std::move(surface);     // (the last one counts)
            else
                problems.push_back(where + ": there is no material " + std::to_string(material) + ": left out");
        }
        if (number >= 0 && number < TYRE_MAX_ID)
            types[number] = std::move(values);
        else
            problems.push_back(where + ": the number is not from 0 to 99999: left out");
    }
    return types;
}

// --- HumanStore.def, as profile_roster.cpp reads it ---------------------------------------------------------------------------

constexpr int FIRST_NAME = 0x2396, LAST_NAME = 0x23A0, NICKNAME = 0x23AA, FACE = 0x23F0, STATS = 0x26AD, MEDAL = 0x26FC, MEDALS = 12;
struct S_NumberChunk {
    int id;
    S_Field field;
};
const S_NumberChunk SOLDIER_NUMBERS[] = {
    {0x26DE, {"rank", FIELD_INT, 0, 7, "0"}},
    {0x26F3, {"experience", FIELD_INT, 0, 1000000, "0"}},
    {0x26F4, {"missions", FIELD_INT, 0, 1000000, "0"}},
    {0x26F5, {"campaign_missions", FIELD_INT, 0, 1000000, "0"}},
};
const S_Field STAT_FIELDS[] = {
    {"text", FIELD_INT, -1, 900000000, "-1"}, {"health", FIELD_FLOAT, 0, 100000, "0.0"}, {"strength", FIELD_FLOAT, 0, 1000, "0.0"},
    {"endurance", FIELD_FLOAT, 0, 100, "0.0"}, {"morale", FIELD_FLOAT, 0, 100, "0.0"}, {"shooting", FIELD_FLOAT, 0, 100, "0.0"},
    {"skill_5", FIELD_FLOAT, 0, 100, "0.0"}, {"stealth", FIELD_FLOAT, 0, 100, "0.0"}, {"first_aid", FIELD_FLOAT, 0, 100, "0.0"},
    {"lockpicking", FIELD_FLOAT, 0, 100, "0.0"},
};

S_Values ReadSoldier(Bytes data, const std::string &where, int codePage, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    S_Values values;
    const auto name = [&](int id, const char *key, const char *without) {
        values.Set(key, NoteText(UpToNul(HasChunk(parts, id) ? FindChunk(parts, id) : Bytes(without)), codePage));
    };
    name(FIRST_NAME, "first_name", "First");
    name(LAST_NAME, "last_name", "Last");
    name(NICKNAME, "nickname", "");
    name(FACE, "face", "x_f_001.bmp");
    for (const S_NumberChunk &number : SOLDIER_NUMBERS)
        ReadFields(values, FindChunk(parts, number.id), &number.field, 1, where, problems);
    std::vector<std::string> medals;
    for (const S_Chunk &part : parts) {
        const int medal = part.id == MEDAL ? GetOr<int32_t>(part.content, -1) : -1;
        if (medal >= 0 && medal < MEDALS)
            medals.push_back(std::to_string(medal));
    }
    values.Set("medals", ListText(medals));
    if (!HasChunk(parts, STATS))
        problems.push_back(where + ": its skills are missing, or in an older form that this does not read");
    ReadFields(values, FindChunk(parts, STATS), STAT_FIELDS, where, problems);
    return values;
}

// --- presets.def: S_LoadoutPreset -----------------------------------------------------------------------------------------------

constexpr size_t KIT_SIZE = 0x1B8, KIT_NAME_SIZE = 0x20, KIT_BELT = 0x34, KIT_PACK = 0xA8, KIT_FLAGS = 0x1AC;
constexpr int BELT_ITEMS = 14, PACK_ITEMS = 32, LAST_ITEM = 32767, MOST_ITEMS = 100000;
const S_Field KIT_PLACES[] = {
    {"head", FIELD_INT, -1, LAST_ITEM, "-1"}, {"hands", FIELD_INT, -1, LAST_ITEM, "-1"}, {"long_gun", FIELD_INT, -1, LAST_ITEM, "-1"},
    {"uniform", FIELD_INT, -1, LAST_ITEM, "-1"}, {"backpack", FIELD_INT, -1, LAST_ITEM, "-1"},
};
const S_Field KIT_REST[] = {{"text", FIELD_INT, -1, 900000000, "-1"}, {"soldier", FIELD_INT, 0, 999, "0"}};
struct S_KitUse {
    uint32_t flag;
    const char *name;
};
const S_KitUse KIT_USES[] = {{0x01, "campaign"}, {0x04, "listed"}, {0x02, "network"}, {0x10, "axis"}, {0x20, "allied"}, {0x40, "deathmatch"}};

std::string KitItems(Bytes data, size_t at, int most, const std::string &where, Problems &problems)
{
    const int count = Get<int32_t>(data, at);
    std::vector<std::string> items;
    bool right = count <= most;
    for (int i = 0; i < std::min(count, most); ++i) {
        const int item = Get<int32_t>(data, at + 4 + 8 * static_cast<size_t>(i)), amount = Get<int32_t>(data, at + 8 + 8 * static_cast<size_t>(i));
        if (item >= 0 && item <= LAST_ITEM && amount >= 1 && amount <= MOST_ITEMS)
            items.push_back("[" + std::to_string(item) + ", " + std::to_string(amount) + "]");
        else
            right = false;
    }
    if (!right)
        problems.push_back(where + ": some of its " + std::to_string(count) + " items cannot be: left out");
    return ListText(items);
}

// How many kits there are, and the size of each: an older version's is smaller.
size_t KitCount(Bytes data, size_t &size)
{
    const int version = GetOr<int32_t>(data, -1);
    size = version == 0 ? 0x1B0 : version == 1 ? 0x1B4 : KIT_SIZE;
    const int count = Get<int32_t>(data, 4);
    if (count < 0 || data.size() < 8 + size * static_cast<size_t>(count))
        throw S_Stop{"not a table of kits"};
    return static_cast<size_t>(count);
}

Records ReadKits(Bytes data, Problems &problems)
{
    size_t size;
    const size_t count = KitCount(data, size);
    Records kits;
    for (size_t number = 0; number < count; ++number) {
        // (What an older version has not: no text, the first soldier.)
        std::string kit(data.substr(8 + number * size, size));
        const int32_t rest[2] = {-1, 0};
        const size_t missing = KIT_SIZE - size;
        kit.append(reinterpret_cast<const char *>(rest) + sizeof rest - missing, missing);
        const std::string where = "presets." + std::to_string(number);
        const uint32_t flags = Get<uint32_t>(kit, KIT_FLAGS);
        uint32_t known = 0;
        std::vector<std::string> uses;
        for (const S_KitUse &use : KIT_USES) {
            known |= use.flag;
            if (flags & use.flag)
                uses.push_back(Quoted(use.name));
        }
        if (flags & ~known)
            problems.push_back(where + ": its flags, " + Hex(flags) + ", are not all known");
        S_Values &values = kits[static_cast<int>(number)];
        values.Set("name", RecordName(kit, KIT_NAME_SIZE));
        values.Set("uses", ListText(uses));
        ReadFields(values, Part(kit, KIT_NAME_SIZE), KIT_PLACES, where, problems);
        values.Set("belt", KitItems(kit, KIT_BELT, BELT_ITEMS, where + ".belt", problems));
        values.Set("pack", KitItems(kit, KIT_PACK, PACK_ITEMS, where + ".pack", problems));
        ReadFields(values, Part(kit, KIT_FLAGS + 4), KIT_REST, where, problems);
    }
    return kits;
}

// --- speech.set, as speech_table.cpp reads it ---------------------------------------------------------------------------------

constexpr int SPEECH_SETS = 1000, SPEECH_NAME = 1, SENTENCES = 2, SENTENCE_COUNT = 0x8A;
constexpr size_t MOST_SAMPLES = 100;

S_Values ReadVoice(Bytes data, const std::string &where, int codePage, Problems &problems)
{
    const std::vector<S_Chunk> parts = Chunks(data, where, problems);
    S_Values values;
    values.Set("name", NoteText(NameOr(FindChunk(parts, SPEECH_NAME), "?"), codePage));
    S_Values &sentences = values.Table("sentences");
    for (const S_Chunk &sentence : Chunks(FindChunk(parts, SENTENCES), where, problems)) {
        const std::string number = std::to_string(sentence.id);
        std::vector<std::string> samples;
        bool right = sentence.id < SENTENCE_COUNT;
        for (const S_Chunk &sample : Chunks(sentence.content, where + ".sentences." + number, problems)) {
            if (sample.content.size() < 4)
                continue;
            samples.push_back(std::to_string(Get<int32_t>(sample.content)));
            right = right && Get<int32_t>(sample.content) >= 0;
        }
        if (!right || samples.size() > MOST_SAMPLES) {
            problems.push_back(where + ": the sentence " + number + " cannot be: left out");
        } else if (!samples.empty()) {
            // (One that is there twice has the samples of both.)
            const std::string before = sentences.Text(number), more = ListText(samples);
            sentences.Set(number, before.empty() ? more : before.substr(0, before.size() - 1) + ", " + more.substr(1));
        }
    }
    return values;
}

// --- morph.sav: morph_table.h -----------------------------------------------------------------------------------------------------

constexpr size_t MORPH_GROUPS = 5, MORPH_STATES = 19, MORPH_CHANNELS = 8, MORPH_TARGETS = 8, WEIGHTS_SIZE = 0x108, FLAGS_SIZE = 0x20, FLAGS_AT = 0x0C;
const char *const CHANNEL_NAMES[MORPH_CHANNELS] = {"face", "eyes", "channel_2", "grip_2", "grip", "channel_5", "channel_6", "channel_7"};

Records ReadFaces(Bytes data)
{
    constexpr size_t COUNT = MORPH_GROUPS * MORPH_STATES;
    if (data.size() != COUNT * (WEIGHTS_SIZE + FLAGS_SIZE))
        throw S_Stop{"not a table of faces"};
    Records groups;
    for (size_t number = 0; number < COUNT; ++number) {
        const Bytes weights = data.substr(number * WEIGHTS_SIZE, WEIGHTS_SIZE);
        const Bytes flags = data.substr(COUNT * WEIGHTS_SIZE + number * FLAGS_SIZE, FLAGS_SIZE);
        if (Get<int32_t>(weights, MORPH_CHANNELS * MORPH_TARGETS * 4) != 1)
            continue;                                   // no such state
        S_Values &state = groups[static_cast<int>(number / MORPH_STATES)].Table("states").Table(std::to_string(number % MORPH_STATES));
        for (size_t channel = 0; channel < MORPH_CHANNELS; ++channel) {
            if (!flags[FLAGS_AT + channel])
                continue;
            // (What the model has no shape for was never set.)
            std::vector<float> parts;
            for (size_t i = 0; i < MORPH_TARGETS; ++i) {
                const float value = Get<float>(weights, (channel * MORPH_TARGETS + i) * 4);
                parts.push_back(std::isfinite(value) && std::fabs(value) <= 10.0f ? value : 0.0f);
            }
            while (parts.size() > 1 && parts.back() == 0.0f && !std::signbit(parts.back()))
                parts.pop_back();
            std::vector<std::string> texts;
            for (const float part : parts)
                texts.push_back(NumberText(part));
            state.Set(CHANNEL_NAMES[channel], ListText(texts));
        }
    }
    return groups;
}

// --- gamecam.set: S_CameraSettings (camera_module.h) -------------------------------------------------------------------------------

constexpr size_t VIEWS = 11, VIEW_SIZE = 0x20;
constexpr uint32_t CAMERA_VERSION = 2;
const char *const VIEW_KEYS[] = {"distance", "unknown_04", "unknown_08", "radius", "flags", "max_pitch", "min_pitch", "speed"};

std::vector<S_Values> ReadViews(Bytes data, Problems &problems)
{
    const std::vector<S_Chunk> found = Chunks(data, "the file", problems);
    if (found.size() < 2 || GetOr<uint32_t>(found[0].content, 0) != CAMERA_VERSION)
        throw S_Stop{"not a gamecam.set of version 2, the only one the game reads"};
    const Bytes table = found[1].content;
    if (table.size() != VIEWS * VIEW_SIZE)
        problems.push_back("the table does not have 11 views: the game takes the whole ones, up to 11");
    std::vector<S_Values> views;
    for (size_t number = 0; number < std::min(table.size() / VIEW_SIZE, VIEWS); ++number) {
        S_Values view;
        size_t at = number * VIEW_SIZE;
        for (const char *key : VIEW_KEYS) {
            const float value = Get<float>(table, at);
            if (std::string(key) == "flags")
                view.Set(key, std::to_string(Get<uint32_t>(table, at)));
            else if (std::isfinite(value))
                view.Set(key, NumberText(value));
            else
                problems.push_back("views." + std::to_string(number) + "." + key + " is not a number: left out");
            at += 4;
        }
        views.push_back(std::move(view));
    }
    return views;
}

// --- airsupport.tbl, as ReadAirSupport (game_tables.cpp) reads it ----------------------------------------------------------------------

constexpr size_t PLANE_KINDS = 16;
struct S_PlaneKey {
    int id;
    const char *key;
    bool whole;
};
const S_PlaneKey PLANE_KEYS[] = {
    {1000, "model", false}, {2000, "speed", false}, {3000, "sound", true}, {4000, "bombs", true}, {5000, "range", false}, {6000, "damage", false},
};

std::vector<S_Values> ReadPlanes(Bytes data, int codePage, Problems &problems)
{
    std::vector<S_Values> kinds;
    const std::vector<S_Chunk> root = Chunks(data, "the file", problems);
    const std::vector<S_Chunk> groups = root.empty() ? std::vector<S_Chunk>() : Chunks(root[0].content, "the table", problems);
    for (const S_Chunk &group : groups) {
        for (const S_Chunk &chunk : Chunks(group.content, "a kind", problems)) {
            const auto known = std::find_if(std::begin(PLANE_KEYS), std::end(PLANE_KEYS), [&chunk](const S_PlaneKey &key) { return key.id == chunk.id; });
            if (known == std::end(PLANE_KEYS)) {
                problems.push_back("a chunk " + std::to_string(chunk.id) + ", which the game does not read: left out");
                continue;
            }
            if (known == PLANE_KEYS) {                  // (it starts a kind)
                kinds.emplace_back();
                kinds.back().Set("model", NoteText(UpToNul(chunk.content), codePage));
            } else if (kinds.empty()) {
                problems.push_back(std::string("a ") + known->key + " before the first model: left out");
            } else if (chunk.content.size() < 4 || (!known->whole && !std::isfinite(Get<float>(chunk.content)))) {
                problems.push_back("planes." + std::to_string(kinds.size() - 1) + "." + known->key + " is not a number: left out");
            } else {
                kinds.back().Set(known->key, known->whole ? std::to_string(Get<int32_t>(chunk.content)) : NumberText(Get<float>(chunk.content)));
            }
        }
    }
    if (kinds.size() > PLANE_KINDS) {
        problems.push_back("there are more than 16 kinds: the rest is left out, no team can have them");
        kinds.resize(PLANE_KINDS);
    }
    return kinds;
}

// The values of the built-in [planes.default], which a table that leaves one out has.
S_Values DefaultPlane()
{
    toml_file::S_Value file;
    std::string error;
    S_Values values;
    if (!toml_file::Parse(data_tables::BuiltIn("fire_support"), "fire_support.toml", file, error))
        throw S_Stop{error};
    const toml_file::S_Value *planes = file.Find("planes"), *start = planes ? planes->Find("default") : nullptr;
    for (const S_PlaneKey &key : PLANE_KEYS) {
        if (const toml_file::S_Value *value = start ? start->Find(key.key) : nullptr)
            values.Set(key.key, key.whole ? std::to_string(value->integer) : NumberText(static_cast<float>(value->number)));
    }
    return values;
}

}  // namespace

S_Converted ConvertParticles(const Files &files, const Files *base, int codePage)
{
    S_RecordRules rules;
    rules.nameKey = "name";
    rules.gone.Table("kinds").Set("present", "false");
    rules.gone.Table("phases").Set("present", "false");
    return ConvertRecords(files, base, "effects.def", "effects", "effects", rules, [codePage](Bytes data, Problems &problems) {
        Records effects;
        for (const S_Chunk &chunk : InTable(data, EFFECTS, "effects", problems)) {
            const int number = static_cast<int>(effects.size());
            if (chunk.id == EFFECT)
                effects[number] = ReadEffect(chunk.content, "effects." + std::to_string(number), codePage, problems);
        }
        return effects;
    });
}

S_Converted ConvertCarEffects(const Files &files, const Files *base, int)
{
    S_RecordRules rules;
    rules.newName = "Effect";
    return ConvertRecords(files, base, "effects_car.def", "effects", "effects", rules, [](Bytes data, Problems &problems) {
        if (data.empty() || data.size() % CAR_EFFECT_SIZE)
            throw S_Stop{"not a table of the vehicles' effects"};
        Records effects;
        for (size_t at = 0; at < data.size(); at += CAR_EFFECT_SIZE) {
            const int number = static_cast<int>(effects.size());
            effects[number] = ReadCarEffect(data.substr(at, CAR_EFFECT_SIZE), "effects." + std::to_string(number), problems);
        }
        return effects;
    });
}

S_Converted ConvertTyres(const Files &files, const Files *base, int)
{
    S_RecordRules rules;
    rules.nameKey = "name";
    S_Converted made = ConvertRecords(files, base, "tyres.bin", "types", "types", rules, ReadTyres);
    if (!base)
        return made;
    Problems none;
    const Records types = ReadTyres(TheFile(files, "tyres.bin"), none);
    for (const auto &old : ReadTyres(TheFile(*base, "tyres.bin"), none)) {
        const auto type = types.find(old.first);
        if (type == types.end())
            continue;
        std::string gone;
        for (const S_Entry &surface : old.second.Find("surfaces")->table.entries) {
            if (!type->second.Find("surfaces")->table.Has(surface.key))
                gone += (gone.empty() ? "" : ", ") + surface.key;
        }
        if (!gone.empty())
            made.problems.push_back("types." + std::to_string(old.first) + " has no surfaces " + gone +
                                    ", which the other table has: a file cannot take these out");
    }
    return made;
}

S_Converted ConvertRoster(const Files &files, const Files *base, int codePage)
{
    return ConvertRecords(files, base, "humanstore.def", "soldiers", "soldiers", {}, [codePage](Bytes data, Problems &problems) {
        Records soldiers;
        for (const S_Chunk &chunk : InTable(data, -1, "soldiers", problems)) {
            const int number = static_cast<int>(soldiers.size());
            soldiers[number] = ReadSoldier(chunk.content, "soldiers." + std::to_string(number), codePage, problems);
        }
        return soldiers;
    });
}

size_t CountSoldiers(const std::string &humanStore)
{
    Problems problems;
    return InTable(humanStore, -1, "soldiers", problems).size();
}

S_Converted ConvertLoadouts(const Files &files, const Files *base, int)
{
    S_Converted made = ConvertRecords(files, base, "presets.def", "presets", "kits", {}, ReadKits);
    // (A name without a text is shown in the old one's place.)
    Problems none;
    const Records kits = ReadKits(TheFile(files, "presets.def"), none);
    for (S_Section &section : made.sections) {
        if (section.values.Has("name"))
            section.values.Set("text", kits.at(std::atoi(section.path[1].c_str())).Text("text"));
    }
    return made;
}

size_t CountKits(const std::string &presets)
{
    size_t size;
    return KitCount(presets, size);
}

S_Converted ConvertSpeech(const Files &files, const Files *base, int codePage)
{
    S_RecordRules rules;
    rules.nameKey = "name";
    rules.gone.Set("sentences", "[]");
    return ConvertRecords(files, base, "speech.set", "sets", "sets", rules, [codePage](Bytes data, Problems &problems) {
        Records sets;
        for (const S_Chunk &chunk : InTable(data, SPEECH_SETS, "sentences", problems)) {
            const int number = static_cast<int>(sets.size());
            sets[number] = ReadVoice(chunk.content, "sets." + std::to_string(number), codePage, problems);
        }
        return sets;
    });
}

S_Converted ConvertMorphs(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "states";
    Records groups = ReadFaces(TheFile(files, "morph.sav"));
    const Records others = base ? ReadFaces(TheFile(*base, "morph.sav")) : Records();
    // (A channel that a state no longer sets.)
    for (auto &group : groups) {
        const auto old = others.find(group.first);
        if (old == others.end())
            continue;
        for (S_Entry &state : group.second.Table("states").entries) {
            const S_Entry *before = old->second.Find("states")->table.Find(state.key);
            for (size_t i = 0; before && i < before->table.entries.size(); ++i) {
                if (!state.table.Has(before->table.entries[i].key))
                    state.table.Set(before->table.entries[i].key, "false");
            }
        }
    }
    made.sections = RecordSections("groups", groups, base ? &others : nullptr, {}, made.problems);
    made.count = made.sections.size();
    return made;
}

S_Converted ConvertCameras(const Files &files, const Files *base, int)
{
    S_Converted made;
    made.what = "views";
    Problems none;
    const std::vector<S_Values> views = ReadViews(TheFile(files, "gamecam.set"), made.problems);
    const std::vector<S_Values> others = base ? ReadViews(TheFile(*base, "gamecam.set"), none) : std::vector<S_Values>();
    if (views.size() < others.size())
        made.problems.push_back("the table has " + std::to_string(views.size()) + " views, the other " + std::to_string(others.size()) +
                                ": a file cannot take any away");
    for (size_t number = 0; number < views.size(); ++number) {
        const S_Values changed = Difference(views[number], number < others.size() ? others[number] : S_Values(), {});
        if (!changed.entries.empty())
            made.sections.push_back({{"views", std::to_string(number)}, changed});
    }
    made.count = made.sections.size();
    return made;
}

S_Converted ConvertAirSupport(const Files &files, const Files *base, int codePage)
{
    S_Converted made;
    made.what = "planes";
    std::vector<S_Values> kinds = ReadPlanes(TheFile(files, "airsupport.tbl"), codePage, made.problems);
    if (kinds.empty())
        throw S_Stop{"no planes in it"};
    if (base) {
        const S_Values start = DefaultPlane();
        Problems none;
        std::vector<S_Values> others = ReadPlanes(TheFile(*base, "airsupport.tbl"), codePage, none);
        if (kinds.size() < others.size())
            made.problems.push_back("the table has " + std::to_string(kinds.size()) + " kinds, the other " + std::to_string(others.size()) +
                                    ": a file cannot take any away");
        others.resize(kinds.size());
        for (size_t i = 0; i < kinds.size(); ++i) {
            S_Values now = start, before = start;
            now.Add(kinds[i]);
            before.Add(others[i]);
            kinds[i] = Difference(now, before, {});
        }
    }
    for (size_t number = 0; number < kinds.size(); ++number) {
        if (!kinds[number].entries.empty())
            made.sections.push_back({{"planes", std::to_string(number)}, kinds[number]});
    }
    made.count = made.sections.size();
    return made;
}

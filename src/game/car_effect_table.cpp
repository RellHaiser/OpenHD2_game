// The vehicles' particle effects (see car_effect_table.h).
#include "game/car_effect_table.h"

#include <algorithm>
#include <cstring>

#include "common/double_precision.h"
#include "game/car_effects.h"
#include "game/table_fields.h"
#include "game/table_records.h"

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Value;

const char *const EFFECTS_FILE = "tables\\effects_car.def";

constexpr int MAX_EFFECTS = 10000;
constexpr float LONG = 3600000.0f, WIDE = 10000.0f, TURNS = 36000.0f;

// The bits of S_CarEffectDef::flags (the engine's EMITF_*). Neither of the first two: added to what is behind.
enum : uint32_t { FLAG_OPAQUE = 1, FLAG_NORMAL = 2, FLAG_KINDS = 7, FLAG_SORTED = 0x100 };

// (A colour's fourth number is not used.)
S_Field<S_CarEffectDef> Color(const char *key, float (S_CarEffectDef::*member)[4])
{
    S_Field<S_CarEffectDef> field = Field(key, member, 0.0f, 1.0f);
    field.count = 3;
    return field;
}

// (The keys are what the engine's emitter does with the values: EMTP_* in ls3df/src/i3d/emitter.h.)
const Fields<S_CarEffectDef> &EffectFields()
{
    using T = S_CarEffectDef;
    static const Fields<T> fields = {
        Chars("texture", &T::texture),
        Chars("alpha_texture", &T::alphaTexture),
        Color("start_color", &T::color1),
        Color("end_color", &T::color2),
        Field("picture", &T::rect, -100.0f, 100.0f),
        Field("interval", &T::unknown70, 0.0f, LONG),
        Field("interval_more", &T::unknown74, 0.0f, LONG),
        Field("life", &T::unknown78, 0.0f, LONG),
        Field("life_more", &T::unknown7C, 0.0f, LONG),
        Field("growth_least", &T::unknown80, -WIDE, WIDE),
        Field("growth_most", &T::unknown84, -WIDE, WIDE),
        Field("position_spread", &T::unknown88, -WIDE, WIDE),
        Field("direction_spread", &T::unknown8C, -WIDE, WIDE),
        Field("turn_interval", &T::unknown90, 0.0f, LONG),
        Field("turn_interval_more", &T::unknown94, 0.0f, LONG),
        Field("turn_spread", &T::unknownA0, -WIDE, WIDE),
        Field("fade_in", &T::unknownA4, -1.0f, 1.0f),
        Field("fade_out", &T::unknownA8, -1.0f, 1.0f),
        Field("opacity", &T::unknownAC, 0.0f, 1.0f),
        Vector("start_velocity", &T::velocity, -WIDE, WIDE),
        Vector("end_velocity", &T::velocity2, -WIDE, WIDE),
        Angle("spin_least", &T::unknownC8, -TURNS, TURNS),
        Angle("spin_most", &T::unknownCC, -TURNS, TURNS),
        Field("start_size", &T::unknownD4, -WIDE, WIDE),
        Field("unknown_9c", &T::unknown9C, 0.0f, 1.0e7f),
        Field("unknown_d0", &T::unknownD0, 0.0f, 1.0e7f),
        Field("unknown_d8", &T::unknownD8, 0.0f, 1.0e7f),
    };
    return fields;
}

const std::vector<std::string> &BlendNames()
{
    static const std::vector<std::string> names = {"add", "opaque", "normal"};
    return names;
}

void CheckEffects(S_Value &layer, Problems &problems)
{
    const OtherCheck other = [&](const std::string &key, S_Value &value, const std::string &name) {
        bool right = false;
        if (key == "name")
            right = IsRight(value.kind == toml_file::TEXT && !value.text.empty(), value, name, "a text", problems);
        else if (key == "like")
            right = table_records::IsLike(value, name, MAX_EFFECTS, problems);
        else if (key == "blend")
            right = IsRight(NameNumber(BlendNames(), value) >= 0, value, name, "\"normal\", \"add\" or \"opaque\"", problems);
        else if (key == "sorted")
            right = IsRight(value.kind == toml_file::FLAG, value, name, "true or false", problems);
        else
            return OTHER_UNKNOWN;
        return right ? OTHER_RIGHT : OTHER_WRONG;
    };
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "effects")
            CheckNumbered(table, key, 0, MAX_EFFECTS, EffectFields(), problems, other);
        return key == "effects";
    });
}

// What a new one has for what its file does not say: a small grey cloud.
S_CarEffectDef NewEffect()
{
    S_CarEffectDef effect = {};
    for (int i = 0; i < 3; ++i)
        effect.color1[i] = effect.color2[i] = 0.5f;
    effect.rect[2] = effect.rect[3] = 1.0f;
    effect.unknown70 = 150;
    effect.unknown78 = 2000;
    effect.unknown7C = 500;
    effect.unknown80 = 0.2f;
    effect.unknown84 = 0.5f;
    effect.flags = FLAG_NORMAL;
    effect.unknownA4 = 0.1f;
    effect.unknownA8 = effect.unknownAC = 1.0f;
    effect.unknownD4 = 1.0f;
    return effect;
}

void ChangeEffect(S_CarEffectDef &effect, const S_Value &value)
{
    Apply(effect, &value, EffectFields());
    if (const S_Value *blend = value.Find("blend"))
        effect.flags = (effect.flags & ~FLAG_KINDS) | static_cast<uint32_t>(NameNumber(BlendNames(), *blend));
    if (const S_Value *sorted = value.Find("sorted"))
        effect.flags = sorted->flag ? effect.flags | FLAG_SORTED : effect.flags & ~FLAG_SORTED;
}
static_assert(FLAG_OPAQUE == 1 && FLAG_NORMAL == 2, "BlendNames' order");

}  // namespace

bool car_effect_table::Read(std::vector<S_CarEffectDef> &effects, std::vector<std::string> &problems)
{
    effects.clear();
    std::string file;
    if (data_tables::ReadGameFile(EFFECTS_FILE, file)) {
        effects.resize(file.size() / sizeof(S_CarEffectDef));
        if (!effects.empty())
            std::memcpy(effects.data(), file.data(), effects.size() * sizeof(S_CarEffectDef));
    }
    const C_DoublePrecision precision;                  // (the angles)
    const S_Value values = data_tables::Read("car_effects", &CheckEffects, problems, {{"effects"}, "name"});
    const int original = static_cast<int>(effects.size());
    table_records::S_Records records;
    records.what = "effect";
    records.has = [=](int number) { return number < original; };
    records.add = [&](int number) {
        effects.resize(std::max(effects.size(), static_cast<size_t>(number) + 1));
        effects[static_cast<size_t>(number)] = NewEffect();
    };
    records.copy = [&](int from, int to) { effects[static_cast<size_t>(to)] = effects[static_cast<size_t>(from)]; };
    records.change = [&](int number, const S_Value &value) { ChangeEffect(effects[static_cast<size_t>(number)], value); };
    table_records::Change(records, values.Find("effects"), "effects", MAX_EFFECTS, problems);
    return !effects.empty();
}

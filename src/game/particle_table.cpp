// The particle effects' definitions (see particle_table.h).
#include "game/particle_table.h"

#include <algorithm>

#include "common/chunk.h"
#include "common/double_precision.h"
#include "game/particles.h"
#include "game/table_fields.h"
#include "game/table_records.h"
#include "ls3d/igraph.h"

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Value;

// tables\effects.def
enum : uint16_t {
    CHUNK_EFFECTS = 1000,                   // root
    CHUNK_EFFECT = 0x3F2,                   // S_EffectDef
    CHUNK_EFFECT_LOOK = 100,                // lit flag, blend mode
    CHUNK_EFFECT_NAME = 0x65,
    CHUNK_EFFECT_TEXTURE = 0x66,
    CHUNK_EFFECT_PARTICLE = 0x67,           // S_ParticleDef
    CHUNK_EFFECT_RANGE = 0x68,
    CHUNK_EFFECT_BLEND = 0x69,              // custom blend factors
    CHUNK_PARTICLE_PARAMS = 200,
    CHUNK_PARTICLE_NAME = 0xC9,
    CHUNK_PARTICLE_FRAMES = 0xCA,
    CHUNK_PARTICLE_PHASE = 0xCB,            // S_ParticlePhase
    CHUNK_PARTICLE_FLAGS = 0xCC,
    CHUNK_PHASE_PARAMS = 300,
    CHUNK_PHASE_NAME = 0x12D,
    CHUNK_PHASE_UNKNOWN = 0x12E,
};

const char *const EFFECTS_FILE = "tables\\effects.def";

// --- the changes ---------------------------------------------------------------------------------

constexpr int MAX_EFFECTS = 10000, MAX_PARTS = 100;
constexpr size_t LONGEST_FILE = 63;
constexpr float MANY = 100000.0f, LONG = 3600000.0f, WIDE = 10000.0f, TURNS = 36000.0f;

// S_EffectDef::m_blendMode's.
const std::vector<std::string> &BlendNames()
{
    static const std::vector<std::string> names = {"opaque", "normal", "add", "custom"};
    return names;
}

const Fields<S_EffectDef> &EffectFields()
{
    using T = S_EffectDef;
    static const Fields<T> fields = {
        Flag("lit", &T::m_lit),
        Name("blend", &T::m_blendMode, BlendNames()),
        Field("source_blend", &T::m_srcBlend, 1.0f, 13.0f),
        Field("target_blend", &T::m_dstBlend, 1.0f, 13.0f),
        Field("range", &T::m_range, 0.0f, WIDE),
        Field("unknown_1c", &T::m_unknown1C, -MANY, MANY),
    };
    return fields;
}

const Fields<S_ParticleDef> &KindFields()
{
    using T = S_ParticleDef;
    static const Fields<T> fields = {
        Field("loop_frame", &T::m_loopFrame, 0.0f, 999.0f),
        Field("frame_time", &T::m_frameTime, 1.0f, LONG),
        Field("burst", &T::m_burstMin, 0.0f, MANY),
        Field("burst_more", &T::m_burstMax, 0.0f, MANY),
        Field("rate", &T::m_rate, 0.0f, MANY),
        Field("unknown_30", &T::m_unknown30, -MANY, MANY),
        Field("fade_start", &T::m_fadeStart, 0.0f, LONG),
        Field("fade_rate", &T::m_fadeRate, 0.0f, MANY),
        Field("repeat", &T::m_repeat, -1.0f, MANY),
        Field("delay", &T::m_delay, 0.0f, LONG),
        Vector("position", &T::m_pos, -WIDE, WIDE),
        Vector("position_spread", &T::m_posVariance, -WIDE, WIDE),
        Field("size", &T::m_size, -WIDE, WIDE),
        Field("size_spread", &T::m_sizeVariance, -WIDE, WIDE),
        Field("speed", &T::m_speed, -WIDE, WIDE),
        Field("speed_spread", &T::m_speedVariance, -WIDE, WIDE),
        Field("opacity", &T::m_alpha, 0.0f, 1.0f),
        Field("opacity_spread", &T::m_alphaVariance, -1.0f, 1.0f),
        Angle("angle", &T::m_rotation, -TURNS, TURNS),
        Angle("angle_spread", &T::m_rotationVariance, -TURNS, TURNS),
    };
    return fields;
}

const Fields<S_ParticlePhase> &PhaseFields()
{
    using T = S_ParticlePhase;
    static const Fields<T> fields = {
        Vector("direction", &T::m_dir, -WIDE, WIDE),
        Vector("direction_spread", &T::m_dirVariance, -WIDE, WIDE),
        Field("duration", &T::m_duration, 0.0f, LONG),
        Field("duration_spread", &T::m_durationVariance, 0.0f, LONG),
        Field("gravity", &T::m_gravity, -WIDE, WIDE),
        Angle("spin", &T::m_rotSpeed, -TURNS, TURNS),
        Angle("spin_spread", &T::m_rotSpeedVariance, -TURNS, TURNS),
        Field("end_size", &T::m_endSize, -WIDE, WIDE),
        Field("end_size_spread", &T::m_endSizeVariance, -WIDE, WIDE),
        Vector("color", &T::m_color, 0.0f, 1.0f),
        Vector("color_spread", &T::m_colorVariance, -1.0f, 1.0f),
        Field("end_opacity", &T::m_endAlpha, 0.0f, 1.0f),
        Field("end_opacity_spread", &T::m_endAlphaVariance, -1.0f, 1.0f),
        Field("acceleration", &T::m_accel, -WIDE, WIDE),
        Field("acceleration_spread", &T::m_accelVariance, -WIDE, WIDE),
        Field("unknown_70", &T::m_unknown70, -MANY, MANY),
        Field("unknown_74", &T::m_unknown74, -MANY, MANY),
    };
    return fields;
}

E_Other Other(bool right, const S_Value &value, const std::string &name, const std::string &wanted, Problems &problems)
{
    return IsRight(right, value, name, wanted, problems) ? OTHER_RIGHT : OTHER_WRONG;
}

// What the parts have besides their fields: a name, which only who reads the file sees, and `present`.
E_Other CheckPart(const std::string &key, const S_Value &value, const std::string &name, Problems &problems)
{
    if (key == "name")
        return Other(value.kind == toml_file::TEXT, value, name, "a text", problems);
    if (key == "present")
        return Other(value.kind == toml_file::FLAG, value, name, "true or false", problems);
    return OTHER_UNKNOWN;
}

bool IsFrame(const S_Value &value)
{
    return value.kind == toml_file::ARRAY && value.elements.size() == 4 &&
           std::all_of(value.elements.begin(), value.elements.end(), [](const S_Value &one) { return IsNumberIn(one, -100.0f, 100.0f); });
}

void CheckEffects(S_Value &layer, Problems &problems)
{
    const OtherCheck phase = [&](const std::string &key, S_Value &value, const std::string &name) {
        return CheckPart(key, value, name, problems);
    };
    const OtherCheck kind = [&](const std::string &key, S_Value &value, const std::string &name) {
        if (key == "phases") {
            CheckNumbered(value, name, 0, MAX_PARTS, PhaseFields(), problems, phase);
            return value.kind == toml_file::TABLE ? OTHER_RIGHT : OTHER_WRONG;
        }
        if (key == "frames") {
            const bool right = value.kind == toml_file::ARRAY && !value.elements.empty() &&
                               std::all_of(value.elements.begin(), value.elements.end(), IsFrame);
            return Other(right, value, name, "the places of its pictures in the texture, as [[0, 0, 0.5, 1], [0.5, 0, 1, 1]]", problems);
        }
        if (key == "world_space")
            return Other(value.kind == toml_file::FLAG, value, name, "true or false", problems);
        return CheckPart(key, value, name, problems);
    };
    const OtherCheck effect = [&](const std::string &key, S_Value &value, const std::string &name) {
        if (key == "name")
            return Other(value.kind == toml_file::TEXT && !value.text.empty(), value, name, "a text", problems);
        if (key == "like")
            return table_records::IsLike(value, name, MAX_EFFECTS, problems) ? OTHER_RIGHT : OTHER_WRONG;
        if (key == "texture")
            return Other(IsName(value, LONGEST_FILE), value, name, "a file's name, \"\" for none", problems);
        if (key == "kinds") {
            CheckNumbered(value, name, 0, MAX_PARTS, KindFields(), problems, kind);
            return value.kind == toml_file::TABLE ? OTHER_RIGHT : OTHER_WRONG;
        }
        return OTHER_UNKNOWN;
    };
    CheckTables(layer, problems, [&](const std::string &key, S_Value &table) {
        if (key == "effects")
            CheckNumbered(table, key, 0, MAX_EFFECTS, EffectFields(), problems, effect);
        return key == "effects";
    });
}

void ChangePhase(S_ParticlePhase &phase, const S_Value &value)
{
    if (const S_Value *name = value.Find("name"))
        phase.m_name = name->text.c_str();
    Apply(phase, &value, PhaseFields());
}

void ChangeKind(S_ParticleDef &kind, const S_Value &value)
{
    if (const S_Value *name = value.Find("name"))
        kind.m_name = name->text.c_str();
    if (const S_Value *world = value.Find("world_space"))
        kind.m_flags = world->flag ? kind.m_flags | PARTICLE_DEF_WORLD_SPACE : kind.m_flags & ~PARTICLE_DEF_WORLD_SPACE;
    if (const S_Value *frames = value.Find("frames")) {
        kind.m_frames.clear();
        for (const S_Value &one : frames->elements) {
            const auto number = [&one](size_t i) { return static_cast<float>(one.elements[i].number); };
            kind.m_frames.push_back({number(0), number(1), number(2), number(3)});
        }
    }
    // (A new one without any shows the whole texture.)
    if (kind.m_frames.empty())
        kind.m_frames.push_back({0.0f, 0.0f, 1.0f, 1.0f});
    Apply(kind, &value, KindFields());
    // (There may be fewer pictures now than the original's had.)
    kind.m_loopFrame = std::min(kind.m_loopFrame, static_cast<int>(kind.m_frames.size()) - 1);
    table_records::ChangeParts<S_ParticlePhase>(kind.m_phases, value.Find("phases"), MAX_PARTS, ChangePhase);
}

void ChangeEffect(S_EffectDef &effect, const S_Value &value)
{
    if (const S_Value *name = value.Find("name"))
        effect.m_name = name->text.c_str();
    if (const S_Value *texture = value.Find("texture"))
        effect.m_texture = texture->text.c_str();
    Apply(effect, &value, EffectFields());
    table_records::ChangeParts<S_ParticleDef>(effect.m_particles, value.Find("kinds"), MAX_PARTS, ChangeKind);
}

std::unique_ptr<S_EffectDef> CopyOf(const S_EffectDef &effect)
{
    auto copy = std::make_unique<S_EffectDef>();
    copy->m_name = effect.m_name;
    copy->m_texture = effect.m_texture;
    CopyFields(*copy, effect, EffectFields());
    for (const auto &kind : effect.m_particles) {
        copy->m_particles.push_back(std::make_unique<S_ParticleDef>());
        S_ParticleDef &other = *copy->m_particles.back();
        other.m_name = kind->m_name;
        other.m_frames = kind->m_frames;
        other.m_flags = kind->m_flags;
        CopyFields(other, *kind, KindFields());
        for (const auto &phase : kind->m_phases)
            other.m_phases.push_back(std::make_unique<S_ParticlePhase>(*phase));
    }
    return copy;
}

void ReadOriginal(std::vector<std::unique_ptr<S_EffectDef>> &effects)
{
    C_chunk chunk;
    if (!chunk.Open(EFFECTS_FILE, false)) {
        dbgPrintf("Could not load data from \"tables\\effects.def\"");
        return;
    }
    uint16_t id = 0;
    if (!chunk.Descend(id) || id != CHUNK_EFFECTS) {
        dbgPrintf("Could not load data from \"tables\\effects.def\" wrong version");
        return;
    }
    while (chunk.RemainingSize() > 0 && chunk.Descend(id)) {
        if (id == CHUNK_EFFECT) {
            auto effect = std::make_unique<S_EffectDef>();
            effect->Load(chunk);
            effects.push_back(std::move(effect));
        }
        chunk.Ascend();
    }
}

}  // namespace

// --- the original's table ------------------------------------------------------------------------

S_ParticleDef::~S_ParticleDef() = default;
S_EffectDef::~S_EffectDef() = default;

void S_EffectDef::Load(C_chunk &chunk)
{
    m_particles.clear();
    char text[1000];
    uint16_t id;
    while (chunk.RemainingSize() > 0 && chunk.Descend(id)) {
        switch (id) {
        case CHUNK_EFFECT_LOOK:
            chunk.Read(m_lit);
            chunk.Read(m_blendMode);
            break;
        case CHUNK_EFFECT_NAME:
            chunk.ReadString(text, sizeof(text));
            m_name = text;
            break;
        case CHUNK_EFFECT_TEXTURE:
            chunk.ReadString(text, sizeof(text));
            m_texture = text;
            break;
        case CHUNK_EFFECT_PARTICLE: {
            auto particle = std::make_unique<S_ParticleDef>();
            particle->Load(chunk);
            m_particles.push_back(std::move(particle));
            break;
        }
        case CHUNK_EFFECT_RANGE:
            chunk.Read(m_range);
            chunk.Read(m_unknown1C);
            break;
        case CHUNK_EFFECT_BLEND:
            chunk.Read(m_srcBlend);
            chunk.Read(m_dstBlend);
            break;
        }
        chunk.Ascend();
    }
}

bool S_EffectDef::IsUsable() const
{
    if (m_texture.IsEmpty() || m_particles.empty())
        return false;
    bool anyPhases = false;
    for (const auto &particle : m_particles) {
        if (particle->m_frames.empty())
            return false;
        if (!particle->m_phases.empty())
            anyPhases = true;
    }
    return anyPhases;
}

void S_ParticleDef::Load(C_chunk &chunk)
{
    m_phases.clear();
    m_frames.clear();
    char text[1000];
    uint16_t id;
    while (chunk.RemainingSize() > 0 && chunk.Descend(id)) {
        switch (id) {
        case CHUNK_PARTICLE_PARAMS:
            chunk.Read(m_burstMin);
            chunk.Read(m_burstMax);
            chunk.Read(m_rate);
            chunk.Read(m_unknown30);
            chunk.Read(m_fadeStart);
            chunk.Read(m_fadeRate);
            chunk.Read(m_repeat);
            chunk.Read(m_delay);
            chunk.Read(m_pos);
            chunk.Read(m_posVariance);
            chunk.Read(m_size);
            chunk.Read(m_sizeVariance);
            chunk.Read(m_speed);
            chunk.Read(m_speedVariance);
            chunk.Read(m_alpha);
            chunk.Read(m_alphaVariance);
            chunk.Read(m_rotation);
            chunk.Read(m_rotationVariance);
            break;
        case CHUNK_PARTICLE_NAME:
            chunk.ReadString(text, sizeof(text));
            m_name = text;
            break;
        case CHUNK_PARTICLE_FRAMES: {
            chunk.Read(m_loopFrame);
            chunk.Read(m_frameTime);
            int count = 0;
            chunk.Read(count);
            for (int i = 0; i < count; ++i) {
                S_ParticleFrame frame;
                chunk.Read(frame);
                m_frames.push_back(frame);
            }
            break;
        }
        case CHUNK_PARTICLE_PHASE: {
            auto phase = std::make_unique<S_ParticlePhase>();
            uint16_t phaseId;
            while (chunk.RemainingSize() > 0 && chunk.Descend(phaseId)) {
                switch (phaseId) {
                case CHUNK_PHASE_PARAMS:
                    chunk.Read(phase->m_dir);
                    chunk.Read(phase->m_dirVariance);
                    chunk.Read(phase->m_duration);
                    chunk.Read(phase->m_durationVariance);
                    chunk.Read(phase->m_gravity);
                    chunk.Read(phase->m_rotSpeed);
                    chunk.Read(phase->m_rotSpeedVariance);
                    chunk.Read(phase->m_endSize);
                    chunk.Read(phase->m_endSizeVariance);
                    chunk.Read(phase->m_color);
                    chunk.Read(phase->m_colorVariance);
                    chunk.Read(phase->m_endAlpha);
                    chunk.Read(phase->m_endAlphaVariance);
                    chunk.Read(phase->m_accel);
                    chunk.Read(phase->m_accelVariance);
                    break;
                case CHUNK_PHASE_NAME:
                    chunk.ReadString(text, sizeof(text));
                    phase->m_name = text;
                    break;
                case CHUNK_PHASE_UNKNOWN:
                    chunk.Read(phase->m_unknown70);
                    chunk.Read(phase->m_unknown74);
                    break;
                }
                chunk.Ascend();
            }
            m_phases.push_back(std::move(phase));
            break;
        }
        case CHUNK_PARTICLE_FLAGS:
            chunk.Read(m_flags);
            break;
        }
        chunk.Ascend();
    }
}

void particle_table::Read(std::vector<std::unique_ptr<S_EffectDef>> &effects, std::vector<std::string> &problems)
{
    ReadOriginal(effects);
    const C_DoublePrecision precision;                  // (the angles)
    const S_Value values = data_tables::Read("particles", &CheckEffects, problems, {{"effects"}, "name"});
    const int original = static_cast<int>(effects.size());
    const auto at = [&](int number) -> std::unique_ptr<S_EffectDef> & { return effects[static_cast<size_t>(number)]; };
    table_records::S_Records records;
    records.what = "effect";
    records.has = [=](int number) { return number < original; };
    // (What is between the old ones and a new one is there and shows nothing.)
    records.add = [&](int number) {
        while (effects.size() <= static_cast<size_t>(number))
            effects.push_back(std::make_unique<S_EffectDef>());
    };
    records.name = [&](int number) { return std::string(at(number)->m_name.c_str()); };
    records.used = [&](int number) { return at(number)->IsUsable(); };
    records.clear = [&](int number) { at(number) = std::make_unique<S_EffectDef>(); };
    records.copy = [&](int from, int to) { at(to) = CopyOf(*at(from)); };
    records.change = [&](int number, const S_Value &value) { ChangeEffect(*at(number), value); };
    table_records::Change(records, values.Find("effects"), "effects", MAX_EFFECTS, problems);
}

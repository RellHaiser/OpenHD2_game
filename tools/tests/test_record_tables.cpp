// The original's tables of numbered records and what a file changes in them: the particle effects (src/game/particle_table.h), the
// vehicles' effects (car_effect_table.h), the tyres (tyre_table.h), the soldiers (roster_table.h), the kits (loadout_table.h), the
// sentences (speech_table.h) and the faces (morph_table.h).
//
//   test_record_tables                                                 made-up tables
//   test_record_tables particles effects.def particles.toml [stock.def]   also that this file, over nothing or the stock table, makes all
//                                                                      of that table (tools/tables/convert_particles.py). The others:
//                                                                      car_effects, tyres, loadouts, speech, morphs
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "game/car_effect_table.h"
#include "game/car_effects.h"
#include "game/loadout_presets.h"
#include "game/loadout_table.h"
#include "game/morph_table.h"
#include "game/particle_table.h"
#include "game/particles.h"
#include "game/roster_table.h"
#include "game/soldier.h"
#include "game/speech_table.h"
#include "game/tyre_table.h"
#include "ls3d/igraph.h"
#include "original_file.h"
#include "table_files.h"

void game_tables::Forget() {}
void dbgPrintf(const char *, ...) {}

bool data_tables::ReadGameFile(const std::string &, std::string &content)
{
    content = g_original;
    return !g_original.empty();
}

// (profile_roster.cpp's.)
int g_updates;
S_SoldierProfile::S_SoldierProfile() : firstName("First"), lastName("Last") {}
S_SoldierProfile::~S_SoldierProfile() = default;
void S_SoldierProfile::UpdateNames() { ++g_updates; }
void S_SoldierProfile::UpdateFaceTexture() { ++g_updates; }
void S_SoldierProfile::FixNameEncoding() { ++g_updates; }
bool S_SoldierProfile::LoadFaceImage() { return ++g_updates != 0; }

namespace {

constexpr float DEGREE = 0.017453292519943295f;

bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
bool Said(const Problems &problems, const char *part)
{
    for (const std::string &problem : problems) {
        if (problem.find(part) != std::string::npos)
            return true;
    }
    return false;
}

// --- the particle effects

using Effects = std::vector<std::unique_ptr<S_EffectDef>>;

std::string Vector(float x, float y, float z) { return Bytes(x) + Bytes(y) + Bytes(z); }

std::string Effect(const std::string &name, int kinds)
{
    const std::string phase = Chunk(300, Vector(0, 1, 0) + Vector(0, 0, 0) + Bytes(700) + Bytes(0) + Bytes(1.5f) + Bytes(0.5f) + Bytes(0.0f) + Bytes(2.0f) +
                                             Bytes(0.0f) + Vector(1, 0, 0) + Vector(0, 0, 0) + Bytes(0.25f) + Bytes(0.0f) + Bytes(0.0f) + Bytes(0.0f));
    std::string content = Chunk(100, std::string(1, '\1') + Bytes(2)) + Chunk(0x65, name + '\0') + Chunk(0x66, std::string("fire.tga") + '\0');
    for (int kind = 0; kind < kinds; ++kind) {
        content += Chunk(0x67, Chunk(200, Bytes(10 + kind) + Bytes(0) + Bytes(5) + Bytes(0) + Bytes(0) + Bytes(0) + Bytes(-1) + Bytes(0) + Vector(0, 0, 0) +
                                              Vector(1, 1, 1) + Bytes(0.5f) + Bytes(0.0f) + Bytes(3.0f) + Bytes(0.0f) + Bytes(0.75f) + Bytes(0.0f) +
                                              Bytes(1.0f) + Bytes(0.0f)) +
                                   Chunk(0xCA, Bytes(1) + Bytes(40) + Bytes(2) + Bytes(0.0f) + Bytes(0.0f) + Bytes(0.5f) + Bytes(1.0f) + Bytes(0.5f) +
                                                   Bytes(0.0f) + Bytes(1.0f) + Bytes(1.0f)) +
                                   Chunk(0xCB, phase) + Chunk(0xCB, phase) + Chunk(0xCC, Bytes(1)));
    }
    return Chunk(0x3F2, content);
}

Effects ReadEffects(const std::string &text, Problems &problems)
{
    Use("particles", text);
    Effects effects;
    problems.clear();
    particle_table::Read(effects, problems);
    return effects;
}

bool IsEmpty(const S_EffectDef &effect) { return effect.m_name.IsEmpty() && effect.m_particles.empty() && !effect.IsUsable(); }

void TestEffects()
{
    Problems problems;
    g_original = Chunk(1000, Effect("Fire", 2) + Effect("Sm\xECr", 1));
    Effects effects = ReadEffects("", problems);
    CHECK(problems.empty() && effects.size() == 2 && effects[0]->IsUsable() && effects[0]->m_lit && effects[0]->m_blendMode == 2);
    CHECK(effects[0]->m_particles.size() == 2 && effects[0]->m_particles[1]->m_burstMin == 11 && effects[0]->m_particles[1]->m_phases.size() == 2);

    effects = ReadEffects("[effects.0]\nblend = 'custom'\ntarget_blend = 2\n[effects.0.kinds.1]\nrate = 30\nangle = 90\nworld_space = false\n"
                          "position = [1, 2, 3]\nframes = [[0, 0, 1, 1]]\n[effects.0.kinds.1.phases.1]\ncolor = [0, 1, 0.5]\nspin = -180\n", problems);
    const S_ParticleDef &kind = *effects[0]->m_particles[1];
    CHECK(problems.empty() && effects[0]->m_blendMode == 3 && effects[0]->m_dstBlend == 2 && effects[0]->m_srcBlend == 5);
    CHECK(kind.m_rate == 30 && kind.m_rotation == 90.0f * DEGREE && kind.m_flags == 0 && kind.m_pos.z == 3.0f && kind.m_burstMin == 11);
    // (Fewer pictures than before: the one to go on with is there.)
    CHECK(kind.m_frames.size() == 1 && kind.m_loopFrame == 0 && kind.m_phases[1]->m_color.y == 1.0f && kind.m_phases[0]->m_color.y == 0.0f);
    CHECK(Near(kind.m_phases[1]->m_rotSpeed, -3.1415927f) && kind.m_phases[1]->m_duration == 700 && effects[0]->m_particles[0]->m_rate == 5);

    // Parts taken out and new ones, in the order of their numbers.
    effects = ReadEffects("[effects.0.kinds.0]\npresent = false\n[effects.0.kinds.10]\nburst = 100\n[effects.0.kinds.9]\nburst = 90\n"
                          "[effects.0.kinds.9.phases.0]\nduration = 9\n[effects.0.kinds.1.phases.0]\npresent = false\n", problems);
    CHECK(problems.empty() && effects[0]->m_particles.size() == 3 && effects[0]->m_particles[0]->m_burstMin == 11 &&
          effects[0]->m_particles[0]->m_phases.size() == 1 && effects[0]->m_particles[1]->m_burstMin == 90 && effects[0]->m_particles[2]->m_burstMin == 100);
    CHECK(effects[0]->m_particles[1]->m_frames.size() == 1 && effects[0]->m_particles[1]->m_frames[0].u1 == 1.0f);

    // New effects, one like another that is itself changed after it, and what lies between.
    effects = ReadEffects("[effects.5]\nname = 'Mine'\nlike = 7\n[effects.5.kinds.0]\nburst = 77\n[effects.7]\nname = 'Other'\nlike = 0\ntexture = 'o.tga'\n",
                          problems);
    CHECK(problems.empty() && effects.size() == 8 && IsEmpty(*effects[2]) && IsEmpty(*effects[6]) && effects[5]->IsUsable());
    CHECK(effects[5]->m_name == "Mine" && effects[5]->m_texture == "o.tga" && effects[5]->m_particles[0]->m_burstMin == 77 &&
          effects[5]->m_particles[1]->m_burstMin == 11 && effects[7]->m_particles[0]->m_burstMin == 10 && effects[0]->m_particles[0]->m_burstMin == 10);

    // Another one in the place of one; the same name in another code page is the same.
    effects = ReadEffects("[effects.0]\nname = 'Water'\n[effects.1]\nname = 'Sm\xC4\x9Br'\nrange = 5\n", problems);
    CHECK(problems.size() == 1 && Said(problems, "line 2: effects.0 \"Water\" takes the place of \"Fire\"") && effects[0]->m_particles.empty());
    CHECK(effects[1]->m_particles.size() == 1 && effects[1]->m_range == 5.0f);

    // Mistakes.
    effects = ReadEffects("[effects.9]\nrange = 3\n[effects.0]\nlike = 0\nblend = 'glow'\nfoo = 1\n[effects.0.kinds.0]\nframes = [[1, 2]]\nframe_time = 0\n"
                          "opacity = 2\nposition = [1, 2]\n[effects.0.kinds.x]\n[effects.1]\nlike = 88\n[other]\n", problems);
    CHECK(problems.size() == 11 && effects.size() == 2 && Said(problems, "effects.9 is a new effect and has no \"name\""));
    CHECK(Said(problems, "effects.0.like goes round in a circle") && Said(problems, "effects.1.like is no effect"));
    CHECK(effects[0]->m_particles[0]->m_frames.size() == 2 && effects[0]->m_particles[0]->m_frameTime == 40);

    // Without the original's table.
    g_original.clear();
    effects = ReadEffects("[effects.0]\nname = 'Mine'\ntexture = 'm.tga'\n[effects.0.kinds.0.phases.0]\n", problems);
    CHECK(problems.empty() && effects.size() == 1 && effects[0]->IsUsable());
}

// --- the vehicles' effects

void TestCarEffects()
{
    Problems problems;
    std::vector<S_CarEffectDef> effects(2);
    effects[1].texture[0] = 'a';
    effects[1].flags = 0x182;
    effects[1].color1[3] = 7.0f;
    g_original.assign(reinterpret_cast<const char *>(effects.data()), effects.size() * sizeof(S_CarEffectDef));
    Use("car_effects", "[effects.1]\ntexture = 'dust.tga'\nblend = 'add'\nstart_color = [1, 0.5, 0]\nspin_most = 45\ninterval = 20\n"
                       "[effects.3]\nname = 'New'\nlike = 1\nsorted = false\nopacity = 0.5\nstart_velocity = [0, 1, 0]\n[effects.4]\nname = 'Plain'\n");
    CHECK(car_effect_table::Read(effects, problems) && problems.empty() && effects.size() == 5);
    CHECK(std::string(effects[1].texture) == "dust.tga" && effects[1].flags == 0x180 && effects[1].color1[1] == 0.5f && effects[1].color1[3] == 7.0f);
    CHECK(effects[1].unknown70 == 20 && Near(effects[1].unknownCC, 45.0f * DEGREE) && effects[2].texture[0] == 0 && effects[0].flags == 0);
    CHECK(std::string(effects[3].texture) == "dust.tga" && effects[3].flags == 0x80 && effects[3].unknownAC == 0.5f && effects[3].velocity.y == 1.0f);
    CHECK(effects[4].unknown78 > 0 && effects[4].flags == 2);
    Use("car_effects", "[effects.1]\ntexture = '12345678901234567890123456789012'\nblend = 'custom'\nlife = -1\n[effects.2]\nlife = 5\n");
    CHECK(car_effect_table::Read(effects, problems) && problems.size() == 4 && effects.size() == 2 && effects[1].texture[0] == 'a');
    g_original.clear();
    problems.clear();
    Use();
    CHECK(!car_effect_table::Read(effects, problems));
}

// --- the tyres

std::string TyreType(const std::string &name, int id, const std::vector<int> &materials)
{
    std::string bytes = Bytes(0) + name + std::string(32 - name.size(), '\0') + Bytes(id) + Bytes(static_cast<int>(materials.size()));
    for (const int material : materials) {
        bytes += Bytes(material) + Bytes(52);
        for (int i = 0; i < 13; ++i)
            bytes += Bytes(static_cast<float>(i) + 1.0f);
    }
    return bytes;
}

void TestTyres()
{
    using namespace tyre_table;
    std::vector<S_Type> types;
    Problems problems;
    g_original = Bytes(1) + Bytes(2) + TyreType("Road", 42, {3, 1}) + TyreType("Mud", 18468, {1});
    Use();
    CHECK(Read(types, problems) && problems.empty() && types.size() == 2 && types[0].surfaces.size() == 2 && types[1].id == 18468);
    CHECK(types[0].surfaces[1].material == 1 && types[0].surfaces[1].mostGrip == 1.0f && types[0].surfaces[1].rimRolling == 12.0f);
    const uint32_t checksum = Checksum(types);

    Use("tyres", "[types.42.every_surface]\ngrip_along = 0.5\n[types.42.surfaces.1]\ngrip_along = 0.25\n[types.42.surfaces.7]\nslide_grip = 0.5\n"
                 "[types.100]\nname = 'Mine'\nlike = 42\n");
    CHECK(Read(types, problems) && problems.empty() && types.size() == 3 && types[0].surfaces.size() == 3 && types[2].id == 100);
    CHECK(types[0].surfaces[0].gripAlong == 0.5f && types[0].surfaces[1].gripAlong == 0.25f && types[0].surfaces[2].material == 7 &&
          types[0].surfaces[2].slideGrip == 0.5f && types[1].surfaces[0].gripAlong == 6.0f && types[2].surfaces.size() == 3);
    CHECK(Checksum(types) != checksum && Checksum({}) == 0);

    // A name alone changes nothing for others; another name does, and it is said.
    Use("tyres", "[types.42]\nname = 'Road'\n");
    CHECK(Read(types, problems) && problems.empty() && Checksum(types) == checksum);
    Use("tyres", "[types.42]\nname = 'Ice'\n[types.18468.surfaces.1]\npeak_slip = 50\nfull_slip = 40\n");
    CHECK(Read(types, problems) && problems.size() == 2 && types[0].surfaces.empty() && types[1].surfaces[0].fullSlip == 51.0f);
    problems.clear();
    Use("tyres", "[types.5]\nlike = 42\n[types.42]\ngrip_along = 1\n[types.42.surfaces.300]\n");
    CHECK(Read(types, problems) && problems.size() == 3 && types.size() == 2);

    // A file that ends too soon.
    problems.clear();
    Use();
    g_original.resize(g_original.size() - 10);
    CHECK(Read(types, problems) && types.size() == 1);
    g_original.clear();
    CHECK(!Read(types, problems));
}

// --- the soldiers

void TestRoster()
{
    std::vector<S_SoldierProfile *> soldiers = {new S_SoldierProfile, new S_SoldierProfile};
    soldiers[1]->stats[STAT_SHOOTING] = 50.0f;
    soldiers[1]->unknown28 = {1, 2};
    Problems problems;
    const auto toGame = [](const std::string &text) { return "<" + text + ">"; };
    Use();
    CHECK(!roster_table::Change(soldiers, toGame, problems) && g_updates == 0);
    Use("roster", "[soldiers.1]\nlast_name = 'Smith'\nshooting = 75.5\nrank = 3\nmedals = [4]\n[soldiers.3]\nlast_name = 'New'\nlike = 1\nstealth = 20\ntext = 12\n");
    CHECK(roster_table::Change(soldiers, toGame, problems) && problems.empty() && soldiers.size() == 4 && g_updates == 8);
    CHECK(soldiers[1]->lastName == "<Smith>" && soldiers[1]->firstName == "First" && soldiers[1]->stats[STAT_SHOOTING] == 75.5f && soldiers[1]->unknown24 == 3);
    CHECK(soldiers[1]->unknown28 == std::vector<int>{4} && soldiers[3]->lastName == "<New>" && soldiers[3]->stats[STAT_SHOOTING] == 75.5f &&
          soldiers[3]->stats[STAT_STEALTH] == 20.0f && soldiers[3]->unknown44 == 12 && soldiers[2]->lastName == "Last");
    Use("roster", "[soldiers.1]\nrank = 8\nshooting = 101\nmedals = [12]\nface = 3\nluck = 1\n[soldiers.9]\nfirst_name = 'X'\n");
    CHECK(roster_table::Change(soldiers, toGame, problems) && problems.size() == 6 && soldiers.size() == 4 && soldiers[1]->unknown24 == 3);
    for (S_SoldierProfile *soldier : soldiers)
        delete soldier;
}

// --- the kits

void TestLoadouts()
{
    std::vector<S_LoadoutPreset *> presets = {new S_LoadoutPreset, new S_LoadoutPreset};
    std::strcpy(presets[1]->name, "Rifleman");
    presets[1]->flags = 0x25;
    presets[1]->textId = 6508;
    presets[1]->beltCount = 1;
    presets[1]->belt[0].typeId = 180;
    presets[1]->belt[0].count = 5;
    Problems problems;
    Use("loadouts", "[presets.1]\nhands = 600\npack = [[60, 1], [62, 2]]\n[presets.4]\nname = 'Mine'\nlike = 1\nuses = ['network', 'axis']\nbelt = []\n");
    loadout_table::Change(presets, problems);
    CHECK(problems.empty() && presets.size() == 5 && presets[1]->hands == 600 && presets[1]->flags == 0x25 && presets[1]->textId == 6508);
    CHECK(presets[1]->backpackCount == 2 && presets[1]->backpackItems[1].typeId == 62 && presets[1]->backpackItems[1].count == 2 && presets[1]->beltCount == 1);
    CHECK(std::string(presets[4]->name) == "Mine" && presets[4]->flags == LOADOUT_AXIS && presets[4]->textId == -1 && presets[4]->beltCount == 0 &&
          presets[4]->hands == 600 && presets[3]->flags == 0 && presets[3]->hands == -1);
    Use("loadouts", "[presets.1]\nbelt = [[1, 1], [2, 0]]\nuses = ['all']\nhead = 40000\nname = ''\n[presets.8]\nhead = 1\n");
    loadout_table::Change(presets, problems);
    CHECK(problems.size() == 5 && presets.size() == 5 && presets[1]->beltCount == 1);
    for (S_LoadoutPreset *preset : presets)
        delete preset;
}

// --- the sentences

std::string SpeechSet(const std::string &name, const std::string &sentences)
{
    return Chunk(5, Chunk(0, Bytes(4)) + Chunk(1, name + '\0') + Chunk(2, sentences));
}

void TestSpeech()
{
    std::vector<speech_table::S_Set> sets;
    Problems problems;
    g_original = Chunk(1000, SpeechSet("default", Chunk(3, "")) +
                                 SpeechSet("English", Chunk(0, Chunk(0, Bytes(11)) + Chunk(1, Bytes(12))) + Chunk(17, Chunk(0, Bytes(170))) + Chunk(0x8A, Chunk(0, Bytes(9)))));
    Use();
    speech_table::Read(sets, problems);
    CHECK(problems.empty() && sets.size() == 2 && sets[0].present && sets[0].sentences.empty() && sets[1].name == "English" && sets[1].sentences.size() == 2);
    CHECK(sets[1].sentences[0].second == (std::vector<int>{11, 12}) && sets[1].sentences[1].first == 17);
    Use("speech", "[sets.1.sentences]\n0 = [90100001]\n17 = []\n5 = [1, 2, 3]\n[sets.3]\nname = 'Mine'\nlike = 1\n");
    speech_table::Read(sets, problems);
    CHECK(problems.empty() && sets.size() == 4 && !sets[2].present && sets[3].present && sets[3].name == "Mine" && sets[3].sentences == sets[1].sentences);
    CHECK(sets[1].sentences.size() == 2 && sets[1].sentences[0].second == std::vector<int>{90100001} && sets[1].sentences[1].first == 5);
    Use("speech", "[sets.1.sentences]\n0 = 1\n138 = [1]\n1 = [-1]\n[sets.1]\nfoo = 1\n[sets.2.sentences]\n0 = [1]\n");
    speech_table::Read(sets, problems);
    CHECK(problems.size() == 5 && sets.size() == 2 && sets[1].sentences.size() == 2);
    g_original.clear();
}

// --- the faces

void TestMorphs()
{
    auto original = std::make_unique<S_MorphTable>(), table = std::make_unique<S_MorphTable>();
    std::memset(static_cast<void *>(original.get()), 0, sizeof *original);
    original->weights[19 + 7].valid = 1;
    original->weights[19 + 7].weights[1][3] = 0.5f;
    original->flags[19 + 7].channels[1] = original->flags[19 + 7].channels[4] = true;
    g_original.assign(reinterpret_cast<const char *>(original.get()), sizeof *original);
    Problems problems;
    Use();
    morph_table::Read(*table, problems);
    CHECK(problems.empty() && std::memcmp(table.get(), original.get(), sizeof *table) == 0);
    Use("morphs", "[groups.1.states.7]\neyes = [0.25, 0.75]\ngrip = false\n[groups.2.states.18]\nface = [1]\n");
    morph_table::Read(*table, problems);
    CHECK(problems.empty() && table->weights[26].weights[1][1] == 0.75f && table->weights[26].weights[1][3] == 0.0f && !table->flags[26].channels[4]);
    CHECK(table->flags[26].channels[1] && table->weights[56].valid == 1 && table->flags[56].channels[0] && !table->flags[56].channels[1]);
    Use("morphs", "[groups.5.states.0]\n[groups.1.states.19]\n[groups.1.states.0]\nnose = [1]\neyes = true\nface = [1, 2, 3, 4, 5, 6, 7, 8, 9]\n[groups.1.foo]\n");
    morph_table::Read(*table, problems);
    CHECK(problems.size() == 6);
    g_original.clear();
}

// --- a converted table against the original's

bool Same(const S_vector &a, const S_vector &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

bool Same(const S_ParticlePhase &a, const S_ParticlePhase &b)
{
    return Same(a.m_dir, b.m_dir) && Same(a.m_dirVariance, b.m_dirVariance) && a.m_duration == b.m_duration && a.m_durationVariance == b.m_durationVariance &&
           a.m_gravity == b.m_gravity && a.m_rotSpeed == b.m_rotSpeed && a.m_rotSpeedVariance == b.m_rotSpeedVariance && a.m_endSize == b.m_endSize &&
           a.m_endSizeVariance == b.m_endSizeVariance && Same(a.m_color, b.m_color) && Same(a.m_colorVariance, b.m_colorVariance) &&
           a.m_unknown70 == b.m_unknown70 && a.m_unknown74 == b.m_unknown74 && a.m_endAlpha == b.m_endAlpha && a.m_endAlphaVariance == b.m_endAlphaVariance &&
           a.m_accel == b.m_accel && a.m_accelVariance == b.m_accelVariance;
}

bool Same(const S_ParticleDef &a, const S_ParticleDef &b)
{
    if (a.m_frames.size() != b.m_frames.size() || a.m_phases.size() != b.m_phases.size())
        return false;
    for (size_t i = 0; i < a.m_phases.size(); ++i) {
        if (!Same(*a.m_phases[i], *b.m_phases[i]))
            return false;
    }
    return std::memcmp(a.m_frames.data(), b.m_frames.data(), a.m_frames.size() * sizeof(S_ParticleFrame)) == 0 && a.m_loopFrame == b.m_loopFrame &&
           a.m_frameTime == b.m_frameTime && a.m_burstMin == b.m_burstMin && a.m_burstMax == b.m_burstMax && a.m_rate == b.m_rate &&
           a.m_unknown30 == b.m_unknown30 && a.m_fadeStart == b.m_fadeStart && a.m_fadeRate == b.m_fadeRate && a.m_repeat == b.m_repeat &&
           a.m_delay == b.m_delay && a.m_flags == b.m_flags && Same(a.m_pos, b.m_pos) && Same(a.m_posVariance, b.m_posVariance) && a.m_size == b.m_size &&
           a.m_sizeVariance == b.m_sizeVariance && a.m_speed == b.m_speed && a.m_speedVariance == b.m_speedVariance && a.m_alpha == b.m_alpha &&
           a.m_alphaVariance == b.m_alphaVariance && a.m_rotation == b.m_rotation && a.m_rotationVariance == b.m_rotationVariance;
}

bool Same(const S_EffectDef &a, const S_EffectDef &b)
{
    if (a.m_particles.size() != b.m_particles.size())
        return false;
    for (size_t i = 0; i < a.m_particles.size(); ++i) {
        if (!Same(*a.m_particles[i], *b.m_particles[i]))
            return false;
    }
    return a.IsUsable() == b.IsUsable() && a.m_texture == b.m_texture.c_str() && a.m_lit == b.m_lit && a.m_blendMode == b.m_blendMode &&
           a.m_range == b.m_range && a.m_unknown1C == b.m_unknown1C && a.m_srcBlend == b.m_srcBlend && a.m_dstBlend == b.m_dstBlend;
}

std::vector<S_LoadoutPreset *> ReadPresets(const std::string &file, Problems &problems)
{
    std::vector<S_LoadoutPreset *> presets;
    for (size_t at = 8; at + sizeof(S_LoadoutPreset) <= file.size(); at += sizeof(S_LoadoutPreset)) {
        presets.push_back(new S_LoadoutPreset);
        std::memcpy(static_cast<void *>(presets.back()), &file[at], sizeof(S_LoadoutPreset));
    }
    loadout_table::Change(presets, problems);
    return presets;
}

bool Same(const S_LoadoutPreset &a, const S_LoadoutPreset &b)
{
    return std::string(a.name) == b.name && std::memcmp(&a.head, &b.head, 5 * sizeof(int)) == 0 && a.beltCount == b.beltCount && a.backpackCount == b.backpackCount &&
           std::memcmp(a.belt, b.belt, static_cast<size_t>(a.beltCount) * sizeof *a.belt) == 0 &&
           std::memcmp(a.backpackItems, b.backpackItems, static_cast<size_t>(a.backpackCount) * sizeof *a.belt) == 0 && a.flags == b.flags &&
           a.textId == b.textId && a.unknown1b4 == b.unknown1b4;
}

bool Same(const S_CarEffectDef &a, const S_CarEffectDef &b)
{
    // (What follows a name's end, a colour's fourth number and the end are not used.)
    return std::string(a.texture) == b.texture && std::string(a.alphaTexture) == b.alphaTexture && std::memcmp(a.color1, b.color1, 12) == 0 &&
           std::memcmp(a.color2, b.color2, 12) == 0 && std::memcmp(a.rect, b.rect, offsetof(S_CarEffectDef, unknownDC) - offsetof(S_CarEffectDef, rect)) == 0;
}

// `wanted` and `got` of any table: all the same.
template <class Records, class SameFunction> void Compare(const Records &wanted, const Records &got, const char *what, SameFunction same)
{
    CHECK(!wanted.empty() && wanted.size() == got.size());
    size_t right = 0;
    for (size_t i = 0; i < std::min(wanted.size(), got.size()); ++i) {
        if (CHECK(same(wanted[i], got[i])))
            ++right;
        else
            std::printf("  %s %d\n", what, static_cast<int>(i));
    }
    std::printf("%s: %d, each the same\n", what, static_cast<int>(right));
}

void TestConverted(const std::string &table, const char *file, const char *text, const char *stock)
{
    const std::string original = WholeFile(file), changed = WholeFile(text), base = stock ? WholeFile(stock) : "";
    Problems problems, none;
    const auto use = [&](bool converted) {
        g_original = converted ? base : original;
        Use(table, converted ? changed : "");
    };
    if (table == "particles") {
        g_original = original;
        const Effects wanted = ReadEffects("", none);
        g_original = base;
        Compare(wanted, ReadEffects(changed, problems), "effects", [](const auto &a, const auto &b) { return Same(*a, *b); });
    } else if (table == "car_effects") {
        std::vector<S_CarEffectDef> wanted, got;
        use(false);
        car_effect_table::Read(wanted, none);
        use(true);
        car_effect_table::Read(got, problems);
        Compare(wanted, got, "effects", [](const S_CarEffectDef &a, const S_CarEffectDef &b) { return Same(a, b); });
    } else if (table == "tyres") {
        std::vector<tyre_table::S_Type> wanted, got;
        use(false);
        tyre_table::Read(wanted, none);
        use(true);
        tyre_table::Read(got, problems);
        // (Over nothing they come by their numbers.)
        const auto sort = [](std::vector<tyre_table::S_Type> &types) {
            std::sort(types.begin(), types.end(), [](const auto &a, const auto &b) { return a.id < b.id; });
            for (tyre_table::S_Type &type : types)
                std::sort(type.surfaces.begin(), type.surfaces.end(), [](const auto &a, const auto &b) { return a.material < b.material; });
        };
        sort(wanted);
        sort(got);
        Compare(wanted, got, "types", [](const tyre_table::S_Type &a, const tyre_table::S_Type &b) {
            return a.id == b.id && tyre_table::Checksum({a}) == tyre_table::Checksum({b}) && a.surfaces.size() == b.surfaces.size();
        });
        CHECK(tyre_table::Checksum(wanted) == tyre_table::Checksum(got));
    } else if (table == "loadouts") {
        Use();
        const auto wanted = ReadPresets(original, none);
        Use(table, changed);
        const auto got = ReadPresets(base, problems);
        Compare(wanted, got, "kits", [](const S_LoadoutPreset *a, const S_LoadoutPreset *b) { return Same(*a, *b); });
    } else if (table == "speech") {
        std::vector<speech_table::S_Set> wanted, got;
        use(false);
        speech_table::Read(wanted, none);
        use(true);
        speech_table::Read(got, problems);
        Compare(wanted, got, "sets", [](speech_table::S_Set a, speech_table::S_Set b) {
            std::sort(a.sentences.begin(), a.sentences.end());
            std::sort(b.sentences.begin(), b.sentences.end());
            return a.present == b.present && a.sentences == b.sentences;
        });
    } else if (table == "morphs") {
        auto wanted = std::make_unique<S_MorphTable>(), got = std::make_unique<S_MorphTable>();
        use(false);
        morph_table::Read(*wanted, none);
        use(true);
        morph_table::Read(*got, problems);
        int states = 0;
        for (int i = 0; i < MORPH_GROUPS * MORPH_STATES; ++i) {
            CHECK((wanted->weights[i].valid == 1) == (got->weights[i].valid == 1));
            for (int channel = 0; wanted->weights[i].valid == 1 && channel < MORPH_CHANNELS; ++channel) {
                CHECK(wanted->flags[i].channels[channel] == got->flags[i].channels[channel]);
                for (int target = 0; wanted->flags[i].channels[channel] && target < MORPH_TARGETS; ++target) {
                    const float weight = wanted->weights[i].weights[channel][target];
                    CHECK(got->weights[i].weights[channel][target] == (std::fabs(weight) <= 10.0f ? weight : 0.0f));
                }
                ++states;
            }
        }
        CHECK(states > 0);
    } else {
        CHECK(!"a table of this test");
    }
    // (An effect that the mod only renamed is written whole, and takes the place of the old one.)
    for (const std::string &problem : problems) {
        std::printf("%s\n", problem.c_str());
        CHECK(problem.find(" takes the place of ") != std::string::npos);
    }
}

}  // namespace

int main(int argc, char **argv)
{
    TestEffects();
    TestCarEffects();
    TestTyres();
    TestRoster();
    TestLoadouts();
    TestSpeech();
    TestMorphs();
    if (argc >= 4)
        TestConverted(argv[1], argv[2], argv[3], argc > 4 ? argv[4] : nullptr);
    std::puts(g_failed ? "FAILED" : "all right");
    return g_failed != 0;
}

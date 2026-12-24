// How far a weapon's own sounds are heard (game/item_instances.cpp: the reload, the empty click, the bolt), by the
// player and by the AI, after a silenced shot and after any other. The engine and the game are faked. build.bat; run
// weapon_sounds_test.exe ("weapon_sounds: N checks, 0 failures").
//
// A silenced shot's noise for the AI has its range scaled by 0.3. The original leaves the scale in the request the
// weapon sounds share, so the reload after it was heard 2.1 m far, and not at all in third person.
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cstdio>
#include <vector>

#define protected public
#define private public
#include "common/chunk.h"
#include "game/actor.h"
#include "game/actors_module.h"
#include "game/game.h"
#include "game/human.h"
#include "game/item_defs.h"
#include "game/items.h"
#include "game/items_module.h"
#include "game/particles.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/shots.h"
#include "game/sound_module.h"
#include "game/sound_table.h"
#include "ls3d/i3d.h"
#undef private
#undef protected

namespace {
int checks, failures;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        ++checks;                                                                   \
        if (!(cond)) {                                                              \
            ++failures;                                                             \
            std::printf("FAIL %s:%d: %s\n", __func__, __LINE__, #cond);             \
        }                                                                           \
    } while (0)

// Tables\IngameSounds.def: the far range of the soldiers' weapons' reload and bolt sounds. gamecam.set: the third
// person camera's distance behind the soldier.
constexpr float FAR_RANGE = 7.0f;
constexpr float CAMERA_DISTANCE = 3.0f;
constexpr float SILENCED_SCALE = 0.3f;
constexpr int RELOAD_SOUND = 21, BOLT_SOUND = 31, EMPTY_SOUND = 4;
constexpr int PLAYED_SLOT = 7, AI_SLOT = 8;

std::vector<S_SoundRequest> g_sounds;
bool g_firstPerson, g_silenced;
alignas(16) unsigned char g_soundModuleBytes[0x400], g_gameBytes[0x1000], g_ownerBytes[0x4000], g_frameBytes[2][0x400];

// Whether C_SoundModule::Play plays a request `distance` m from the camera; and how far the AI hears it (0: not told).
bool IsPlayed(const S_SoundRequest &r, float distance)
{
    return !(r.flags & SOUND_AI_ONLY) && distance <= FAR_RANGE * r.farScale;
}
float AiScale(const S_SoundRequest &r) { return r.flags & SOUND_SILENT_TO_AI ? 0.0f : r.farScale; }

int CountPlayed(float distance)
{
    int n = 0;
    for (const S_SoundRequest &r : g_sounds)
        n += IsPlayed(r, distance);
    return n;
}
int CountForAi(float scale)
{
    int n = 0;
    for (const S_SoundRequest &r : g_sounds)
        n += AiScale(r) != 0.0f && AiScale(r) == scale;
    return n;
}
int CountForAi()
{
    int n = 0;
    for (const S_SoundRequest &r : g_sounds)
        n += AiScale(r) != 0.0f;
    return n;
}
}  // namespace

// ============================================================ the game, faked

uint32_t g_gameRole;

int C_SoundModule::Play(const S_SoundRequest &request)
{
    g_sounds.push_back(request);
    return request.flags & SOUND_AI_ONLY ? AI_SLOT : PLAYED_SLOT;
}
void C_SoundModule::Stop(int *slot) { *slot = -1; }
I3D_sound *C_SoundModule::GetSound(int slot) const
{
    return slot == PLAYED_SLOT ? reinterpret_cast<I3D_sound *>(g_frameBytes[0]) : nullptr;
}
S_SoundGroup *C_SoundModule::GetGroup(int, int) const { return nullptr; }     // (no sound frames for the shots)
C_SoundModule *GetSoundModule() { return reinterpret_cast<C_SoundModule *>(g_soundModuleBytes); }
C_game *GetGame() { return reinterpret_cast<C_game *>(g_gameBytes); }
bool C_game::IsFirstPersonView() const { return g_firstPerson; }
bool C_Human::IsLocalPlayer() const { return true; }
void C_Human::RemoveItem(int, bool) {}
bool C_ItemDef::IsSilenced() const { return g_silenced; }

// Not reached by the test.
C_ItemDef::C_ItemDef(E_ItemRecordType recordType, int id) : m_recordType(recordType), m_id(id) {}
C_ItemDef::~C_ItemDef() {}
void C_ItemDef::Save(int *, void *) {}
void C_ItemDef::Load(int *, const void *) {}
I3D_frame *C_ItemDef::GetModel() { return nullptr; }
void C_FirearmComp::Save(int *, void *) {}
void C_FirearmComp::Load(int, const void *) {}
C_ItemDef *GetItemDef(int) { return nullptr; }
void MeleeAttack(C_Actor *, C_Item *, bool, const S_vector &, const S_vector &) {}
bool CloneFrameTree(I3D_frame *&, I3D_frame *, I3D_frame *) { return false; }
void ReleaseFrameTree(I3D_frame *) {}
void C_ItemsModule::DestroyItem(C_Item *) {}
void C_ItemsModule::AddRespawningItem(C_Item *) {}
void C_ItemsModule::RemoveRespawningItem(C_Item *) {}
void C_ItemsModule::DropItem(C_Item *, C_Actor *, int) {}
C_Actor *C_ActorsModule::GetActor(int) const { return nullptr; }
int C_ParticlesModule::Create(int, const S_matrix &, I3D_frame *, bool, bool) { return 0; }
bool C_chunk::Begin(uint16_t) { return false; }
bool C_chunk::Descend(uint16_t &) { return false; }
bool C_chunk::Ascend(uint32_t *) { return false; }
int C_chunk::RemainingSize() const { return 0; }
bool C_chunk::Read(void *, int) { return false; }
void C_chunk::WriteChunk(uint16_t, const void *, int) {}
void C_ShotManager::FireBullet(C_Actor *, C_Item *, const S_vector &, const S_vector &, bool, uint32_t, int) {}
void C_ShotManager::FireProjectile(C_Actor *, C_Item *, const S_vector &, const S_vector &, I3D_frame *, int, bool, bool,
                                   uint32_t) {}
void C_ShotManager::ThrowItem(C_Actor *, C_Item *, const S_vector &, const S_vector &, bool) {}
template <> HRESULT C_ResourceCache<I3D_sound>::OpenInto(I3D_sound *, const char *, uint32_t, void *, void *, int)
{
    return E_FAIL;
}
void I3D_frame::UpdateWMatrixProc() {}
void __stdcall S_quat::Make(const S_matrix &) {}
void __stdcall S_quat::Normalize() {}
extern "C" I3D_driver *I3DGetDriver() { return nullptr; }

// ============================================================ the tests

namespace {
class C_TestDef : public C_ItemDef {
public:
    C_TestDef() : C_ItemDef(ITEM_ANIMATED, 1) {}
    int GetCarryMode() override { return 0; }
    int GetBehaviour() override { return 0; }
};

C_Actor *Owner() { return reinterpret_cast<C_Actor *>(g_ownerBytes); }
I3D_frame *Frame(int i) { return reinterpret_cast<I3D_frame *>(g_frameBytes[i]); }

// (Never deleted: its frames are not real.)
C_WeaponItem &Weapon()
{
    static C_WeaponItem *weapon;
    if (!weapon) {
        auto *comp = new C_FirearmComp;
        comp->m_reloadSound = RELOAD_SOUND;
        comp->m_boltSound = BOLT_SOUND;
        comp->m_lastShotSound = -1;
        auto *def = new C_TestDef;
        def->m_component = comp;
        weapon = new C_WeaponItem;
        weapon->m_def = def;
        weapon->m_frame = Frame(0);
        weapon->m_shotDummy = Frame(1);
    }
    return *weapon;
}

// A shot, whose noise the AI hears (it is made at most once a second).
void Shoot(bool silenced)
{
    g_silenced = silenced;
    Weapon().m_lastNoiseTime = GetGame()->GetMissionTime() - 5000;
    g_sounds.clear();
    Weapon().PlayShotSound(Owner(), Frame(1), false);
    CHECK(g_sounds.size() == 1);
    CHECK(CountForAi(silenced ? SILENCED_SCALE : 1.0f) == 1);
    g_sounds.clear();
}

// The sounds after a shot: played once as far as the table says, in both views; the AI's range as the original's.
void TestAfter(bool silenced, bool firstPerson)
{
    g_firstPerson = firstPerson;
    const float aiScale = silenced ? SILENCED_SCALE : 1.0f;

    Shoot(silenced);
    Weapon().PlayReloadSound(Owner(), firstPerson);
    CHECK(CountPlayed(CAMERA_DISTANCE) == 1);
    CHECK(CountPlayed(FAR_RANGE) == 1);
    CHECK(CountPlayed(FAR_RANGE + 0.1f) == 0);
    CHECK(CountForAi() == 1 && CountForAi(aiScale) == 1);
    CHECK(Weapon().m_soundId == PLAYED_SLOT);           // (what StopReloadSound stops: not the AI's)
    for (const S_SoundRequest &r : g_sounds) {
        CHECK(r.chapter == SOUND_CHAPTER_WEAPON_MANIPULATION && r.group == RELOAD_SOUND);
        CHECK(r.attachTo == Frame(1) && r.source == Owner());
        CHECK(((r.flags & SOUND_AMBIENT) != 0) == firstPerson);
    }

    Shoot(silenced);
    Weapon().PlayEmptySound(Owner());
    CHECK(CountPlayed(CAMERA_DISTANCE) == 1);
    CHECK(CountForAi() == 1 && CountForAi(aiScale) == 1);
    CHECK(g_sounds.back().group == EMPTY_SOUND);

    Shoot(silenced);
    Weapon().PlayActionSounds(Owner());                 // the bolt: the AI does not hear it
    CHECK(CountPlayed(CAMERA_DISTANCE) == 1);
    CHECK(CountForAi() == 0);
    CHECK(g_sounds.back().group == BOLT_SOUND);
}

// Another player's reload comes from the server (SetRounds).
void TestSetRounds()
{
    g_firstPerson = false;
    Shoot(true);
    Weapon().SetRounds(Owner(), -1, 30);
    CHECK(Weapon().GetLoadedRounds() == 30.0f);
    CHECK(CountPlayed(CAMERA_DISTANCE) == 1);
}

// After a shot that is not silenced there is one request, as in the original.
void TestOneRequest()
{
    Shoot(false);
    Weapon().PlayReloadSound(Owner(), false);
    CHECK(g_sounds.size() == 1 && g_sounds[0].flags == 0);
}
}  // namespace

int main()
{
    g_gameRole = GAME_ROLE_LOCAL;
    for (bool silenced : {false, true}) {
        for (bool firstPerson : {false, true})
            TestAfter(silenced, firstPerson);
    }
    TestSetRounds();
    TestOneRequest();
    std::printf("weapon_sounds: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}

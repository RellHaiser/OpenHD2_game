// Climbing onto vehicles (game/human_special_moves.cpp): the climb key's TryClimbOver as it is, with the real collision
// world, before made-up boxes; the rest of the soldier faked. MinGW; build.bat; run climb_vehicles_test.exe
// ("climb_vehicles: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#include "game/anim_table.h"

#define protected public
#define private public
#include "game/collision.h"
#include "game/game.h"
#include "game/host_options.h"
#include "game/human.h"
#include "game/human_anim_tables.h"
#include "game/human_equipment.h"
#include "game/human_internal.h"
#include "game/human_movement.h"
#include "game/ladder.h"
#include "game/world.h"
#include "ls3d/i3d.h"
#include "ls3d/rw_data.h"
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

// The volumes' types as C_Vehicle::Start gives them: the body's, and the one 0.5 m deeper.
constexpr uint32_t BODY = 0x201, SECOND = 0x202, CRATE = 0;
constexpr float RADIUS = 0.3f;

bool g_option, g_local, g_server;
std::vector<int> g_requests;

// A zeroed object without its constructor (its class is not linked).
template <class T> T *Raw()
{
    char *memory = static_cast<char *>(::operator new(sizeof(T) + 16));
    memory += (16 - reinterpret_cast<uintptr_t>(memory) % 16) % 16;
    std::memset(static_cast<void *>(memory), 0, sizeof(T));
    return reinterpret_cast<T *>(memory);
}

S_CollisionMesh g_mesh;                                 // no static geometry
S_CollisionGrid g_grid;
S_CollisionGridCell *g_cells[16];
S_matrix g_identity;

C_Human *g_human;
C_HumanMovement *g_movement;
C_HumanWork *g_work;
C_HumanLocomotion *g_locomotion;

void SetUp()
{
    std::memset(static_cast<void *>(&g_mesh), 0, sizeof g_mesh);
    g_mesh.cellSizeX = g_mesh.cellSizeY = g_mesh.cellSizeZ = 10.0f;
    g_grid = {-20.0f, -20.0f, 10.0f, 10.0f, 4, 4, g_cells};
    g_collisionWorld.m_mesh = &g_mesh;
    g_collisionWorld.m_grid = &g_grid;
    std::memset(static_cast<void *>(&g_identity), 0, sizeof g_identity);
    for (int i = 0; i < 4; ++i)
        g_identity.m[i][i] = 1.0f;
    g_human = Raw<C_Human>();
    g_movement = Raw<C_HumanMovement>();
    g_work = Raw<C_HumanWork>();
    g_locomotion = Raw<C_HumanLocomotion>();
    new (&g_movement->m_remoteActions) decltype(g_movement->m_remoteActions)();
    g_human->m_body.movement = g_movement;
    g_human->m_body.work = g_work;
    g_movement->m_owner = g_human;
    g_human->m_direction = {0.0f, 0.0f, 1.0f, 0.0f};
}

// A box from the ground (or `bottom`) to `top` in front of the soldier, 0.5 m from him and 3 m long.
struct S_Box {
    S_CollisionVolume volume;
    S_Box(uint32_t type, float top, float bottom = 0.0f)
    {
        volume.flags = COLLISION_SHAPE_BOX;
        volume.type = type;
        volume.bbox.min = S_vector(-1.0f, bottom, 0.5f);
        volume.bbox.max = S_vector(1.0f, top, 3.5f);
        volume.center = S_vector(0.0f, 0.0f, 0.0f);
        volume.matrix = volume.invMatrix = &g_identity;
        volume.radius = 6.0f;
        g_collisionWorld.AddVolume(&volume);
    }
    ~S_Box() { g_collisionWorld.RemoveVolume(&volume); }
};

struct S_Result {
    bool climbs;
    int anim;
};

// The climb key at the origin, facing +z, standing still.
S_Result Climb()
{
    g_requests.clear();
    g_movement->m_unknownA2C = g_movement->m_unknownA30 = MOVE_NO_TIME;
    g_movement->m_unknown9AC = g_movement->m_useState = MOVE_NO_TIME;
    g_movement->m_animState.anim.anim = 0x2D;
    g_movement->m_stanceVolumeCount = 3;
    g_movement->m_unknown740 = {0.0f, 1.2f, 0.0f, 0.0f};
    static S_CollisionVolume trail[4];
    for (int i = 0; i < 3; ++i) {
        g_movement->m_stanceSpheres[i] = {0.0f, RADIUS + 0.6f * static_cast<float>(i), 0.0f, RADIUS};
        g_movement->m_trailVolumes[i] = &trail[i];
    }
    g_work->m_request.stance = HUMAN_STANCE_STAND;
    C_HumanSpecialMoves moves;
    moves.Init(g_movement, g_locomotion, nullptr, nullptr, g_human);
    S_HumanAnimState next;
    next.anim.anim = 0x0A;                              // (what C_HumanWork asks with)
    const bool climbs = moves.TryClimbOver(&next);
    return {climbs, next.anim.anim};
}

bool Climbs(uint32_t type, float top)
{
    const S_Box box(type, top);
    return Climb().climbs;
}

// Single player: a vehicle with the option alone, anything else either way.
void TestOption()
{
    g_gameRole = GAME_ROLE_LOCAL;
    g_local = true;
    for (const bool on : {false, true}) {
        g_option = on;
        CHECK(!Climb().climbs);                         // nothing there
        for (const float top : {0.5f, 1.0f, 1.3f, 2.0f}) {
            CHECK(Climbs(CRATE, top));
            CHECK(Climbs(BODY, top) == on);
        }
        CHECK(!Climbs(SECOND, 1.0f));                   // the deeper volume is no obstacle
        CHECK(!Climbs(BODY, 0.2f) && !Climbs(CRATE, 0.2f));   // a step
        CHECK(!Climbs(BODY, 2.8f) && !Climbs(CRATE, 2.8f));   // too high
    }
}

// The climb is that for a crate of the vehicle's height.
void TestHeights()
{
    g_option = g_local = true;
    const struct {
        float top;
        int anim;
    } heights[] = {{0.5f, 0x0A}, {1.0f, 0x0B}, {1.3f, 0x0C}, {2.0f, 0x0D}};
    for (const auto &h : heights) {
        for (const uint32_t type : {CRATE, BODY}) {
            const S_Box box(type, h.top);
            const S_Result result = Climb();
            CHECK(result.climbs && result.anim == h.anim);
            CHECK(std::fabs(g_movement->m_unknown958 - h.top) < 0.02f);
        }
    }
}

// Under a ceiling there is no room on the vehicle. One with a roof in reach is climbed onto the roof.
void TestRoom()
{
    g_option = g_local = true;
    const S_Box car(BODY, 1.0f);
    CHECK(Climb().climbs);
    {
        const S_Box ceiling(CRATE, 6.0f, 1.5f);
        CHECK(!Climb().climbs);
    }
    const S_Box roof(BODY, 2.0f, 1.5f);
    CHECK(Climb().climbs && std::fabs(g_movement->m_unknown958 - 2.0f) < 0.02f);
}

// The soldiers the AI moves keep to 1.12's rule.
void TestAI()
{
    g_option = true;
    g_local = false;
    g_gameRole = GAME_ROLE_LOCAL;
    CHECK(!Climbs(BODY, 1.0f) && Climbs(CRATE, 1.0f));
    g_gameRole = GAME_ROLE_SERVER;
    g_server = true;
    CHECK(!Climbs(BODY, 1.0f) && Climbs(CRATE, 1.0f));
    g_server = false;
}

// A client's own soldier: the climb goes to the others as any other does, once.
void TestClient()
{
    g_gameRole = GAME_ROLE_CLIENT;
    g_local = true;
    g_option = true;
    CHECK(Climbs(BODY, 1.0f) && g_requests == std::vector<int>{REMOTE_REQUEST_CLIMB_B});
    g_option = false;                                   // the host's is off
    CHECK(!Climbs(BODY, 1.0f) && g_requests.empty());
    g_gameRole = GAME_ROLE_LOCAL;
}

}  // namespace

// ---- faked: what the climb uses

namespace host_options {
bool IsOn(E_HostOption option) { return option == CLIMB_VEHICLES && g_option; }
}
bool C_Human::IsLocalPlayer() const { return g_local; }
bool C_Human::IsServerSimulated() const { return g_server; }
void C_Human::SendRemoteRequest(int request) { g_requests.push_back(request); }
void S_HumanAnimRef::Normalize() { valid = true; }
void C_HumanMovement::RemoveCollision(bool) {}
void C_HumanMovement::RestoreCollision(bool) {}
void C_HumanMovement::UpdateStanceVolumes(int) {}
void C_HumanWork::SetLookAt(const S_vector4 &, bool) {}
void C_HumanWork::SetStance(int, bool) {}
void C_HumanAnimMixer::SetVelocity(const S_vector4 &, float, float, S_vector4 *) {}
int ProcessMoveContacts(C_HumanMovement *, S_MoveContacts *, bool, C_Actor **) { return 0; }

// ---- only linked

void C_Human::DropCarried() {}
uint32_t C_Human::GetStanceFlags() const { return 0; }
void C_HumanAnimMixer::AddMove(const S_vector4 &, int) {}
void C_HumanAnimMixer::AddMove2(const S_vector4 &, int) {}
void C_HumanAnimMixer::FadeOutTrack(int, int) {}
void C_HumanAnimMixer::MoveTo(const S_vector4 &, float, int) {}
void C_HumanAnimMixer::Slide(const S_vector4 &, int) {}
void C_HumanAnimMixer::UpdateStages(int, int, bool, const S_MixerAnim *) {}
void C_HumanAnimPlayer::PlayAnimation(const char *, int, int, int) {}
I3D_frame *C_HumanEquipment::GetModel(int) const { return nullptr; }
void C_HumanEquipment::OnAnimationEvent(int) {}
void C_HumanEquipment::PutAwayHandsItem(bool) {}
void C_HumanEquipment::SetFlashlight(bool) {}
int C_HumanLocomotion::GetTurnTime(const S_vector &) { return 0; }
void C_HumanLocomotion::StopSwimSound(bool) {}
void C_HumanMorph::SetExhausted(bool, bool) {}
void C_HumanMorph::ShowDeathFace() {}
void C_HumanMovement::OnDropBody(C_Human *) {}
void C_HumanMovement::SetPushState(int, bool) {}
void C_HumanMovement::SetSeatMode(int, bool) {}
void C_HumanMovement::StopUseSound() {}
void C_HumanMovement::UpdateDummies() {}
void C_HumanMovement::UpdateHitSpheres() {}
void C_HumanWeaponPose::StartDeath(uint32_t, const float *, I3D_animation_set *, int, C_Human *) {}
void C_HumanWork::Play(int, bool) {}
void C_HumanWork::SetFacingDir(const S_vector &, bool) {}
void C_Ladder::AddClimber(C_Human *) {}
void C_Ladder::RemoveClimber(C_Human *) {}
int GetCollisionMaterial(const S_CollisionVolume *) { return -1; }
C_game *GetGame() { return nullptr; }
void I3D_frame::UpdateWMatrixProc() {}
void RotateAboutY(S_vector &, float) {}
float AngleBetween2D(const float *, const float *) { return 0.0f; }
extern "C" I3D_driver *I3DGetDriver() { return nullptr; }
extern "C" {
int RW_DATA_CALL dtaOpen(const char *, bool) { return -1; }
int RW_DATA_CALL dtaRead(int, void *, int) { return 0; }
int RW_DATA_CALL dtaSeek(int, int, int) { return 0; }
bool RW_DATA_CALL dtaClose(int) { return true; }
}

// (animations.toml's: nobody dies here.)
const anim_table::S_Animations &anim_table::Get()
{
    static const S_Animations table;
    return table;
}

int main()
{
    SetUp();
    TestOption();
    TestHeights();
    TestRoom();
    TestAI();
    TestClient();
    std::printf("climb_vehicles: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}

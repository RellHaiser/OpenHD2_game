// The rooms' reverb (game/room_acoustics.cpp, game/room_reverb.cpp) in made-up levels of boxes, the engine's sectors and
// the collision's ray test faked. MinGW; build.bat; run room_reverb_test.exe ("room_reverb: N checks, 0 failures").
#if defined(_WIN32)
#include <windows.h>
#else
#include "common/win_shim.h"
#endif

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#define protected public
#define private public
#include "game/collision.h"
#include "game/game.h"
#include "game/materials.h"
#include "game/room_acoustics.h"
#include "game/room_reverb.h"
#include "ls3d/i3d.h"
#undef private
#undef protected

using namespace room_acoustics;

S_MaterialRules g_materialRules[MAX_MATERIALS + 1];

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

enum { CONCRETE = 55, WOOD = 25, SNOW = 34, BORDER = 76 };

// As materials.toml has them.
void SetMaterialRules()
{
    const auto absorbs = [](int material, float low, float middle, float high) {
        const float bands[] = {low, middle, high};
        std::memcpy(g_materialRules[material].soundAbsorption, bands, sizeof bands);
    };
    absorbs(CONCRETE, 0.02f, 0.03f, 0.05f);
    absorbs(WOOD, 0.15f, 0.09f, 0.08f);
    absorbs(SNOW, 0.45f, 0.80f, 0.95f);
    g_materialRules[BORDER].border = MATERIAL_BORDER_STOPS_SHOTS;
}

// ---- the level: rectangles across an axis, each of a material
struct S_Wall {
    int axis;
    float at;
    S_vector min, max;
    int material;
};
std::vector<S_Wall> g_walls;
S_CollisionVolume g_hit;
int g_rays;

float At(const S_vector &v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

// The six sides of a box; `skip` (0 - 5: low x, high x, low y ...) leaves one out.
void AddBox(const S_vector &min, const S_vector &max, int material, int skip = -1)
{
    for (int side = 0; side < 6; ++side) {
        if (side != skip)
            g_walls.push_back({side / 2, At(side % 2 ? max : min, side / 2), min, max, material});
    }
}

}  // namespace

S_CollisionVolume *C_CollisionWorld::RayTest(const S_vector &from, const S_vector &dir, S_vector *hitPos, S_vector *,
                                             uint32_t excludeTypes, uint32_t excludeFlags) const
{
    ++g_rays;
    CHECK(excludeTypes == 0xFFFFFFFF && excludeFlags == COLLISION_FLAG_BULLETS_PASS);
    float nearest = 1.0f;
    const S_Wall *found = nullptr;
    for (const S_Wall &wall : g_walls) {
        const float d = At(dir, wall.axis);
        if (d == 0.0f)
            continue;
        const float t = (wall.at - At(from, wall.axis)) / d;
        if (t <= 0.0f || t > nearest)
            continue;
        const S_vector pos = from + dir * t;
        bool on = true;
        for (int a = 0; a < 3; ++a)
            on = on && (a == wall.axis || (At(pos, a) >= At(wall.min, a) - 0.001f && At(pos, a) <= At(wall.max, a) + 0.001f));
        if (on) {
            nearest = t;
            found = &wall;
        }
    }
    if (!found)
        return nullptr;
    *hitPos = from + dir * nearest;
    g_hit.flags = static_cast<uint32_t>(found->material) << 24;
    return &g_hit;
}

namespace {

struct S_Boxes : C_Shape {
    std::vector<I3D_bbox> boxes;    // the first is the room
    static bool In(const I3D_bbox &b, const S_vector &p)
    {
        return p.x >= b.min.x && p.x <= b.max.x && p.y >= b.min.y && p.y <= b.max.y && p.z >= b.min.z && p.z <= b.max.z;
    }
    bool IsInside(const S_vector &p) const override { return In(boxes[0], p); }
    bool IsIndoors(const S_vector &p) const override
    {
        for (const I3D_bbox &b : boxes) {
            if (In(b, p))
                return true;
        }
        return false;
    }
};

I3D_bbox Box(const S_vector &min, const S_vector &max)
{
    I3D_bbox b = {};
    b.min = min;
    b.max = max;
    return b;
}

S_Room MeasureBox(const S_vector &size, int material, int skip = -1)
{
    g_walls.clear();
    AddBox(S_vector(0, 0, 0), size, material, skip);
    S_Boxes shape;
    shape.boxes.push_back(Box(S_vector(0, 0, 0), size));
    S_Room room;
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    return room;
}

bool Near(float a, float b, float part) { return std::fabs(a - b) <= std::fabs(b) * part; }

void TestMeasure()
{
    // A closed box: 4 V / S and Eyring's formula, within the sampling's error.
    const S_vector sizes[] = {S_vector(6, 3, 5), S_vector(10, 3, 4), S_vector(20, 8, 20), S_vector(2, 3, 12)};
    for (const S_vector &s : sizes) {
        const S_Room room = MeasureBox(s, CONCRETE);
        const float volume = s.x * s.y * s.z, area = 2.0f * (s.x * s.y + s.y * s.z + s.x * s.z);
        CHECK(Near(room.path, 4.0f * volume / area, 0.25f));
        CHECK(room.open == 0.0f);
        CHECK(Near(room.absorption[BAND_LOW], 0.02f, 0.001f) && Near(room.absorption[BAND_MIDDLE], 0.03f, 0.001f) &&
              Near(room.absorption[BAND_HIGH], 0.05f, 0.001f));
        const float expected = 0.161f * volume / (area * -std::log(0.97f) + 4.0f * 0.001f * volume);
        CHECK(Near(room.decay[BAND_MIDDLE], expected, 0.25f));
        CHECK(room.decay[BAND_LOW] > room.decay[BAND_MIDDLE] && room.decay[BAND_MIDDLE] > room.decay[BAND_HIGH]);
    }
    const S_vector size(6, 3, 5);
    const S_Room concrete = MeasureBox(size, CONCRETE), wood = MeasureBox(size, WOOD), snow = MeasureBox(size, SNOW);
    CHECK(wood.decay[BAND_MIDDLE] < concrete.decay[BAND_MIDDLE] * 0.5f);
    CHECK(snow.decay[BAND_MIDDLE] < 0.1f);
    CHECK(MeasureBox(S_vector(12, 6, 10), CONCRETE).decay[BAND_MIDDLE] > concrete.decay[BAND_MIDDLE] * 1.5f);

    // The same twice: nothing random.
    const S_Room again = MeasureBox(size, CONCRETE);
    CHECK(std::memcmp(&again, &concrete, sizeof again) == 0);

    // Without its ceiling the sound is gone there: about that side's part of the surface.
    const S_Room open = MeasureBox(size, CONCRETE, 3);
    CHECK(open.open > 0.15f && open.open < 0.45f);
    CHECK(open.decay[BAND_MIDDLE] < concrete.decay[BAND_MIDDLE] * 0.25f);
    CHECK(Near(open.path, concrete.path, 0.01f));       // (as far as the room goes)

    // An open side to another room: goes on to that room's walls, nothing is lost; without that room it is.
    g_walls.clear();
    AddBox(S_vector(0, 0, 0), size, CONCRETE, 1);
    AddBox(S_vector(6, 0, 0), S_vector(12, 3, 5), CONCRETE, 0);
    S_Boxes shape;
    shape.boxes = {Box(S_vector(0, 0, 0), size), Box(S_vector(6, 0, 0), S_vector(12, 3, 5))};
    S_Room room;
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    CHECK(room.open == 0.0f && room.decay[BAND_MIDDLE] > concrete.decay[BAND_MIDDLE]);
    shape.boxes.pop_back();
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    CHECK(room.open > 0.06f && room.open < 0.24f);      // (that side is 0.12 of the surface)

    // A player's border across the room is not there for the sound.
    MeasureBox(size, CONCRETE);
    g_walls.push_back({0, 3.0f, S_vector(0, 0, 0), size, BORDER});
    shape.boxes = {Box(S_vector(0, 0, 0), size)};
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    CHECK(room.open == 0.0f && Near(room.path, concrete.path, 0.02f) && Near(room.absorption[BAND_MIDDLE], 0.03f, 0.001f));

    // A wall a little outside the room's shape is still its wall.
    shape.boxes = {Box(S_vector(0.3f, 0.3f, 0.3f), S_vector(5.7f, 2.7f, 4.7f))};
    MeasureBox(size, CONCRETE);
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    CHECK(room.open == 0.0f);

    // A shape that reaches down into the ground: measured above the floor only. Without any floor, not at all.
    shape.boxes = {Box(S_vector(0, -6, 0), size)};
    CHECK(Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));
    CHECK(room.open == 0.0f && Near(room.path, concrete.path, 0.15f) && Near(room.absorption[BAND_MIDDLE], 0.03f, 0.001f));
    shape.boxes = {Box(S_vector(0, 0, 0), size)};
    MeasureBox(size, CONCRETE);
    g_walls.erase(g_walls.begin() + 2);
    CHECK(!Measure(shape, shape.boxes[0].min, shape.boxes[0].max, room));

    MeasureBox(size, CONCRETE);

    // A shape no place is in, and a box without an end.
    struct S_Nowhere : S_Boxes {
        bool IsInside(const S_vector &) const override { return false; }
    } nowhere;
    nowhere.boxes = {Box(S_vector(0, 0, 0), size)};
    CHECK(!Measure(nowhere, S_vector(0, 0, 0), size, room));
    struct S_Everywhere : S_Boxes {
        bool IsInside(const S_vector &) const override { return true; }
        bool IsIndoors(const S_vector &) const override { return true; }
    } everywhere;
    CHECK(Measure(everywhere, S_vector(0, 0, 0), size, room));
    g_rays = 0;
    CHECK(!Measure(everywhere, S_vector(-1e30f, 0, 0), S_vector(1e30f, 1, 1), room) && g_rays == 0);
}

void TestReverbOf()
{
    // A bare bunker: the authors' levels.
    S_Room room = MeasureBox(S_vector(8, 3.5f, 6), CONCRETE);
    S_Reverb r = ReverbOf(room);
    CHECK(r.room == -390 && r.roomHF == -440 && r.reflections == -716 && r.reverb == 0);
    CHECK(r.decayTime == room.decay[BAND_MIDDLE] && r.decayHFRatio < 1.0f && r.decayLFRatio > 1.0f);
    CHECK(r.reflectionsDelay > 0.005f && r.reflectionsDelay < 0.03f && r.reverbDelay > r.reflectionsDelay);
    // What takes ten times as much is 10 dB weaker.
    room.absorption[BAND_MIDDLE] = 1.0f - std::exp(-0.5f);
    r = ReverbOf(room);
    CHECK(std::abs(r.reverb + 1000) <= 1 && std::abs(r.reflections + 1716) <= 1);
    // The pitch wavers in a long reverb only, as much as the bunkers' from their decay on.
    const float depths[][2] = {{0.5f, 0.0f}, {1.5f, 0.0f}, {1.85f, 0.1055f}, {2.2f, 0.211f}, {4.0f, 0.211f}, {50.0f, 0.211f}};
    for (const auto &d : depths) {
        room.decay[BAND_MIDDLE] = d[0];
        r = ReverbOf(room);
        CHECK(r.modulationTime == 0.25f && std::fabs(r.modulationDepth - d[1]) < 0.0001f);
    }
    // EAX 3's ranges, whatever the room.
    for (const float decay : {0.0f, 0.01f, 1.0f, 100.0f}) {
        for (const float other : {0.0f, 1.0f, 100.0f}) {
            for (const float path : {0.0f, 3.0f, 1000.0f}) {
                room.absorption[BAND_MIDDLE] = path > 100.0f ? 1.0f : 0.0f;
                room.decay[BAND_MIDDLE] = decay;
                room.decay[BAND_LOW] = room.decay[BAND_HIGH] = other;
                room.path = path;
                r = ReverbOf(room);
                CHECK(r.decayTime >= 0.1f && r.decayTime <= 20.0f && r.decayHFRatio >= 0.1f && r.decayHFRatio <= 2.0f &&
                      r.decayLFRatio >= 0.1f && r.decayLFRatio <= 2.0f && r.reflections >= -10000 && r.reflections <= 1000 &&
                      r.reverb >= -10000 && r.reverb <= 2000 && r.reflectionsDelay >= 0.0f && r.reflectionsDelay <= 0.3f &&
                      r.reverbDelay >= 0.0f && r.reverbDelay <= 0.1f);
            }
        }
    }
}

// ---- the game: a scene whose primary sector has the rooms
constexpr int NUM_PARAMS = 22;
struct S_Sector {
    alignas(16) uint8_t bytes[0x400];
    I3D_bbox box;
    uintptr_t params[NUM_PARAMS];
    int sets;
    bool dead;          // (freed with its scene: nobody may touch it)
};
std::vector<S_Sector *> g_sectors;
void *g_sectorVt[0x100 / 4];
alignas(16) uint8_t g_sceneBytes[0x800], g_gameBytes[sizeof(C_game)];
S_Sector g_primary;
bool g_haveGame = true;
int g_enums;

S_Sector *Of(I3D_sector *s) { return reinterpret_cast<S_Sector *>(s); }

void __stdcall F_EnumFrames(I3D_sector *self, I3D_ENUMPROC *callback, void *context, uint32_t mask, const char *name)
{
    CHECK(Of(self) == &g_primary && mask == ENUMF_SECTOR && !name);
    ++g_enums;
    for (S_Sector *s : g_sectors) {
        if (callback(reinterpret_cast<I3D_frame *>(s), context))
            return;
    }
}
HRESULT __stdcall F_SetParam(I3D_sector *self, int index, uintptr_t value)
{
    CHECK(!Of(self)->dead && Of(self) != &g_primary && index >= 0 && index < NUM_PARAMS);
    Of(self)->params[index] = value;
    ++Of(self)->sets;
    return 0;
}
uintptr_t __stdcall F_GetParam(I3D_sector *self, int index)
{
    CHECK(!Of(self)->dead);
    return Of(self)->params[index];
}
bool __stdcall F_IsInside(I3D_sector *self, const S_vector &pos)
{
    CHECK(!Of(self)->dead);
    return S_Boxes::In(Of(self)->box, pos);
}

S_Sector *AddSector(const S_vector &min, const S_vector &max)
{
    S_Sector *s = new S_Sector();
    *reinterpret_cast<void **>(s->bytes) = g_sectorVt;
    s->box = Box(min, max);
    I3D_frame *frame = reinterpret_cast<I3D_frame *>(s);
    frame->m_bound.bbox = s->box;
    frame->OrFrameFlags(FRMFLAGS_BOUND_VALID);
    s->params[2] = 1490;        // LS3DF's defaults
    s->params[5] = 7;
    s->params[7] = 11;
    g_sectors.push_back(s);
    return s;
}

float FloatOf(uintptr_t bits)
{
    const uint32_t b = static_cast<uint32_t>(bits);
    float v;
    std::memcpy(&v, &b, 4);
    return v;
}

void EndScene()
{
    for (S_Sector *s : g_sectors)
        s->dead = true;         // (left allocated, so that a late call shows)
    g_sectors.clear();
}

void TestReverb()
{
    const S_vector size(8, 3.5f, 6), next(8, 0, 0);
    g_walls.clear();
    AddBox(S_vector(0, 0, 0), size, CONCRETE, 1);       // (open to the other)
    AddBox(next, next + size, WOOD, 0);
    S_Sector *bare = AddSector(S_vector(0, 0, 0), size), *wood = AddSector(next, next + size);
    S_Sector *own = AddSector(S_vector(0, 0, 0), size);         // the mission's own reverb, however weak
    own->params[11] = 1;
    const S_Sector bareBefore = *bare, ownBefore = *own;

    // Outside a mission nothing happens.
    g_rays = 0;
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(g_rays == 0 && bare->sets == 0);
    room_reverb::Stop();

    // Off, then on during the mission.
    room_reverb::Start(room_reverb::MODE_OFF);
    CHECK(g_rays == 0 && bare->sets == 0);
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(bare->sets > 0 && wood->sets > 0);
    CHECK(std::memcmp(own, &ownBefore, sizeof *own) == 0);
    // The engine's formulas for the values (LS3DF's SetSoundEnvironment).
    S_Boxes shape;
    shape.boxes = {bare->box, wood->box, own->box};
    S_Room room;
    CHECK(Measure(shape, bare->box.min, bare->box.max, room));
    const S_Reverb r = ReverbOf(room);
    const uintptr_t *p = bare->params;
    CHECK(std::fabs(FloatOf(p[11]) * 10000.0f - 10000.0f - r.room) < 1.0f);
    CHECK(std::fabs(FloatOf(p[1]) * 10000.0f - 10000.0f - r.roomHF) < 1.0f);
    CHECK(std::fabs(static_cast<float>(p[2]) - r.decayTime * 1000.0f) < 1.0f);
    CHECK(std::fabs(FloatOf(p[3]) * 1.9f + 0.1f - r.decayHFRatio) < 0.001f);
    CHECK(std::fabs(FloatOf(p[10]) * 1.9f + 0.1f - r.decayLFRatio) < 0.001f);
    CHECK(std::fabs(FloatOf(p[4]) * 11000.0f - 10000.0f - r.reflections) < 1.0f);
    CHECK(std::fabs(static_cast<float>(p[5]) - r.reflectionsDelay * 1000.0f) < 1.0f);
    CHECK(std::fabs(FloatOf(p[6]) * 12000.0f - 10000.0f - r.reverb) < 1.0f);
    CHECK(std::fabs(static_cast<float>(p[7]) - r.reverbDelay * 1000.0f) < 1.0f);
    CHECK(p[14] == 250 && FloatOf(p[15]) == r.modulationDepth && FloatOf(wood->params[15]) < r.modulationDepth);
    CHECK(wood->params[2] < bare->params[2] && FloatOf(wood->params[6]) < FloatOf(p[6]));

    // Every frame the same: no work.
    const int rays = g_rays, sets = bare->sets, enums = g_enums;
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(g_rays == rays && bare->sets == sets && g_enums == enums);
    // Off again: as the mission had it. And on once more.
    room_reverb::Set(room_reverb::MODE_OFF);
    CHECK(std::memcmp(bare->params, bareBefore.params, sizeof bareBefore.params) == 0);
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(bare->params[11] != 0);

    // All rooms: the mission's own is replaced too, with nothing left of its echo; the room's own again afterwards.
    room_reverb::Set(room_reverb::MODE_MISSING);
    const S_Sector bareMissing = *bare;
    for (int k = 0; k < 20; ++k)
        own->params[k] = 1000 + k;      // (whatever the mission has)
    const S_Sector ownSet = *own;
    S_Sector *nowhere = AddSector(S_vector(500, 0, 500), S_vector(505, 3, 505));     // (no walls, no floor: not measured)
    nowhere->params[11] = 7;
    room_reverb::Set(room_reverb::MODE_ALL);
    CHECK(std::memcmp(bare->params, bareMissing.params, sizeof bare->params) == 0);
    for (int k = 0; k < NUM_PARAMS; ++k)
        CHECK(k == 9 || own->params[k] == bare->params[k]);     // (the same box; 9: how long the engine fades into it)
    CHECK(own->params[9] == 1009 && nowhere->params[11] == 7 && nowhere->sets == 0);
    CHECK(FloatOf(own->params[0]) == 1.0f && FloatOf(own->params[8]) == 1.0f && own->params[12] == 250 && own->params[13] == 0 &&
          own->params[16] == 0 && FloatOf(own->params[17]) == 0.949999988f &&
          FloatOf(own->params[18]) == 0.210526317f && FloatOf(own->params[19]) == 0.234693885f);
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(std::memcmp(own->params, ownSet.params, sizeof own->params) == 0);
    CHECK(std::memcmp(bare->params, bareMissing.params, sizeof bare->params) == 0);
    room_reverb::Set(room_reverb::MODE_ALL);
    room_reverb::Set(room_reverb::MODE_OFF);
    CHECK(std::memcmp(own->params, ownSet.params, sizeof own->params) == 0);
    CHECK(std::memcmp(bare->params, bareBefore.params, sizeof bare->params) == 0);
    room_reverb::Set(room_reverb::MODE_ALL);

    // The mission ends, the module still updates, the next one starts on with other rooms.
    room_reverb::Stop();
    CHECK(std::memcmp(bare->params, bareBefore.params, sizeof bareBefore.params) == 0);
    CHECK(std::memcmp(own->params, ownSet.params, sizeof own->params) == 0);
    room_reverb::Set(room_reverb::MODE_MISSING);
    CHECK(bare->params[11] == 0);
    EndScene();
    room_reverb::Set(room_reverb::MODE_OFF);
    room_reverb::Set(room_reverb::MODE_MISSING);
    S_Sector *second = AddSector(S_vector(0, 0, 0), size);
    room_reverb::Start(room_reverb::MODE_MISSING);
    CHECK(second->params[11] != 0);
    room_reverb::Stop();
    CHECK(second->params[11] == 0);

    // A mission that never stopped: its rooms, gone with their scene, are left alone.
    room_reverb::Start(room_reverb::MODE_MISSING);
    EndScene();
    second = AddSector(S_vector(0, 0, 0), size);
    room_reverb::Start(room_reverb::MODE_MISSING);
    CHECK(second->params[11] != 0);
    room_reverb::Stop();
    CHECK(second->params[11] == 0);

    // Without a level's collision, without a game.
    g_collisionWorld.m_mesh = nullptr;
    room_reverb::Start(room_reverb::MODE_MISSING);
    CHECK(second->params[11] == 0);
    room_reverb::Stop();
    g_haveGame = false;
    room_reverb::Start(room_reverb::MODE_MISSING);
    room_reverb::Stop();
    CHECK(second->params[11] == 0);
}

}  // namespace

C_game *GetGame() { return g_haveGame ? reinterpret_cast<C_game *>(g_gameBytes) : nullptr; }

int main()
{
    SetMaterialRules();
    alignas(16) static uint8_t mesh[64];
    reinterpret_cast<uintptr_t &>(g_collisionWorld.m_mesh) = reinterpret_cast<uintptr_t>(mesh);
    g_sectorVt[I3D_SLOT_INDEX(0x44, 0x5C)] = reinterpret_cast<void *>(F_EnumFrames);
    g_sectorVt[I3D_SLOT_INDEX(0x84, 0x5C)] = reinterpret_cast<void *>(F_SetParam);
    g_sectorVt[I3D_SLOT_INDEX(0x88, 0x5C)] = reinterpret_cast<void *>(F_GetParam);
    g_sectorVt[I3D_SLOT_INDEX(0x8C, 0x5C)] = reinterpret_cast<void *>(F_IsInside);
    *reinterpret_cast<void **>(g_primary.bytes) = g_sectorVt;
    I3D_scene *scene = reinterpret_cast<I3D_scene *>(g_sceneBytes);
    *const_cast<I3D_sector **>(&scene->Field<I3D_sector *>(LS3D_OFFSET(0x1F8, 0x258))) = reinterpret_cast<I3D_sector *>(&g_primary);
    reinterpret_cast<C_game *>(g_gameBytes)->m_scene = scene;

    TestMeasure();
    TestReverbOf();
    TestReverb();
    std::printf("room_reverb: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}

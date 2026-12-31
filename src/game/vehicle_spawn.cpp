// Vehicles put into the mission by the console (see vehicle_spawn.h).
#include "game/vehicle_spawn.h"

#ifndef HD2_DEDICATED   // (single player's)

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <vector>

#include "common/chunk.h"
#include "game/actors_module.h"
#include "game/car.h"
#include "game/collision.h"
#include "game/game.h"
#include "game/game_texts.h"
#include "game/geffects.h"
#include "game/human.h"
#include "game/pending.h"
#include "game/resource_cache.h"
#include "game/team.h"
#include "game/vehicle_types.h"

namespace vehicle_spawn {

namespace {

enum : int {
    TEXT_NO_VEHICLE = 24190,                            // %s
    TEXT_NO_TYPE = 24191,                               // %s
    TEXT_NO_ROOM = 24192,
    TEXT_MODELS = 24194,
    TEXT_MISSING_IN_SAVE = 24195,                       // %s
    TEXT_NO_MORE = 24196,
};

enum : uint16_t {
    CHUNK_VEHICLE = 1,                                  // one for each, in their order
    CHUNK_VEHICLE_MODEL = 2,
    CHUNK_VEHICLE_TYPE = 3,
    CHUNK_VEHICLE_PLACE = 4,                            // the position, the direction
};

// (The pairs of soldiers and vehicles near each other are kept by numbers of 8 bits: periodic_links.cpp.)
constexpr size_t MOST = 32;
constexpr size_t NAMES_IN_LINE = 6;

// The place looked for.
constexpr float GAP = 2.0f;                             // between the soldier and the vehicle
constexpr float FARTHER[] = {0.0f, 2.0f, 5.0f, 9.0f};
constexpr float ASIDE[] = {0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f, 180.0f};   // degrees
constexpr float CHEST = 1.3f;
constexpr float GROUND_FROM = 3.0f, GROUND_REACH = 12.0f;   // looked for from so far above the soldier's feet, so far down
constexpr float MOST_SLOPE = 0.5f;
constexpr float MOST_HOLLOW = 1.0f;                     // under a wheel
constexpr float DEEPEST_WATER = 0.8f;
constexpr float CLEARANCE = 0.4f;                       // round the vehicle, and what it can stand over
constexpr float DROP = 0.05f;
constexpr float PROBE = 0.35f, PROBE_STEP = 0.5f;       // the spheres that look for what is in the way

// What is no ground (people, dead bodies, light things, mines), and what is not in the way.
constexpr uint32_t NOT_GROUND = 0x100 | 0x10000 | 0xC8002 | COLLISION_TYPE_PLACE;
constexpr uint32_t NOT_GROUND_FLAGS = 0x230000;
constexpr uint32_t NOT_IN_WAY = 0xC8002 | COLLISION_TYPE_PLACE;
constexpr uint32_t NOT_IN_WAY_FLAGS = COLLISION_FLAG_WATER;   // (as for the vehicles' bodies, and no water)

struct S_Spawned {
    std::string model, type;                            // the model's file; the type's name, or empty
    S_vector pos, dir;                                  // where it was put
    C_Car *car;
};
std::vector<S_Spawned> g_spawned;

void Say(const std::string &line) { GetGame()->PrintMessage(S_vector(255.0f, 255.0f, 255.0f), "%s", line.c_str()); }
void Say(int text, const std::string &name) { Say(C_fstr(g_texts.Get(text).c_str(), name.c_str()).c_str()); }

std::string Lower(std::string text)
{
    for (char &c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

// --- the vehicle ---------------------------------------------------------------------------------

// The model in the scene, or null. (The scene has the reference.)
I3D_model *AddModel(const std::string &file)
{
    auto *const model = static_cast<I3D_model *>(I3DGetDriver()->CreateFrame(FRAME_MODEL));
    // (As the mission's loader, but not in the scene before it is known to be there.)
    model->SetName(C_fstr("spawned_vehicle_%d", static_cast<int>(g_spawned.size()) + 1));
    if (g_modelCache.OpenInto(model, file.c_str()) < 0) {
        model->Release();
        return nullptr;
    }
    GetGame()->GetScene()->AddFrame(model);
    model->Release();
    GetGEffects()->CreateShadow(model);
    model->Update();
    return model;
}

void FreeDataBelow(I3D_frame *frame)
{
    FreeFrameData(frame);
    for (I3D_frame *child = frame->GetFirstChild(); child; child = child->GetNextSibling())
        FreeDataBelow(child);
}

void RemoveModel(I3D_frame *model)
{
    model->AddRef();
    GetGame()->RemoveAnimatedModel(model);
    FreeDataBelow(model);
    model->LinkTo(nullptr, 0);
    GetGame()->GetScene()->RemoveFrame(model);
    model->Release();
}

// Makes the model a vehicle at the place, and starts it. False when it is none.
bool Start(I3D_model *model, S_Spawned spawned)
{
    model->SetPosInline(spawned.pos);
    model->SetWorldDir(spawned.dir, 0.0f);
    model->Update();
    GetGame()->GetScene()->UpdateFrameSector(model, model->GetWorldPos());
    if (model->GetAnimation(0))
        GetGame()->AddAnimatedModel(model);

    auto *const car = static_cast<C_Car *>(g_actorsModule.CreateActor(ACTOR_CAR, model, true, -1));
    if (!car)
        return false;
    if (!car->SetFrame(model)) {
        g_actorsModule.DestroyActor(car, true);
        return false;
    }
    const auto &types = vehicle_types::Table().types;
    const auto type = types.find(spawned.type);
    if (type != types.end())
        car->SetType(type->second);
    car->StartMission(true);
    car->StartMission(false);
    spawned.car = car;
    g_spawned.push_back(std::move(spawned));
    return true;
}

// The type that the table has for the model; empty: none.
std::string TypeOfModel(const std::string &model)
{
    const auto &models = vehicle_types::Table().models;
    const auto found = models.find(Lower(model));
    return found == models.end() ? std::string() : found->second.type;
}

// The model by the name that was typed, in the scene, and its file. Null: there is none.
I3D_model *FindModel(std::string name, std::string &file)
{
    if (name.size() > 4 && Lower(name.substr(name.size() - 4)) == ".4ds")
        name.resize(name.size() - 4);
    // (The table's names first: "tiger" is La_Tiger.)
    file = !TypeOfModel(name).empty() || TypeOfModel("la_" + name).empty() ? name : "la_" + name;
    I3D_model *model = AddModel(file);
    if (!model && Lower(file).compare(0, 3, "la_") != 0) {
        file = "la_" + file;
        model = AddModel(file);
    }
    return model;
}

// --- the place -----------------------------------------------------------------------------------

S_CollisionVolume *Hit(const S_vector &from, const S_vector &to, uint32_t types, uint32_t flags)
{
    return g_collisionWorld.RayTest(from, to - from, nullptr, nullptr, types, flags);
}

// (Both ways: a wall can have one side only.)
bool Free(const S_vector &a, const S_vector &b, uint32_t types)
{
    return !Hit(a, b, types, NOT_IN_WAY_FLAGS) && !Hit(b, a, types, NOT_IN_WAY_FLAGS);
}
bool FreeForProbe(const S_vector &a, const S_vector &b)
{
    return !CollisionSphereTest(a, b - a, PROBE, nullptr, nullptr, NOT_IN_WAY, NOT_IN_WAY_FLAGS) &&
           !CollisionSphereTest(b, a - b, PROBE, nullptr, nullptr, NOT_IN_WAY, NOT_IN_WAY_FLAGS);
}

// The ground below; false: none, or under water.
bool GroundAt(const S_vector &from, float &height)
{
    S_vector ground, normal;
    if (!g_collisionWorld.RayTest(from, S_vector(0.0f, -GROUND_REACH, 0.0f), &ground, &normal, NOT_GROUND, NOT_GROUND_FLAGS))
        return false;
    height = ground.y;
    S_vector surface;
    return !g_collisionWorld.RayTestWater(ground, S_vector(0.0f, 100.0f, 0.0f), &surface, &normal, 0) ||
           surface.y - ground.y < DEEPEST_WATER;
}

struct S_Size {
    float halfWidth, halfLength, height;
};

// Whether the vehicle can stand with the middle of its bottom above (`x`, `z`), looking along `forward` (level). Then
// `middle` is that point on the ground, and `dir` the way it looks along the slope.
bool StandsAt(float x, float z, const S_vector &forward, const S_Size &size, const S_vector &feet, S_vector &middle, S_vector &dir)
{
    const S_vector right(forward.z, 0.0f, -forward.x);
    float heights[3][3];                                // from the back to the front, from the left to the right
    for (int along = 0; along < 3; ++along) {
        for (int across = 0; across < 3; ++across) {
            const S_vector offset = forward * (size.halfLength * static_cast<float>(along - 1)) +
                                    right * (size.halfWidth * static_cast<float>(across - 1));
            if (!GroundAt(S_vector(x + offset.x, feet.y + GROUND_FROM, z + offset.z), heights[along][across]))
                return false;
        }
    }
    const float front = heights[2][0] + heights[2][1] + heights[2][2], back = heights[0][0] + heights[0][1] + heights[0][2];
    const float slope = (front - back) / 3.0f / (2.0f * size.halfLength);
    if (std::fabs(slope) > MOST_SLOPE)
        return false;
    // The lowest plane with that slope that no part of the ground is above.
    float highest = -1e30f, lowest = 1e30f;
    for (int along = 0; along < 3; ++along) {
        for (int across = 0; across < 3; ++across) {
            const float level = heights[along][across] - slope * size.halfLength * static_cast<float>(along - 1);
            highest = std::max(highest, level);
            lowest = std::min(lowest, level);
        }
    }
    if (highest - lowest > MOST_HOLLOW)
        return false;
    middle = S_vector(x, highest, z);
    dir = S_vector(forward.x, slope, forward.z).Normalized();

    // Nothing in the space it takes, nor between it and the soldier.
    const S_vector chest(feet.x, feet.y + CHEST, feet.z);
    if (!Free(chest, S_vector(x, highest + CHEST, z), NOT_GROUND))
        return false;
    const auto point = [&](float along, float up, float across) {
        const float length = (size.halfLength + CLEARANCE) * along;
        return middle + forward * length + right * ((size.halfWidth + CLEARANCE) * across) + S_vector(0.0f, up + slope * length, 0.0f);
    };
    // (In rows close enough that no thin post is between them.)
    const float bottom = CLEARANCE + PROBE, wide = 2.0f * (size.halfWidth + CLEARANCE - PROBE);
    const int rows = 1 + static_cast<int>(std::ceil(std::max(0.0f, size.height - bottom) / PROBE_STEP));
    const int columns = 1 + static_cast<int>(std::ceil(wide / PROBE_STEP));
    for (int row = 0; row < rows; ++row) {
        const float up = bottom + PROBE_STEP * static_cast<float>(row);
        for (int column = 0; column < columns; ++column) {
            const float across = (static_cast<float>(column) / static_cast<float>(columns - 1) - 0.5f) * wide / (size.halfWidth + CLEARANCE);
            if (!FreeForProbe(point(-1.0f, up, across), point(1.0f, up, across)))
                return false;
        }
    }
    for (const float along : {-1.0f, 0.0f, 1.0f}) {
        for (const float across : {-1.0f, 0.0f, 1.0f}) {
            if (!Free(point(along, CLEARANCE, across), point(along, size.height + CLEARANCE, across), NOT_IN_WAY))
                return false;
        }
    }
    return true;
}

// Where the model can stand near the soldier; it looks the same way as they do.
bool FindPlace(C_Human *player, I3D_model *model, S_Spawned &spawned)
{
    const I3D_bbox box = ComputeHierarchyBox(model);
    if (!box.IsValid())
        return false;
    const S_vector feet = player->GetFrame()->GetWorldPos();
    S_vector forward = player->GetFrame()->GetWorldDir();
    forward.y = 0.0f;
    if (forward.Square() < 1e-4f)
        forward = S_vector(0.0f, 0.0f, 1.0f);
    forward = forward.Normalized();
    const S_vector right(forward.z, 0.0f, -forward.x);
    const S_Size size = {(box.max.x - box.min.x) * 0.5f, (box.max.z - box.min.z) * 0.5f, box.max.y - box.min.y};

    for (const float farther : FARTHER) {
        for (const float degrees : ASIDE) {
            const float angle = degrees * 0.01745329252f, along = std::cos(angle), across = std::sin(angle);
            const float distance = std::fabs(along) * size.halfLength + std::fabs(across) * size.halfWidth + GAP + farther;
            const S_vector place = feet + (forward * along + right * across) * distance;
            S_vector middle, dir;
            if (!StandsAt(place.x, place.z, forward, size, feet, middle, dir))
                continue;
            // From the middle of the bottom to the model's own point.
            spawned.pos = middle - dir * ((box.min.z + box.max.z) * 0.5f) - right * ((box.min.x + box.max.x) * 0.5f);
            spawned.pos.y += DROP - box.min.y;
            spawned.dir = dir;
            return true;
        }
    }
    return false;
}

void ShowModels()
{
    Say(g_texts.Get(TEXT_MODELS).c_str());
    std::string line;
    size_t count = 0;
    const auto &models = vehicle_types::Table().models;
    for (const auto &model : models) {
        line += (line.empty() ? "" : ", ") + (model.first.compare(0, 3, "la_") == 0 ? model.first.substr(3) : model.first);
        if (++count % NAMES_IN_LINE == 0 || count == models.size()) {
            Say(line);
            line.clear();
        }
    }
}

}  // namespace

void Command(const std::string &line)
{
    std::string all = line;
    all.erase(std::remove(all.begin(), all.end(), '"'), all.end());
    while (!all.empty() && all.back() == ' ')
        all.pop_back();
    if (all.empty()) {
        ShowModels();
        return;
    }
    C_Human *const player = g_teamManager.GetPlayerTeam()->GetActivePlayer();
    if (!player || !player->IsAlive())
        return;
    if (g_spawned.size() >= MOST) {
        Say(g_texts.Get(TEXT_NO_MORE).c_str());
        return;
    }
    // (A model's name can have spaces, "La_Panzer III": so the last word is the type only when there is no such model.)
    std::string file, type;
    I3D_model *model = FindModel(all, file);
    if (!model) {
        const size_t space = all.rfind(' ');
        if (space != std::string::npos) {
            model = FindModel(all.substr(0, all.find_last_not_of(' ', space) + 1), file);
            type = all.substr(space + 1);
            if (!vehicle_types::Table().types.count(type))
                type = Lower(type);
        }
        if (!model) {
            Say(TEXT_NO_VEHICLE, all);
            return;
        }
        if (!vehicle_types::Table().types.count(type)) {
            Say(TEXT_NO_TYPE, type);
            RemoveModel(model);
            return;
        }
    }
    S_Spawned spawned = {file, type.empty() ? TypeOfModel(file) : type, {}, {}, nullptr};
    if (!FindPlace(player, model, spawned)) {
        Say(g_texts.Get(TEXT_NO_ROOM).c_str());
        RemoveModel(model);
    } else if (!Start(model, std::move(spawned))) {
        Say(TEXT_NO_VEHICLE, all);
        RemoveModel(model);
    }
}

void RemoveAll()
{
    // (From the last one: the actor that goes is always the list's last, and no other gets a new number.)
    while (!g_spawned.empty()) {
        C_Car *const car = g_spawned.back().car;
        g_spawned.pop_back();
        I3D_frame *const model = car->GetFrame();
        model->AddRef();
        car->StopMission(false);
        car->StopMission(true);
        g_actorsModule.DestroyActor(car, true);
        RemoveModel(model);
        model->Release();
    }
}

void Forget() { g_spawned.clear(); }
bool Any() { return !g_spawned.empty(); }

void Save(C_chunk &chunk)
{
    for (const S_Spawned &spawned : g_spawned) {
        const float place[6] = {spawned.pos.x, spawned.pos.y, spawned.pos.z, spawned.dir.x, spawned.dir.y, spawned.dir.z};
        chunk.Begin(CHUNK_VEHICLE);
        chunk.WriteStringChunk(CHUNK_VEHICLE_MODEL, spawned.model.c_str());
        chunk.WriteStringChunk(CHUNK_VEHICLE_TYPE, spawned.type.c_str());
        chunk.WriteChunk(CHUNK_VEHICLE_PLACE, place, static_cast<int>(sizeof place));
        chunk.Ascend();
    }
}

bool Load(C_chunk &chunk)
{
    // (A damaged file's chunk can be shorter than its own header: RemainingSize() is below 0.)
    const auto next = [&chunk](uint16_t &id) { return chunk.RemainingSize() > 0 && chunk.Descend(id) && chunk.RemainingSize() >= 0; };
    RemoveAll();
    uint16_t id = 0;
    while (g_spawned.size() < MOST && next(id)) {
        S_Spawned spawned = {};
        float place[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
        while (next(id)) {
            char text[256];
            if (id == CHUNK_VEHICLE_PLACE)
                chunk.Read(place, static_cast<int>(sizeof place));
            else if ((id == CHUNK_VEHICLE_MODEL || id == CHUNK_VEHICLE_TYPE) && chunk.ReadString(text, sizeof text))
                (id == CHUNK_VEHICLE_MODEL ? spawned.model : spawned.type) = text;
            chunk.Ascend();
        }
        chunk.Ascend();
        spawned.pos = S_vector(place[0], place[1], place[2]);
        spawned.dir = S_vector(place[3], place[4], place[5]);
        // (The type's name may be gone with a mod: the model's then.)
        if (!vehicle_types::Table().types.count(spawned.type))
            spawned.type = TypeOfModel(spawned.model);
        const std::string name = spawned.model;
        I3D_model *const model = AddModel(name);
        if (!model || !Start(model, std::move(spawned))) {
            if (model)
                RemoveModel(model);
            RemoveAll();
            Say(TEXT_MISSING_IN_SAVE, name);
            return false;
        }
    }
    return true;
}

}  // namespace vehicle_spawn

#endif

// The ammunition belts of mounted guns (see weapon_belt.h).
#include "game/weapon_belt.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

#include "game/belt_stand.h"
#include "game/collision.h"
#include "game/game.h"
#include "game/resource_cache.h"                        // g_modelCache
#include "ls3d/i3d.h"

namespace {

// Farther from the eye the rounds are not drawn, nor does the chain move (the fixed belts' rounds end there as well).
constexpr float MAX_DISTANCE = 20.0f;
// More than hang at any gun: 2.5 m of belt.
constexpr std::size_t MAX_SHOWN = 200;
// The ground for the box is looked for from so far above to so far below its place in the model.
constexpr float STAND_ABOVE = 0.7f, STAND_BELOW = 1.0f;
// It is not raised more than this part of the way up to the gun.
constexpr float STAND_RISE = 0.5f;
// What it does not stand on: all that can move, water, and what a walking soldier passes.
constexpr uint32_t STAND_PASSED_TYPES = 0xFFFFFFFF, STAND_PASSED_FLAGS = 0x230000;
constexpr float DEGREE = 0.0174532925f;
// A vehicle's speed is taken over so many seconds, and no belt is thrown about by more than this at once (metres a second).
constexpr float SPEED_TIME = 0.1f;
constexpr float MAX_PUSH = 1.0f;

// The number of `key` in the frame's properties, or `otherwise`.
float Number(const I3D_frame *frame, const char *key, float otherwise)
{
    const std::string value = FrameProperty(frame->GetUserProps(), key);
    return value.empty() ? otherwise : static_cast<float>(std::atof(value.c_str()));
}

struct S_Found {
    const char *what;
    std::vector<I3D_frame *> frames;
};

uint32_t __stdcall CollectByProps(I3D_frame *frame, void *context)
{
    auto *found = static_cast<S_Found *>(context);
    if (std::strstr(frame->GetUserProps(), found->what))
        found->frames.push_back(frame);
    return 0;
}

uint32_t __stdcall CollectByName(I3D_frame *frame, void *context)
{
    auto *found = static_cast<S_Found *>(context);
    if (std::strcmp(frame->GetShortName(), found->what) == 0)
        found->frames.push_back(frame);
    return 0;
}

S_vector Axis(const I3D_frame *frame, int axis)
{
    return frame->GetMatrix()(axis).Normalized();
}

} // namespace

bool C_WeaponBelt::Init(I3D_frame *model, int seat, int barrel, int capacity)
{
    Done();
    char name[32];
    std::snprintf(name, sizeof name, "BELT%02d_%02d", seat, barrel);
    m_gun = model->FindChildFrame(name, FRAME_MASK_DUMMY);
    if (!m_gun || capacity < 1)
        return false;
    S_BeltShape shape;
    shape.pitch = Number(m_gun, "pitch", 0.0f);
    shape.roll = Number(m_gun, "roll", shape.roll / DEGREE) * DEGREE;
    shape.fan = Number(m_gun, "fan", shape.fan / DEGREE) * DEGREE;
    for (int i = 1;; ++i) {
        std::snprintf(name, sizeof name, "beltway%d", i);
        I3D_frame *way = m_gun->FindChildFrame(name, FRAME_MASK_DUMMY);
        if (!way) {
            std::snprintf(name, sizeof name, "beltway%d_%02d_%02d", i, seat, barrel);
            way = model->FindChildFrame(name, FRAME_MASK_DUMMY);
        }
        if (!way)
            break;
        m_way.push_back(way);
    }
    const std::string file = FrameProperty(m_gun->GetUserProps(), "belt");
    if (file.empty() || !(shape.pitch > 0.001f) || m_way.size() < 2) {
        Done();
        return false;
    }

    auto *parts = static_cast<I3D_model *>(I3DGetDriver()->CreateFrame(FRAME_MODEL));
    if (g_modelCache.OpenInto(parts, file.c_str()) >= 0) {
        if (I3D_frame *round = parts->FindChildFrame("round", FRAME_MASK_VISUAL)) {
            m_holder = I3DGetDriver()->CreateFrame(FRAME_DUMMY);
            m_holder->SetName("beltpart");
            m_holder->LinkTo(model, 0);
            m_holder->SetOn(false);
            m_holder->Update();
            m_round = belt_parts::AddCopy(round, m_holder);
        }
    }
    parts->Release();                                   // (the copies hold its meshes)
    if (!m_round) {
        Done();
        return false;
    }

    m_model = model;
    std::snprintf(name, sizeof name, "BELTBOX%02d_%02d", seat, barrel);
    m_box = model->FindChildFrame(name, FRAME_MASK_DUMMY);
    m_slack = m_box ? std::max(1.0f, Number(m_box, "slack", 1.05f)) : 1.0f;
    m_hasFloor = !FrameProperty(m_gun->GetUserProps(), "floor").empty();
    m_floor = Number(m_gun, "floor", 0.0f);
    S_Found legs{"beltleg", {}}, store{"beltstore", {}};
    model->EnumFrames(&CollectByName, &legs, FRAME_MASK_DUMMY, nullptr);
    for (I3D_frame *leg : legs.frames)
        m_legs.push_back({leg, Number(leg, "length", 0.0f), Number(leg, "radius", 0.01f)});
    model->EnumFrames(&CollectByProps, &store, FRAME_MASK_VISUAL, nullptr);
    for (I3D_frame *frame : store.frames) {
        if (belt_parts::IsOf(frame, seat, barrel))
            m_store.push_back({frame, frame->GetPos()});
    }
    m_fixed.Hide(model, seat, barrel);
    m_chain.Init(shape);
    m_feed.Start(capacity);
    m_capacity = capacity;
    m_pitch = shape.pitch;
    m_sinks = m_box ? Number(m_box, "sinks", 0.0f) : 0.0f;
    std::snprintf(name, sizeof name, "BELTSTAND%02d_%02d", seat, barrel);
    m_stand = m_box ? model->FindChildFrame(name, FRAME_MASK_DUMMY) : nullptr;
    m_stands = false;
    if (m_stand)
        m_standAt = m_stand->GetPos();
    CountBoxed();
    m_shownFired = -1;
    m_fresh = true;
    m_hidden = false;
    return true;
}

void C_WeaponBelt::CountBoxed()
{
    float way = m_box ? (m_box->GetWorldPos() - m_way.back()->GetWorldPos()).Magnitude() * m_slack : 0.0f;
    for (std::size_t i = 1; i < m_way.size(); ++i)
        way += (m_way[i]->GetWorldPos() - m_way[i - 1]->GetWorldPos()).Magnitude();
    m_boxed = std::max(1.0f, static_cast<float>(m_capacity) - way / m_pitch);
}

void C_WeaponBelt::Stand()
{
    m_stands = true;
    const S_vector at = m_stand->GetWorldPos(), x = Axis(m_stand, 0), z = Axis(m_stand, 2), above(0.0f, STAND_ABOVE, 0.0f);
    const float length = Number(m_stand, "length", 0.3f), rise = STAND_RISE * (m_way.back()->GetWorldPos().y - at.y);
    const S_BeltStand stand = FindBeltStand(length, Number(m_stand, "width", 0.1f), Number(m_stand, "away", 0.0f),
                                            [&](float aside, float ahead, float &y) {
        const S_vector from = at + above, over = x * aside + z * ahead;
        S_vector ground;
        // (Not through a wall.)
        if (g_collisionWorld.RayTest(from, over, &ground, nullptr, STAND_PASSED_TYPES, STAND_PASSED_FLAGS))
            return false;
        if (!g_collisionWorld.RayTest(from + over, S_vector(0.0f, -STAND_ABOVE - STAND_BELOW, 0.0f), &ground, nullptr, STAND_PASSED_TYPES,
                                      STAND_PASSED_FLAGS))
            return false;
        y = ground.y - at.y;
        return y <= rise;
    });
    m_stand->SetPosInline(m_standAt + S_vector(stand.aside, stand.up, stand.ahead));
    m_stand->Update();
    m_floor += stand.up;
    CountBoxed();
}

void C_WeaponBelt::Done()
{
    ShowStore(true);
    for (const S_Store &store : m_store)
        store.frame->SetPosInline(store.at);
    if (m_stand)
        m_stand->SetPosInline(m_standAt);
    for (I3D_frame *round : m_rounds)
        belt_parts::Remove(round);
    m_rounds.clear();
    belt_parts::Remove(m_round);
    belt_parts::Remove(m_holder);
    m_round = m_holder = nullptr;
    m_fixed.Restore();
    m_way.clear();
    m_legs.clear();
    m_store.clear();
    m_model = m_gun = m_box = m_stand = nullptr;
}

void C_WeaponBelt::ShowStore(bool on)
{
    const float sunk = GetSunk();
    for (const S_Store &store : m_store) {
        if (store.frame->IsOn() != on)
            store.frame->SetOn(on);
        if (!on || m_sinks == 0.0f)
            continue;
        store.frame->SetPosInline(store.at - S_vector(0.0f, sunk, 0.0f));
        store.frame->Update();
    }
}

float C_WeaponBelt::GetSunk() const
{
    return m_sinks * std::min(1.0f, m_feed.GetFed() / m_boxed);
}

S_BeltEnds C_WeaponBelt::GetEnds() const
{
    S_BeltEnds ends;
    for (const I3D_frame *way : m_way) {
        ends.way.push_back(way->GetWorldPos() - m_origin);
        ends.aheads.push_back(Axis(way, 2));
    }
    ends.ahead = ends.aheads.back();
    ends.box = m_box != nullptr;
    if (m_box) {
        ends.boxUp = Axis(m_box, 1);
        ends.opening = m_box->GetWorldPos() - m_origin - ends.boxUp * GetSunk();
        ends.boxAhead = Axis(m_box, 2);
    } else {
        ends.opening = ends.boxUp = ends.boxAhead = S_vector(0.0f, 1.0f, 0.0f);
    }
    ends.slack = m_slack;
    ends.fed = m_feed.GetFed();
    ends.rounds = m_capacity;
    return ends;
}

// (Some are on the gun, so they move with it.)
void C_WeaponBelt::PlaceLegs()
{
    std::vector<S_BeltCapsule> capsules;
    for (const S_Leg &leg : m_legs) {
        const S_vector middle = leg.frame->GetWorldPos() - m_origin, half = Axis(leg.frame, 2) * (0.5f * leg.length);
        capsules.push_back({middle - half, middle + half, leg.radius});
    }
    m_chain.SetObstacles(capsules);
    if (m_hasFloor)
        m_chain.SetFloor((S_vector(0.0f, m_floor, 0.0f) * m_model->GetMatrix()).y - m_origin.y);
}

void C_WeaponBelt::Update(int left, bool reloading, int time, float delay)
{
    if (!m_round || m_hidden)
        return;
    if (m_stand && !m_stands)
        Stand();
    m_feed.Update(left, reloading, time, std::min(delay, BELT_STEP_MS));
    const I3D_camera *camera = GetGame()->GetScene()->GetActiveCamera();
    const bool seen = camera && (camera->GetWorldPos() - m_gun->GetWorldPos()).Square() < MAX_DISTANCE * MAX_DISTANCE;
    if (!m_feed.IsThere() || !seen) {
        m_fresh = true;
        if (m_holder->IsOn())
            m_holder->SetOn(false);
        ShowStore(m_feed.IsThere());
        return;
    }
    Follow(time);
    const S_BeltEnds ends = GetEnds();
    PlaceLegs();
    if (m_fresh) {
        m_chain.Reset(ends);
    } else {
        const bool rested = m_chain.IsResting();
        m_chain.Update(ends, static_cast<float>(time) * 0.001f);
        if (rested && m_chain.IsResting() && m_shownFired == m_feed.GetFired())
            return;
    }
    m_fresh = false;
    PlaceRounds();
}

// The chain's space goes along with the model: far from the world's origin a float is too coarse for it, and on a vehicle the belt is
// thrown about by what changes the speed, not by the speed.
void C_WeaponBelt::Follow(int time)
{
    const S_vector moved = m_model->GetWorldPos() - m_origin, still(0.0f, 0.0f, 0.0f);
    m_origin = m_model->GetWorldPos();
    if (m_fresh || time <= 0) {
        m_speed = still;
        return;
    }
    if (moved == still && m_speed == still)
        return;
    const float seconds = static_cast<float>(time) * 0.001f;
    S_vector faster = (moved * (1.0f / seconds) - m_speed) * std::min(1.0f, seconds / SPEED_TIME);
    m_speed += faster;
    if (m_speed.Square() < 1e-4f)
        m_speed = still;
    if (const float push = faster.Magnitude(); push > MAX_PUSH)
        faster = faster * (MAX_PUSH / push);
    if (faster.Square() > 1e-6f)
        m_chain.Push(faster);
}

void C_WeaponBelt::PlaceRounds()
{
    m_chain.GetRounds(m_places, m_feed.GetFired());
    m_shownFired = m_feed.GetFired();
    const std::size_t count = std::min(m_places.size(), MAX_SHOWN);
    while (m_rounds.size() < count) {
        I3D_frame *round = belt_parts::AddCopy(m_round, m_holder);
        if (!round)
            break;
        m_rounds.push_back(round);
    }
    for (std::size_t i = 0; i < m_rounds.size(); ++i) {
        I3D_frame *round = m_rounds[i];
        const bool on = i < count;
        if (round->IsOn() != on)
            round->SetOn(on);
        if (!on)
            continue;
        const S_BeltRound &place = m_places[i];         // (the belt goes along -x in the round's model)
        round->SetWorldPosDir3(place.at + m_origin, place.ahead, place.out.Cross(place.ahead));
    }
    if (!m_holder->IsOn())
        m_holder->SetOn(true);
    m_holder->Update();
    ShowStore(m_chain.IsInBox());
}

void C_WeaponBelt::Show(bool on)
{
    m_hidden = !on;
    m_fresh = true;
    if (!m_round)
        return;
    if (!on) {
        m_holder->SetOn(false);
        ShowStore(false);
    }
}

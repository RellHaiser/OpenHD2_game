// The belts in machine guns' drums (see drum_belt.h).
#include "game/drum_belt.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "game/resource_cache.h"                        // g_modelCache
#include "ls3d/i3d.h"

namespace {

// More than one turn in a drum.
constexpr int MAX_SHOWN = 40;

} // namespace

bool C_DrumBelt::Init(I3D_frame *model, int seat, int barrel, int capacity)
{
    Done();
    char name[32];
    std::snprintf(name, sizeof name, "BELTDRUM%02d_%02d", seat, barrel);
    I3D_frame *place = model->FindChildFrame(name, FRAME_MASK_DUMMY);
    if (!place || capacity < 1)
        return false;
    const std::string file = FrameProperty(place->GetUserProps(), "belt");
    m_pitch = static_cast<float>(std::atof(FrameProperty(place->GetUserProps(), "pitch").c_str()));
    m_way = S_DrumWay();
    for (int i = 1;; ++i) {
        std::snprintf(name, sizeof name, "beltway%d", i);
        const I3D_frame *way = place->FindChildFrame(name, FRAME_MASK_DUMMY);
        if (!way)
            break;
        m_way.points.push_back(way->GetPos());
    }
    const int opening = std::atoi(FrameProperty(place->GetUserProps(), "opening").c_str());
    m_way.opening = static_cast<std::size_t>(std::max(opening - 1, 0));
    if (file.empty() || !(m_pitch > 0.001f) || m_way.points.size() < 2)
        return false;

    auto *parts = static_cast<I3D_model *>(I3DGetDriver()->CreateFrame(FRAME_MODEL));
    if (g_modelCache.OpenInto(parts, file.c_str()) >= 0) {
        if (I3D_frame *round = parts->FindChildFrame("round", FRAME_MASK_VISUAL)) {
            m_holder = I3DGetDriver()->CreateFrame(FRAME_DUMMY);
            m_holder->SetName("beltpart");
            m_holder->LinkTo(place, 0);
            m_holder->SetPosInline(S_vector(0.0f, 0.0f, 0.0f));
            m_holder->SetOn(false);
            // (All of them at once: what the view does with the weapon's frames, such as their light, is then done with them too.)
            const int count = std::min({capacity, MAX_SHOWN, static_cast<int>(m_way.GetLength(m_way.points.size()) / m_pitch) + 2});
            for (int i = 0; i < count; ++i) {
                if (I3D_frame *copy = belt_parts::AddCopy(round, m_holder))
                    m_rounds.push_back(copy);
            }
        }
    }
    parts->Release();                                   // (the copies hold its meshes)
    if (!m_holder)
        return false;
    m_place = place;
    m_capacity = capacity;
    m_feed.Start(capacity);
    m_shownFed = -1.0f;
    m_hidden = false;
    return true;
}

void C_DrumBelt::Done()
{
    for (I3D_frame *round : m_rounds)
        belt_parts::Remove(round);
    m_rounds.clear();
    belt_parts::Remove(m_holder);
    m_holder = m_place = nullptr;
}

void C_DrumBelt::Update(int left, bool there, bool atGun, int time, float delay)
{
    if (!m_place || m_hidden)
        return;
    m_feed.Update(left, !there, time, std::min(delay, BELT_STEP_MS));
    if (!there) {
        if (m_holder->IsOn())
            m_holder->SetOn(false);
        return;
    }
    if (!m_holder->IsOn())
        m_holder->SetOn(true);
    if (m_shownFed != m_feed.GetFed() || m_shownFired != m_feed.GetFired() || m_shownAtGun != atGun)
        PlaceRounds(atGun);
}

void C_DrumBelt::PlaceRounds(bool atGun)
{
    m_shownFed = m_feed.GetFed();
    m_shownFired = m_feed.GetFired();
    m_shownAtGun = atGun;
    m_way.GetRounds(m_places, m_pitch, m_shownFed, m_shownFired, m_capacity, atGun);
    const S_matrix &space = m_place->GetMatrix();
    const auto turned = [&space](const S_vector &v) { return space(0) * v.x + space(1) * v.y + space(2) * v.z; };
    for (std::size_t i = 0; i < m_rounds.size(); ++i) {
        I3D_frame *round = m_rounds[i];
        const bool on = i < m_places.size();
        if (round->IsOn() != on)
            round->SetOn(on);
        if (!on)
            continue;
        const S_BeltRound &place = m_places[i];         // (the belt goes along -x in the round's model)
        round->SetWorldPosDir3(place.at * space, turned(place.ahead), turned(place.out.Cross(place.ahead)));
    }
    m_holder->Update();
}

void C_DrumBelt::Show(bool on)
{
    m_hidden = !on;
    if (m_holder && !on)
        m_holder->SetOn(false);
}

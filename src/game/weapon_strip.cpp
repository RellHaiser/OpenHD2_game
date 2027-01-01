// The strips of mounted guns (see weapon_strip.h).
#include "game/weapon_strip.h"

#include <cstdio>
#include <cstdlib>

#include "game/resource_cache.h"                        // g_modelCache
#include "ls3d/i3d.h"

namespace {

// More would be a belt.
constexpr int MAX_PLACES = 100;

// A copy of `source` on `parent` at `x`, off.
I3D_frame *AddCopy(I3D_frame *source, I3D_frame *parent, float x)
{
    I3D_frame *copy = belt_parts::AddCopy(source, parent);
    if (copy) {
        copy->SetPosInline(S_vector(x, 0.0f, 0.0f));     // (SetPos takes a place in the world)
        copy->Update();
    }
    return copy;
}

} // namespace

bool C_WeaponStrip::Init(I3D_frame *model, int seat, int barrel, int capacity)
{
    Done();
    char name[32];
    std::snprintf(name, sizeof name, "STRIP%02d_%02d", seat, barrel);
    I3D_frame *place = model->FindChildFrame(name, FRAME_MASK_DUMMY);
    if (!place || capacity < 1 || capacity > MAX_PLACES)
        return false;
    const std::string file = FrameProperty(place->GetUserProps(), "strip");
    m_pitch = static_cast<float>(std::atof(FrameProperty(place->GetUserProps(), "pitch").c_str()));
    if (file.empty() || !(m_pitch > 0.0f))
        return false;

    auto *parts = static_cast<I3D_model *>(I3DGetDriver()->CreateFrame(FRAME_MODEL));
    if (g_modelCache.OpenInto(parts, file.c_str()) >= 0) {
        I3D_frame *strip = parts->FindChildFrame("strip", FRAME_MASK_VISUAL);
        I3D_frame *round = parts->FindChildFrame("round", FRAME_MASK_VISUAL);
        I3D_frame *spent = parts->FindChildFrame("case", FRAME_MASK_VISUAL);
        if (strip && round)
            m_strip = AddCopy(strip, place, 0.0f);
        for (int i = 0; m_strip && i < capacity; ++i) {
            const float x = static_cast<float>(-i) * m_pitch;
            m_places.push_back({AddCopy(round, m_strip, x), spent ? AddCopy(spent, m_strip, x) : nullptr});
            if (m_places.back().round)
                m_places.back().round->SetOn(true);
        }
    }
    parts->Release();                                   // (the copies hold its meshes)
    if (!m_strip)
        return false;
    m_fixed.Hide(model, seat, barrel);
    m_feed.Start(capacity);
    m_shownFed = 0.0f;
    m_shownFired = 0;
    m_hidden = false;
    m_strip->SetOn(true);
    return true;
}

void C_WeaponStrip::Done()
{
    for (const S_Place &place : m_places) {
        belt_parts::Remove(place.round);
        belt_parts::Remove(place.spent);
    }
    m_places.clear();
    belt_parts::Remove(m_strip);
    m_strip = nullptr;
    m_fixed.Restore();
}

void C_WeaponStrip::Update(int left, bool reloading, int time, float delay)
{
    if (!m_strip || m_hidden)
        return;
    m_feed.Update(left, reloading, time, std::min(delay, BELT_STEP_MS));
    if (m_strip->IsOn() != m_feed.IsThere())
        m_strip->SetOn(m_feed.IsThere());
    if (!m_feed.IsThere())
        return;
    if (m_shownFired != m_feed.GetFired()) {
        m_shownFired = m_feed.GetFired();
        for (std::size_t i = 0; i < m_places.size(); ++i) {
            const bool fired = m_feed.IsFired(static_cast<int>(i));
            if (m_places[i].round)
                m_places[i].round->SetOn(!fired);
            if (m_places[i].spent)
                m_places[i].spent->SetOn(fired);
        }
    }
    if (m_shownFed != m_feed.GetFed()) {
        m_shownFed = m_feed.GetFed();
        m_strip->SetPosInline(S_vector(m_shownFed * m_pitch, 0.0f, 0.0f));
        m_strip->Update();
    }
}

void C_WeaponStrip::Show(bool on)
{
    m_hidden = !on;
    if (m_strip)
        m_strip->SetOn(on && m_feed.IsThere());
}

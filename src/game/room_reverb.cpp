// Reverb for the rooms a mission sets none for (see game/room_reverb.h).
#include "game/room_reverb.h"

#ifndef HD2_DEDICATED

#include <cstdint>
#include <cstring>
#include <vector>

#include "game/game.h"
#include "game/room_acoustics.h"
#include "ls3d/i3d.h"

namespace room_reverb {

namespace {

// The sector's environment parameters used here (LS3DF's E_I3D_SECTOR_ENV): a float 0 - 1 over the EAX property's
// range, or milliseconds.
enum E_Param {
    PARAM_ROOM_LF = 0,
    PARAM_ROOM_HF = 1,
    PARAM_DECAY_TIME = 2,
    PARAM_DECAY_HF_RATIO = 3,
    PARAM_REFLECTIONS = 4,
    PARAM_REFLECTIONS_DELAY = 5,
    PARAM_REVERB = 6,
    PARAM_REVERB_DELAY = 7,
    PARAM_DIFFUSION = 8,
    PARAM_DECAY_LF_RATIO = 10,
    PARAM_ROOM = 11,        // 0: no reverb (a sector's default)
    PARAM_ECHO_TIME = 12,
    PARAM_ECHO_DEPTH = 13,
    PARAM_MODULATION_TIME = 14,
    PARAM_MODULATION_DEPTH = 15,
    PARAM_ROOM_ROLLOFF = 16,
    PARAM_AIR_ABSORPTION_HF = 17,
    PARAM_HF_REFERENCE = 18,
    PARAM_LF_REFERENCE = 19,
};
constexpr int PARAMS[] = {PARAM_ROOM_HF, PARAM_DECAY_TIME, PARAM_DECAY_HF_RATIO, PARAM_REFLECTIONS, PARAM_REFLECTIONS_DELAY,
                          PARAM_REVERB, PARAM_REVERB_DELAY, PARAM_DECAY_LF_RATIO, PARAM_ROOM, PARAM_ROOM_LF, PARAM_DIFFUSION,
                          PARAM_ECHO_TIME, PARAM_ECHO_DEPTH, PARAM_MODULATION_TIME, PARAM_MODULATION_DEPTH, PARAM_ROOM_ROLLOFF,
                          PARAM_AIR_ABSORPTION_HF, PARAM_HF_REFERENCE, PARAM_LF_REFERENCE};
constexpr int NUM_PARAMS = sizeof(PARAMS) / sizeof(PARAMS[0]);

struct S_Changed {
    I3D_sector *sector;
    uintptr_t before[NUM_PARAMS];
};

bool s_inMission = false;
E_Mode s_mode = MODE_OFF;
std::vector<S_Changed> s_changed;

uintptr_t FloatBits(float value)
{
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    return bits;
}

uintptr_t Level(int millibels, int range) { return FloatBits(static_cast<float>(millibels + 10000) / static_cast<float>(range)); }
uintptr_t Ratio(float ratio) { return FloatBits((ratio - 0.1f) / 1.9f); }
uintptr_t Milliseconds(float seconds) { return static_cast<uintptr_t>(static_cast<int>(seconds * 1000.0f + 0.5f)); }

bool IsWithin(const I3D_bbox &box, const S_vector &pos)
{
    return pos.x >= box.min.x && pos.x <= box.max.x && pos.y >= box.min.y && pos.y <= box.max.y && pos.z >= box.min.z &&
           pos.z <= box.max.z;
}

struct S_Rooms {
    std::vector<I3D_sector *> sectors;
    std::vector<I3D_bbox> boxes;
};

class C_SectorShape : public room_acoustics::C_Shape {
public:
    C_SectorShape(const S_Rooms &rooms, size_t index) : m_rooms(rooms), m_index(index) {}
    bool IsInside(const S_vector &pos) const override { return IsIn(m_index, pos); }
    bool IsIndoors(const S_vector &pos) const override
    {
        if (IsIn(m_index, pos))
            return true;
        for (size_t i = 0; i < m_rooms.sectors.size(); ++i) {
            if (i != m_index && IsIn(i, pos))
                return true;
        }
        return false;
    }

private:
    bool IsIn(size_t i, const S_vector &pos) const { return IsWithin(m_rooms.boxes[i], pos) && m_rooms.sectors[i]->IsInside(pos); }

    const S_Rooms &m_rooms;
    size_t m_index;
};

uint32_t __stdcall AddRoom(I3D_frame *frame, void *context)
{
    S_Rooms &rooms = *static_cast<S_Rooms *>(context);
    rooms.sectors.push_back(static_cast<I3D_sector *>(frame));
    rooms.boxes.push_back(frame->GetBound().bbox);
    return 0;
}

// What is not measured, as a sector has it by default (a mission's own reverb can have an echo).
void SetTheRest(I3D_sector *sector)
{
    sector->SetEnvironmentParam(PARAM_ROOM_LF, FloatBits(1.0f));
    sector->SetEnvironmentParam(PARAM_DIFFUSION, FloatBits(1.0f));
    sector->SetEnvironmentParam(PARAM_ECHO_TIME, 250);
    sector->SetEnvironmentParam(PARAM_ECHO_DEPTH, FloatBits(0.0f));
    sector->SetEnvironmentParam(PARAM_ROOM_ROLLOFF, FloatBits(0.0f));
    sector->SetEnvironmentParam(PARAM_AIR_ABSORPTION_HF, FloatBits(0.949999988f));
    sector->SetEnvironmentParam(PARAM_HF_REFERENCE, FloatBits(0.210526317f));
    sector->SetEnvironmentParam(PARAM_LF_REFERENCE, FloatBits(0.234693885f));
}

void GiveReverb()
{
    C_game *game = GetGame();
    I3D_scene *scene = game ? game->GetScene() : nullptr;
    if (!scene)
        return;
    S_Rooms rooms;      // (without the outdoors, the primary sector)
    scene->GetPrimarySector()->EnumFrames(AddRoom, &rooms, ENUMF_SECTOR, 0);
    for (size_t i = 0; i < rooms.sectors.size(); ++i) {
        I3D_sector *sector = rooms.sectors[i];
        if (s_mode == MODE_MISSING && sector->GetEnvironmentParam(PARAM_ROOM) != 0)
            continue;   // the mission's own
        room_acoustics::S_Room room;
        if (!room_acoustics::Measure(C_SectorShape(rooms, i), rooms.boxes[i].min, rooms.boxes[i].max, room))
            continue;
        const room_acoustics::S_Reverb r = room_acoustics::ReverbOf(room);
        S_Changed changed = {sector, {}};
        for (int k = 0; k < NUM_PARAMS; ++k)
            changed.before[k] = sector->GetEnvironmentParam(PARAMS[k]);
        s_changed.push_back(changed);
        SetTheRest(sector);
        sector->SetEnvironmentParam(PARAM_ROOM_HF, Level(r.roomHF, 10000));
        sector->SetEnvironmentParam(PARAM_DECAY_TIME, Milliseconds(r.decayTime));
        sector->SetEnvironmentParam(PARAM_DECAY_HF_RATIO, Ratio(r.decayHFRatio));
        sector->SetEnvironmentParam(PARAM_DECAY_LF_RATIO, Ratio(r.decayLFRatio));
        sector->SetEnvironmentParam(PARAM_REFLECTIONS, Level(r.reflections, 11000));
        sector->SetEnvironmentParam(PARAM_REFLECTIONS_DELAY, Milliseconds(r.reflectionsDelay));
        sector->SetEnvironmentParam(PARAM_REVERB, Level(r.reverb, 12000));
        sector->SetEnvironmentParam(PARAM_REVERB_DELAY, Milliseconds(r.reverbDelay));
        sector->SetEnvironmentParam(PARAM_MODULATION_TIME, Milliseconds(r.modulationTime));
        sector->SetEnvironmentParam(PARAM_MODULATION_DEPTH, FloatBits(r.modulationDepth));
        sector->SetEnvironmentParam(PARAM_ROOM, Level(r.room, 10000));
    }
}

}  // namespace

void Start(E_Mode mode)
{
    s_changed.clear();      // (another scene's, if its mission did not Stop)
    s_mode = MODE_OFF;
    s_inMission = true;
    Set(mode);
}

void Set(E_Mode mode)
{
    if (!s_inMission || mode == s_mode)
        return;
    s_mode = mode;
    for (const S_Changed &changed : s_changed) {
        for (int k = 0; k < NUM_PARAMS; ++k)
            changed.sector->SetEnvironmentParam(PARAMS[k], changed.before[k]);
    }
    s_changed.clear();
    if (mode != MODE_OFF)
        GiveReverb();
}

void Stop()
{
    Set(MODE_OFF);
    s_inMission = false;
}

}  // namespace room_reverb

#else

namespace room_reverb {

void Start(E_Mode) {}   // (no sounds on the server)
void Set(E_Mode) {}
void Stop() {}

}  // namespace room_reverb

#endif

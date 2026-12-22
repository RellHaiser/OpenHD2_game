// Sounds behind walls (see i3d/muffling.h).
#include "i3d/muffling.h"

#include <chrono>

#include "audio/audio.h"
#include "i3d/camera.h"
#include "i3d/driver.h"
#include "i3d/scene.h"
#include "i3d/sector.h"
#include "i3d/sound.h"
#include "isnd/isnd.h"
#include "platform/platform.h"

namespace ls3d::i3d {

namespace {

constexpr uint32_t LAP_TIME = 100;                                  // ms between two questions about a sound
constexpr std::chrono::microseconds FRAME_TIME(300);                // the most a frame's questions may take
constexpr float NEAR_DISTANCE = 1.5f;                               // m: nothing stands between (the player's own sounds)

T_SoundBlocking g_blocking;
int g_next;                                                         // the lap's next sound frame
uint32_t g_lapStart;

// The camera that hears the sound: its own scene's. (Not the renderer's: the interface is a scene too, with a camera of
// its own, and is rendered in the same frame.)
I3D_camera *Listener(const I3D_sound &s)
{
    for (const I3D_frame *f = s.parent; f; f = f->parent) {
        if (f->type == FRAME_SECTOR && static_cast<const I3D_sector *>(f)->scene)
            return static_cast<const I3D_sector *>(f)->scene->activeCamera;
    }
    return nullptr;
}

// How muffled the sound is where it and the listener are now.
float Muffling(const I3D_sound &s)
{
    if (s.soundType == I3DSOUND_AMBIENT || s.soundType == I3DSOUND_NONE)
        return 0.0f;
    I3D_camera *camera = Listener(s);
    if (!camera)
        return 0.0f;
    const S_vector &listener = camera->GetMatrix()(3);
    const S_vector &source = const_cast<I3D_sound &>(s).GetMatrix()(3);
    const float x = listener.x - source.x, y = listener.y - source.y, z = listener.z - source.z;
    if (x * x + y * y + z * z < NEAR_DISTANCE * NEAR_DISTANCE)
        return 0.0f;
    const float from[3] = {listener.x, listener.y, listener.z}, to[3] = {source.x, source.y, source.z};
    return g_blocking(from, to);
}

}  // namespace

void MuffleStartingSound(const I3D_sound &s)
{
    if (g_blocking && s.sound && s.sound->buffer)
        audio::g_pAudio->SetMuffling(s.sound->buffer, Muffling(s), true);
}

void UpdateMuffling()
{
    if (!g_blocking)
        return;
    const uint32_t now = platform::Milliseconds();
    if (g_next == 0) {
        if (now - g_lapStart < LAP_TIME)
            return;
        g_lapStart = now;
    }
    const auto end = std::chrono::steady_clock::now() + FRAME_TIME;
    const auto &frames = g_driver->soundFrames;
    while (g_next < frames.Size()) {
        const I3D_sound &s = *static_cast<const I3D_sound *>(frames[g_next++]);
        // (Out of range or not started: MuffleStartingSound asks when it starts.)
        if (s.state != SNDST_PLAYING || (s.soundFlags & SNDF_PLAY) || !s.sound || !s.sound->buffer)
            continue;
        audio::g_pAudio->SetMuffling(s.sound->buffer, Muffling(s), false);
        if (std::chrono::steady_clock::now() >= end)
            break;
    }
    if (g_next >= frames.Size())
        g_next = 0;
}

}  // namespace ls3d::i3d

extern "C" LS3D_EXPORT int LS3DF_SetSoundBlocking(ls3d::i3d::T_SoundBlocking blocking)
{
    using namespace ls3d;
    using namespace ls3d::i3d;
    if (!audio::g_pAudio || !audio::g_pAudio->CanMuffle())
        blocking = nullptr;
    const bool stop = g_blocking && !blocking;
    g_blocking = blocking;
    g_next = 0;
    if (stop && g_driver) {
        for (int i = g_driver->soundFrames.Size(); i != 0; --i) {
            const I3D_sound *s = static_cast<const I3D_sound *>(g_driver->soundFrames[i - 1]);
            if (s->sound && s->sound->buffer)
                audio::g_pAudio->SetMuffling(s->sound->buffer, 0.0f, s->state != SNDST_PLAYING);
        }
    }
    return blocking != nullptr;
}

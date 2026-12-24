// The sound device's choice of backend (audio/audio.h).
#include "audio/audio.h"

#include "audio/backends.h"
#include "core/enhance.h"

namespace ls3d::audio {

#if LS3D_PORTABLE
// (Only the portable backends, off Windows and in a 64-bit build: no DirectSound; OpenAL Soft always, null when it cannot be loaded.)
Device *g_pAudio = nullptr;

void ChooseDevice()
{
    // (Decided on the first call: on macOS that is IGraph::Init's, before the sound driver's.)
    static bool chosen;
    if (chosen)
        return;
    chosen = true;
    g_pAudio = OpenALDevice();
    EnhancementLog(g_pAudio ? "sound through OpenAL Soft" : "OpenAL Soft not found: no sound");
}
#else
void ChooseDevice()
{
    Device *device = DirectSoundDevice();
    if (Enhancements().openal) {
        if (Device *openal = OpenALDevice()) {
            device = openal;
            EnhancementLog("LS3DF.ini OpenAL: sound through OpenAL Soft");
        } else {
            EnhancementLog("LS3DF.ini OpenAL: soft_oal.dll / OpenAL32.dll not found, sound through DirectSound");
        }
    }
    g_pAudio = device;
}
#endif

}  // namespace ls3d::audio

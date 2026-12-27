// Sounds for the suites here: frames of the fake driver with a sound's slots, that log what is played. Include after
// two_machines.inc, inside no namespace; call InstallFakeSounds() after InstallTwoMachines().
namespace {

struct S_FakeSound {
    std::string file;
    bool playing = false;
    int plays = 0;
    float volume = 1.0f;
};
std::map<const void *, S_FakeSound> g_sounds;
struct S_Played {
    const S_Machine *machine;
    std::string file;
};
std::vector<S_Played> g_played;                         // each Play() of a sound that is on or switched on after it
void *g_soundVt[64];
void *g_soundDriverVt[8];
void *g_soundDriver = g_soundDriverVt;

int Played(const S_Machine &machine, const char *file)
{
    int count = 0;
    for (const S_Played &played : g_played)
        count += played.machine == &machine && played.file == file;
    return count;
}

I3D_frame *__stdcall F_CreateFrameOrSound(void *driver, int type)
{
    I3D_frame *frame = F_CreateFrame(driver, type);
    if (type == FRAME_SOUND) {
        *reinterpret_cast<void ***>(frame) = g_soundVt;
        g_sounds[frame] = S_FakeSound();
    }
    return frame;
}
bool __stdcall F_SoundIsPlaying(I3D_frame *self, int) { return g_sounds[self].playing; }
void __stdcall F_SoundInt(I3D_frame *, int) {}
void __stdcall F_SoundFloat(I3D_frame *, float) {}
void __stdcall F_SoundRange(I3D_frame *, float, float, float, float) {}
void __stdcall F_SoundVolume(I3D_frame *self, float volume)
{
    g_sounds[self].volume = volume;
    self->Field<float>(LS3D_OFFSET(0x16C, 0x1B0)) = volume;
}
void __stdcall F_SoundPlay(I3D_frame *self, int)
{
    S_FakeSound &sound = g_sounds[self];
    sound.playing = true;
    ++sound.plays;
    g_played.push_back({g_machine, sound.file});
}
void __stdcall F_SoundVelocity(I3D_frame *, const S_vector &) {}
bool __stdcall F_SoundIsInitialized(void *) { return true; }

void InstallFakeSounds()
{
    std::memcpy(g_soundVt, g_frameVt, sizeof g_soundVt);
    const auto slot = [](int offset, void *f) { g_soundVt[I3D_SLOT_INDEX(offset, 0x5C)] = f; };
    slot(0x78, reinterpret_cast<void *>(F_SoundIsPlaying));
    slot(0x7C, reinterpret_cast<void *>(F_SoundInt));   // SetSoundType
    slot(0x80, reinterpret_cast<void *>(F_SoundRange));
    slot(0x8C, reinterpret_cast<void *>(F_SoundVolume));
    slot(0x90, reinterpret_cast<void *>(F_SoundInt));   // SetLoop
    slot(0x94, reinterpret_cast<void *>(F_SoundPlay));
    slot(0x98, reinterpret_cast<void *>(F_SoundFloat)); // SetFrequency
    slot(0xB0, reinterpret_cast<void *>(F_SoundVelocity));
    g_driverVt[0x54 / 4] = reinterpret_cast<void *>(F_CreateFrameOrSound);
    g_soundDriverVt[0x0C / 4] = reinterpret_cast<void *>(F_SoundIsInitialized);
}

}  // namespace

extern "C" ISND_driver *ISndGetDriver() { return reinterpret_cast<ISND_driver *>(&g_soundDriver); }
template <> HRESULT C_ResourceCache<I3D_sound>::OpenInto(I3D_sound *sound, const char *file, uint32_t, void *, void *, int)
{
    g_sounds[sound].file = file;
    return I3D_OK;
}

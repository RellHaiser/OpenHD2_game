// Unit test of when the engine asks how muffled a sound is (src/i3d/muffling.cpp): which sounds, how often, in how
// much time a frame, and what turning it on and off does. The sound device, the frames and the clock are the test's;
// what the device does with the answer is test_audio_openal's.
//
// Usage: test_muffling.exe
//
// test-sources: src/i3d/muffling.cpp
#include <windows.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include <vector>

#include "../src/audio/audio.h"
#include "../src/i3d/camera.h"
#include "../src/i3d/driver.h"
#include "../src/i3d/muffling.h"
#include "../src/i3d/render_state.h"
#include "../src/i3d/scene.h"
#include "../src/i3d/sector.h"
#include "../src/i3d/sound.h"
#include "../src/isnd/isnd.h"

using namespace ls3d;
using namespace ls3d::audio;

namespace {

int g_checks, g_failures;

void Check(bool ok, const char *what)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

// A device that keeps what SetMuffling is given; nothing else may be called.
struct S_call {
    int count = 0;
    float amount = -1.0f;
    bool atOnce = false;
};
std::map<Buffer *, S_call> g_calls;

template <class T = HRESULT> T NotExpected()
{
    std::printf("FAILED: an unexpected call of the sound device\n");
    std::exit(1);
}

class FakeDevice : public Device {
public:
    bool muffles = true;

    bool CanMuffle() const override { return muffles; }
    void SetMuffling(Buffer *buffer, float amount, bool atOnce) override
    {
        S_call &c = g_calls[buffer];
        ++c.count;
        c.amount = amount;
        c.atOnce = atOnce;
    }

    HRESULT Enumerate(LPDSENUMCALLBACKA, void *) override { return NotExpected(); }
    HRESULT CreateInstance(REFCLSID, System **) override { return NotExpected(); }
    HRESULT Initialize(System *, const GUID *) override { return NotExpected(); }
    HRESULT Create(const GUID *, System **) override { return NotExpected(); }
    ULONG Release(System *) override { return NotExpected<ULONG>(); }
    HRESULT GetCaps(System *, DSCAPS *) override { return NotExpected(); }
    HRESULT SetCooperativeLevel(System *, HWND, DWORD) override { return NotExpected(); }
    HRESULT SetSpeakerConfig(System *, DWORD) override { return NotExpected(); }
    HRESULT CreateSoundBuffer(System *, const DSBUFFERDESC *, Buffer **) override { return NotExpected(); }
    HRESULT DuplicateSoundBuffer(System *, Buffer *, Buffer **) override { return NotExpected(); }
    void *Native(System *) override { return NotExpected<void *>(); }
    HRESULT Query(Buffer *, Buffer **) override { return NotExpected(); }
    HRESULT Query(Buffer *, Buffer3D **) override { return NotExpected(); }
    HRESULT Query(Buffer *, Listener **) override { return NotExpected(); }
    HRESULT Query(Buffer *, Notify **) override { return NotExpected(); }
    ULONG Release(Buffer *) override { return NotExpected<ULONG>(); }
    HRESULT SetFormat(Buffer *, const WAVEFORMATEX *) override { return NotExpected(); }
    HRESULT Lock(Buffer *, DWORD, DWORD, void **, DWORD *, void **, DWORD *, DWORD) override { return NotExpected(); }
    HRESULT Unlock(Buffer *, void *, DWORD, void *, DWORD) override { return NotExpected(); }
    HRESULT Play(Buffer *, DWORD, DWORD, DWORD) override { return NotExpected(); }
    HRESULT Stop(Buffer *) override { return NotExpected(); }
    HRESULT GetStatus(Buffer *, DWORD *) override { return NotExpected(); }
    HRESULT GetCurrentPosition(Buffer *, DWORD *, DWORD *) override { return NotExpected(); }
    HRESULT SetCurrentPosition(Buffer *, DWORD) override { return NotExpected(); }
    HRESULT SetVolume(Buffer *, LONG) override { return NotExpected(); }
    HRESULT SetPan(Buffer *, LONG) override { return NotExpected(); }
    HRESULT SetFrequency(Buffer *, DWORD) override { return NotExpected(); }
    HRESULT Query(Buffer3D *, PropertySet **) override { return NotExpected(); }
    ULONG Release(Buffer3D *) override { return NotExpected<ULONG>(); }
    HRESULT SetMode(Buffer3D *, DWORD, DWORD) override { return NotExpected(); }
    HRESULT SetPosition(Buffer3D *, float, float, float, DWORD) override { return NotExpected(); }
    HRESULT SetVelocity(Buffer3D *, float, float, float, DWORD) override { return NotExpected(); }
    HRESULT SetConeOrientation(Buffer3D *, float, float, float, DWORD) override { return NotExpected(); }
    HRESULT SetConeAngles(Buffer3D *, DWORD, DWORD, DWORD) override { return NotExpected(); }
    HRESULT SetConeOutsideVolume(Buffer3D *, LONG, DWORD) override { return NotExpected(); }
    HRESULT SetMinDistance(Buffer3D *, float, DWORD) override { return NotExpected(); }
    HRESULT SetMaxDistance(Buffer3D *, float, DWORD) override { return NotExpected(); }
    ULONG Release(Listener *) override { return NotExpected<ULONG>(); }
    HRESULT GetAllParameters(Listener *, DS3DLISTENER *) override { return NotExpected(); }
    HRESULT SetAllParameters(Listener *, const DS3DLISTENER *, DWORD) override { return NotExpected(); }
    HRESULT CommitDeferredSettings(Listener *) override { return NotExpected(); }
    ULONG Release(PropertySet *) override { return NotExpected<ULONG>(); }
    HRESULT QuerySupport(PropertySet *, REFGUID, ULONG, ULONG *) override { return NotExpected(); }
    HRESULT Set(PropertySet *, REFGUID, ULONG, void *, ULONG, void *, ULONG) override { return NotExpected(); }
    HRESULT Get(PropertySet *, REFGUID, ULONG, void *, ULONG, void *, ULONG, ULONG *) override { return NotExpected(); }
    ULONG Release(Notify *) override { return NotExpected<ULONG>(); }
    HRESULT SetNotificationPositions(Notify *, DWORD, const DSBPOSITIONNOTIFY *) override { return NotExpected(); }
};
FakeDevice g_device;
uint32_t g_clock = 5000;

// Zeroed storage for an engine object, whose constructor needs the rest of the engine; never freed.
template <class T> T *Raw()
{
    void *p = ::operator new(sizeof(T));
    std::memset(p, 0, sizeof(T));
    return static_cast<T *>(p);
}

void Place(I3D_frame *f, float x, float y, float z)
{
    f->frameFlags |= FRMFLAGS_WMATRIX_VALID;
    f->worldMatrix(3) = S_vector(x, y, z);
}

// A scene with a camera, and its primary sector.
I3D_sector *NewScene(float cameraX)
{
    I3D_scene *scene = Raw<I3D_scene>();
    scene->activeCamera = Raw<I3D_camera>();
    Place(scene->activeCamera, cameraX, 0.0f, 0.0f);
    I3D_sector *sector = Raw<I3D_sector>();
    sector->type = FRAME_SECTOR;
    sector->scene = scene;
    return sector;
}
I3D_sector *g_world;

I3D_sound *NewSound(float x, uint8_t state = SNDST_PLAYING, int type = I3DSOUND_POINT)
{
    static uintptr_t s_buffer = 0x1000;
    I3D_sound *s = Raw<I3D_sound>();
    Place(s, x, 0.0f, 0.0f);
    s->parent = g_world;
    s->state = state;
    s->soundType = type;
    s->sound = Raw<ISND_3Dsound>();
    s->sound->buffer = reinterpret_cast<Buffer *>(s_buffer += 0x10);
    i3d::g_driver->soundFrames.PushBack(s);
    return s;
}

const S_call &Of(const I3D_sound *s) { return g_calls[s->sound->buffer]; }

// The game's function: x / 100, in the time the test wants.
int g_asked;
std::chrono::microseconds g_takes(0);
float Blocking(const float *listener, const float *source)
{
    ++g_asked;
    const auto end = std::chrono::steady_clock::now() + g_takes;
    while (std::chrono::steady_clock::now() < end) {
    }
    return (source[0] - listener[0]) / 100.0f;
}

void Clear()
{
    g_calls.clear();
    g_asked = 0;
}

// A lap's worth of frames.
void Lap()
{
    g_clock += 100;
    i3d::UpdateMuffling();
}

void Test()
{
    I3D_sound *playing = NewSound(50.0f), *closeBy = NewSound(1.0f), *stopped = NewSound(40.0f, SNDST_STOPPED);
    I3D_sound *ambient = NewSound(60.0f, SNDST_PLAYING, I3DSOUND_AMBIENT);
    I3D_sound *starting = NewSound(70.0f);
    starting->soundFlags |= SNDF_PLAY;
    I3D_sound *empty = NewSound(80.0f);
    empty->sound->buffer = nullptr;
    I3D_sound *silent = NewSound(80.0f);
    silent->sound = nullptr;

    // Off: nothing is asked, and the device is not touched.
    Lap();
    i3d::MuffleStartingSound(*playing);
    Check(g_asked == 0 && g_calls.empty(), "off: nothing happens");

    // A device that cannot.
    g_device.muffles = false;
    Check(LS3DF_SetSoundBlocking(Blocking) == 0, "a device that cannot muffle: refused");
    Lap();
    Check(g_asked == 0 && g_calls.empty(), "a device that cannot muffle: nothing happens");
    g_device.muffles = true;

    Check(LS3DF_SetSoundBlocking(Blocking) == 1, "on");
    Check(g_calls.empty(), "on: nothing until the next frame");

    // A sound that starts.
    i3d::MuffleStartingSound(*starting);
    Check(Of(starting).amount == 0.7f && Of(starting).atOnce, "a starting sound: at once");
    i3d::MuffleStartingSound(*empty);
    i3d::MuffleStartingSound(*silent);
    Check(g_asked == 1, "a sound without a buffer: not asked");

    // The sounds that play.
    Clear();
    Lap();
    Check(Of(playing).count == 1 && Of(playing).amount == 0.5f && !Of(playing).atOnce, "a playing sound: gradually");
    Check(Of(closeBy).count == 1 && Of(closeBy).amount == 0.0f, "a sound beside the listener: clear");
    Check(Of(ambient).count == 1 && Of(ambient).amount == 0.0f, "a sound without a place: clear");
    Check(Of(stopped).count == 0 && Of(starting).count == 0, "a stopped sound and one about to start: left alone");
    Check(g_asked == 1, "only the playing one is asked about");

    // The listener moves; not asked again before 100 ms are over.
    I3D_camera *camera = g_world->scene->activeCamera;
    Place(camera, 25.0f, 0.0f, 0.0f);
    Clear();
    g_clock += 99;
    i3d::UpdateMuffling();
    Check(g_asked == 0, "99 ms later: not yet");
    g_clock += 1;
    i3d::UpdateMuffling();
    Check(Of(playing).amount == 0.25f, "100 ms later: from the listener's new place");
    Place(camera, 0.0f, 0.0f, 0.0f);

    // Another scene's camera (the interface's) hears its own sounds only.
    I3D_sector *const interfaceSector = NewScene(-30.0f);
    I3D_sound *inInterface = NewSound(0.0f), *carried = NewSound(40.0f), *loose = NewSound(40.0f);
    inInterface->parent = interfaceSector;
    I3D_frame *model = Raw<I3D_sound>();        // (any frame between the sound and its sector)
    model->type = FRAME_MODEL;
    model->parent = g_world;
    carried->parent = model;
    loose->parent = nullptr;
    i3d::g_renderCamera = interfaceSector->scene->activeCamera;
    Clear();
    Lap();
    Check(Of(playing).amount == 0.5f && Of(carried).amount == 0.4f, "the interface is rendered: the world's sounds from the world's camera");
    Check(Of(inInterface).amount == 0.3f, "the interface's sound: from the interface's camera");
    Check(Of(loose).amount == 0.0f, "a sound in no scene: clear");
    i3d::MuffleStartingSound(*carried);
    Check(Of(carried).amount == 0.4f && Of(carried).atOnce, "a sound that starts meanwhile: from the world's camera");
    i3d::g_renderCamera = nullptr;
    for (int i = 0; i < 3; ++i)
        i3d::g_driver->soundFrames.PopBack();

    // No camera yet.
    g_world->scene->activeCamera = nullptr;
    Clear();
    Lap();
    Check(g_asked == 0 && Of(playing).amount == 0.0f, "no camera: clear");
    g_world->scene->activeCamera = camera;

    // More than a frame's time: the rest in the next frames, each once a lap.
    std::vector<I3D_sound *> many;
    for (int i = 0; i < 20; ++i)
        many.push_back(NewSound(30.0f));
    g_takes = std::chrono::microseconds(100);
    Clear();
    g_clock += 100;
    int frames = 0, most = 0;
    while (g_asked < 21 && frames < 100) {
        const int before = g_asked;
        i3d::UpdateMuffling();
        if (g_asked - before > most)
            most = g_asked - before;
        ++frames;
    }
    bool once = true;
    for (const I3D_sound *s : many)
        once = once && Of(s).count == 1;
    Check(once && Of(playing).count == 1, "a slow lap: every sound once");
    Check(most <= 4 && frames >= 6, "a slow lap: 300 us a frame");
    i3d::UpdateMuffling();
    Check(g_asked == 21, "a slow lap: the next one waits too");
    g_takes = std::chrono::microseconds(0);

    // Sounds that go in the middle of a lap.
    g_takes = std::chrono::microseconds(400);
    Lap();
    i3d::UpdateMuffling();
    while (i3d::g_driver->soundFrames.Size() > 1)
        i3d::g_driver->soundFrames.PopBack();
    i3d::UpdateMuffling();
    g_takes = std::chrono::microseconds(0);
    Clear();
    Lap();
    Check(Of(playing).count == 1, "fewer sounds in the middle of a lap");

    // Off again: every sound clear, a playing one gradually.
    i3d::g_driver->soundFrames.PushBack(stopped);
    i3d::g_driver->soundFrames.PushBack(silent);
    Clear();
    Check(LS3DF_SetSoundBlocking(nullptr) == 0, "off again");
    Check(Of(playing).count == 1 && Of(playing).amount == 0.0f && !Of(playing).atOnce, "off again: a playing sound clears");
    Check(Of(stopped).count == 1 && Of(stopped).amount == 0.0f && Of(stopped).atOnce, "off again: a stopped one at once");
    Clear();
    Lap();
    LS3DF_SetSoundBlocking(nullptr);
    Check(g_asked == 0 && g_calls.empty(), "off again: nothing happens after it");

    // Before the engine has a device or a driver, and after.
    g_pAudio = nullptr;
    Check(LS3DF_SetSoundBlocking(Blocking) == 0, "no device: refused");
    g_pAudio = &g_device;
    LS3DF_SetSoundBlocking(Blocking);
    i3d::g_driver = nullptr;
    Check(LS3DF_SetSoundBlocking(nullptr) == 0, "no driver: off");
}

}  // namespace

// The engine's, for src/i3d/muffling.cpp.
namespace ls3d::audio {
Device *g_pAudio = &g_device;
}
namespace ls3d::i3d {
I3D_driver *g_driver;
I3D_camera *g_renderCamera;
}
namespace ls3d::platform {
uint32_t Milliseconds() { return g_clock; }
}
void I3D_frame::UpdateWMatrixProc() {}

int main()
{
    i3d::g_driver = Raw<I3D_driver>();
    new (&i3d::g_driver->soundFrames) C_vector<I3D_frame *>();
    g_world = NewScene(0.0f);
    Test();
    std::printf("test_muffling: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures != 0;
}

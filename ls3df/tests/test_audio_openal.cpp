// Test of the sound device's OpenAL Soft backend (src/audio/openal): the original only ever used
// DirectSound, so there is nothing to compare it with. Instead the backend renders through OpenAL
// Soft's loopback device (stereo float, 44.1 kHz, no limiter, HRTF only in its test), and its output and state
// are checked against what DirectSound 8 does with the same calls:
// - volume and pan in hundredths of a decibel, 8- and 16-bit, mono and stereo;
// - the play cursor (bytes the mixer took), position notifications as IShow's Ogg stream sets
//   them (every event set once a lap, in order, when the cursor passes it), locks across the
//   buffer's end, a one-shot buffer's end (stopped, cursor 0, the stop notification), Stop keeping
//   the cursor, SetCurrentPosition while playing, the frequency, duplicates sharing the bytes;
// - 3D: distance (inverse, clamped by the minimum and maximum distances, the listener's rolloff),
//   left / right (DirectSound's left-handed axes), 3D processing turned off, the cone;
// - HRTF: on with the headphones' speaker configuration, off with the speakers'; a sound without 3D
//   processing passes it unchanged;
// - muffling: a buffer never muffled is unchanged, a muffled one loses its high frequencies and half its
//   level, from its first sample or gradually, 2D and 3D, at any frequency, with EAX in use or not;
// - EAX 3 listener properties through OpenAL Soft's emulation, and its reverb tail: on 3D buffers
//   only, and still there after HRTF was turned on and off.
//
// Usage: test_audio_openal.exe (soft_oal.dll next to it: the build copies it)
//
// test-sources: src/audio/openal/audio_openal.cpp src/platform/*.cpp src/platform/win32/*.cpp src/platform/std/*.cpp src/platform/sdl3/*.cpp
// test-sources: src/core/enhance.cpp src/core/debug.cpp
#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../src/audio/backends.h"
#include "../src/audio/openal/openal_device.h"
#include "../src/isnd/eax.h"
#include "../src/platform/platform.h"

using namespace ls3d::audio;

namespace {

// The notifications' events: Windows' in the 32-bit build (the reference, whose DirectSound sets
// them), the platform's in the portable ones (platform/std), which is what the backend sets there.
#if LS3D_PORTABLE
HANDLE NewNotifyEvent() { return ls3d::platform::NativeEvent(ls3d::platform::NewEvent()); }
// (Waits 10 ms for it: not set, if it has not come by then.)
bool NotifyEventSet(HANDLE e) { return ls3d::platform::WaitEvent(ls3d::platform::EventFromNative(e)); }
void DeleteNotifyEvent(HANDLE e) { ls3d::platform::DeleteEvent(ls3d::platform::EventFromNative(e)); }
#else
HANDLE NewNotifyEvent() { return CreateEventA(nullptr, FALSE, FALSE, nullptr); }
bool NotifyEventSet(HANDLE e) { return WaitForSingleObject(e, 0) == WAIT_OBJECT_0; }
void DeleteNotifyEvent(HANDLE e) { CloseHandle(e); }
#endif

const int kRate = 44100;
Device *dev;
int g_checks, g_failures;

void Check(bool ok, const char *fmt, ...)
{
    ++g_checks;
    if (ok)
        return;
    ++g_failures;
    char text[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    std::printf("FAIL: %s\n", text);
}

bool Near(double a, double b, double tolerance) { return std::fabs(a - b) <= tolerance; }

std::vector<float> Render(int frames)
{
    std::vector<float> out(static_cast<size_t>(frames) * 2);
    openal::RenderLoopback(out.data(), frames);
    return out;
}

// Mean of the left and right channels and of their power over the last `frames` frames.
struct S_level {
    double left, right, power;
};
S_level Level(const std::vector<float> &v, int frames)
{
    S_level l = {};
    const size_t n = v.size() / 2;
    for (size_t i = n - static_cast<size_t>(frames); i < n; ++i) {
        l.left += v[2 * i];
        l.right += v[2 * i + 1];
        l.power += double(v[2 * i]) * v[2 * i] + double(v[2 * i + 1]) * v[2 * i + 1];
    }
    l.left /= frames;
    l.right /= frames;
    l.power /= frames;
    return l;
}

WAVEFORMATEX Format(int channels, int bits, int rate = kRate)
{
    WAVEFORMATEX f = {};
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = static_cast<WORD>(channels);
    f.wBitsPerSample = static_cast<WORD>(bits);
    f.nSamplesPerSec = static_cast<DWORD>(rate);
    f.nBlockAlign = static_cast<WORD>(channels * bits / 8);
    f.nAvgBytesPerSec = f.nBlockAlign * f.nSamplesPerSec;
    return f;
}

Buffer *NewBuffer(System *system, DWORD flags, int channels, int bits, DWORD bytes)
{
    WAVEFORMATEX f = Format(channels, bits);
    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof desc;
    desc.dwFlags = flags;
    desc.dwBufferBytes = bytes;
    desc.lpwfxFormat = &f;
    Buffer *b = nullptr;
    const HRESULT hr = dev->CreateSoundBuffer(system, &desc, &b);
    Check(hr == DS_OK && b, "CreateSoundBuffer(%08lx, %d ch, %d bits, %lu bytes): %08lx", flags, channels, bits, bytes,
          hr);
    return b;
}

// The formats DirectSound takes besides 8 and 16 bits (mods ship 24-bit sounds): each stereo
// buffer holds left 0.5 and right -0.25, and must play them.
void TestFormats(System *system)
{
    struct S_case {
        const char *name;
        WORD tag;           // WAVE_FORMAT_PCM / _IEEE_FLOAT / EXTENSIBLE (0xfffe, sub-format below)
        WORD subFormat;
        int bits;
    } cases[] = {
        {"24-bit PCM", WAVE_FORMAT_PCM, 0, 24},
        {"32-bit PCM", WAVE_FORMAT_PCM, 0, 32},
        {"32-bit float", WAVE_FORMAT_IEEE_FLOAT, 0, 32},
        {"extensible 24-bit PCM", 0xfffe, WAVE_FORMAT_PCM, 24},
        {"extensible float", 0xfffe, WAVE_FORMAT_IEEE_FLOAT, 32},
    };
    for (const S_case &c : cases) {
        // WAVEFORMATEXTENSIBLE: the WAVEFORMATEX, wValidBitsPerSample, dwChannelMask, SubFormat
        // (KSDATAFORMAT_SUBTYPE_*: the format tag, then a fixed tail).
        alignas(4) uint8_t format[40] = {};
        WAVEFORMATEX f = Format(2, c.bits);
        f.wFormatTag = c.tag;
        if (c.tag == 0xfffe) {
            f.cbSize = 22;
            const WORD valid = static_cast<WORD>(c.bits);
            const DWORD mask = 3;
            const uint8_t tail[14] = {0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71};
            std::memcpy(format + 18, &valid, 2);
            std::memcpy(format + 20, &mask, 4);
            std::memcpy(format + 24, &c.subFormat, 2);
            std::memcpy(format + 26, tail, sizeof tail);
        }
        std::memcpy(format, &f, sizeof f);
        DSBUFFERDESC desc = {};
        desc.dwSize = sizeof desc;
        desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;
        desc.dwBufferBytes = 4410u * f.nBlockAlign;
        desc.lpwfxFormat = reinterpret_cast<WAVEFORMATEX *>(format);
        Buffer *b = nullptr;
        const HRESULT hr = dev->CreateSoundBuffer(system, &desc, &b);
        Check(hr == DS_OK && b, "%s: CreateSoundBuffer %08lx", c.name, hr);
        if (!b)
            continue;
        void *p1 = nullptr;
        DWORD s1 = 0;
        dev->Lock(b, 0, 0, &p1, &s1, nullptr, nullptr, DSBLOCK_ENTIREBUFFER);
        auto *p = static_cast<uint8_t *>(p1);
        const int bytes = c.bits / 8;
        const bool isFloat = c.tag == WAVE_FORMAT_IEEE_FLOAT || c.subFormat == WAVE_FORMAT_IEEE_FLOAT;
        for (DWORD i = 0; i + 2 * bytes <= s1; i += 2 * bytes) {
            for (int ch = 0; ch < 2; ++ch) {
                const double v = ch == 0 ? 0.5 : -0.25;
                uint8_t *s = p + i + ch * bytes;
                if (isFloat) {
                    const float x = static_cast<float>(v);
                    std::memcpy(s, &x, 4);
                } else {
                    const int32_t x = static_cast<int32_t>(v * 2147483648.0);  // (the top `bits` bits)
                    for (int k = 0; k < bytes; ++k)
                        s[k] = static_cast<uint8_t>(static_cast<uint32_t>(x) >> (8 * (4 - bytes + k)));
                }
            }
        }
        dev->Unlock(b, p1, s1, nullptr, 0);
        dev->Play(b, 0, 0, DSBPLAY_LOOPING);
        const S_level l = Level(Render(8192), 2048);
        Check(Near(l.left, 0.5, 1e-4) && Near(l.right, -0.25, 1e-4), "%s plays: %.5f %.5f", c.name, l.left, l.right);
        dev->Stop(b);
        dev->Release(b);
    }

    // A mod's sound: 24-bit mono 3D at 44,092 Hz.
    WAVEFORMATEX mono = Format(1, 24, 44092);
    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY;
    desc.dwBufferBytes = 44092 * 3;
    desc.lpwfxFormat = &mono;
    Buffer *b3 = nullptr;
    Check(dev->CreateSoundBuffer(system, &desc, &b3) == DS_OK && b3, "a 24-bit mono 3D buffer");
    if (b3)
        dev->Release(b3);

    // Formats DirectSound has no use for stay refused.
    for (const auto &bad : {std::make_pair(WORD(WAVE_FORMAT_PCM), 12), std::make_pair(WORD(WAVE_FORMAT_IEEE_FLOAT), 64),
                            std::make_pair(WORD(WAVE_FORMAT_IEEE_FLOAT), 16)}) {
        WAVEFORMATEX f = Format(2, bad.second);
        f.wFormatTag = bad.first;
        desc.dwFlags = 0;
        desc.dwBufferBytes = 4096;
        desc.lpwfxFormat = &f;
        Buffer *b = nullptr;
        Check(dev->CreateSoundBuffer(system, &desc, &b) == DSERR_BADFORMAT, "format %u with %d bits refused", bad.first,
              bad.second);
        if (b)
            dev->Release(b);
    }
}

// 16-bit samples written through Lock.
void Write16(Buffer *b, const std::vector<int16_t> &samples)
{
    void *p1 = nullptr;
    DWORD s1 = 0;
    Check(dev->Lock(b, 0, 0, &p1, &s1, nullptr, nullptr, DSBLOCK_ENTIREBUFFER) == DS_OK, "Lock(entire)");
    std::memcpy(p1, samples.data(), s1 < samples.size() * 2 ? s1 : samples.size() * 2);
    dev->Unlock(b, p1, s1, nullptr, 0);
}

DWORD Cursor(Buffer *b)
{
    DWORD play = ~0u, write = ~0u;
    dev->GetCurrentPosition(b, &play, &write);
    return play;
}

void TestVolumeAndPan(System *system)
{
    // 16-bit mono at 0.5: volume -600 (0.501), pan +1000 (left at 0.316).
    Buffer *b = NewBuffer(system, DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN, 1, 16, kRate * 2);
    Write16(b, std::vector<int16_t>(kRate, 16384));
    dev->SetVolume(b, -600);
    dev->SetPan(b, 1000);
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    const S_level l = Level(Render(8192), 2048);
    const double g = std::pow(10.0, -600 / 2000.0), pan = std::pow(10.0, -1000 / 2000.0);
    Check(Near(l.left, 0.5 * g * pan, 1e-4) && Near(l.right, 0.5 * g, 1e-4),
          "mono volume -600 pan +1000: %.5f %.5f (expected %.5f %.5f)", l.left, l.right, 0.5 * g * pan, 0.5 * g);
    DWORD status = 0;
    dev->GetStatus(b, &status);
    Check(status == (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING), "status while looping: %lx", status);
    dev->Stop(b);
    dev->Release(b);

    // 8-bit stereo, left 0.5 and right -0.25; pan -2000 (right at 0.1).
    Buffer *s = NewBuffer(system, DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN, 2, 8, 8820);
    void *p1;
    DWORD s1;
    dev->Lock(s, 0, 0, &p1, &s1, nullptr, nullptr, DSBLOCK_ENTIREBUFFER);
    for (DWORD i = 0; i < s1; i += 2) {
        static_cast<uint8_t *>(p1)[i] = 0x80 + 64;
        static_cast<uint8_t *>(p1)[i + 1] = 0x80 - 32;
    }
    dev->Unlock(s, p1, s1, nullptr, 0);
    dev->SetPan(s, -2000);
    dev->Play(s, 0, 0, DSBPLAY_LOOPING);
    const S_level m = Level(Render(8192), 2048);
    Check(Near(m.left, 0.5, 1e-4) && Near(m.right, -0.025, 1e-4), "8-bit stereo pan -2000: %.5f %.5f", m.left,
          m.right);
    // Silence: the minimum volume.
    dev->SetVolume(s, DSBVOLUME_MIN);
    const S_level z = Level(Render(8192), 2048);
    Check(z.power < 1e-12, "volume -10000 is silent: power %g", z.power);
    dev->Stop(s);
    dev->Release(s);
}

// IShow's Ogg stream: a looping 0x84000-byte ring with a notification every 0xC000 bytes.
void TestNotifications(System *system)
{
    const DWORD size = 0x84000, block = 0xC000;
    Buffer *b = NewBuffer(system, DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_CTRLVOLUME, 2, 16,
                          size);
    Notify *notify = nullptr;
    Check(dev->Query(b, &notify) == DS_OK && notify, "Query(notify)");
    // IShow's 11 offsets, and one where a mix of 1024 frames ends: not passed until the next byte is
    // taken. (The mixer takes a few frames more than it mixes, the same number every time: measured
    // first.)
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    Render(1024);
    const DWORD lead = Cursor(b) - 1024 * 4;
    dev->Stop(b);
    dev->SetCurrentPosition(b, 0);
    const int count = 12;
    DSBPOSITIONNOTIFY positions[count];
    HANDLE events[count];
    for (int i = 0; i < count; ++i) {
        events[i] = NewNotifyEvent();
        positions[i].dwOffset = i < 11 ? block * static_cast<DWORD>(i + 1) - 1 : 64 * 1024 * 4 + lead;
        positions[i].hEventNotify = events[i];
    }
    Check(dev->SetNotificationPositions(notify, count, positions) == DS_OK, "SetNotificationPositions");
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    int fired = 0, wrong = 0;
    uint64_t advanced = 0;
    DWORD before = Cursor(b);
    const int steps = 300, chunk = 1024;
    for (int step = 0; step < steps; ++step) {
        Render(chunk);
        const DWORD after = Cursor(b);
        advanced += (after + size - before) % size;
        for (int i = 0; i < count; ++i) {
            const DWORD o = positions[i].dwOffset;
            const bool expected = before <= after ? (o >= before && o < after) : (o >= before || o < after);
            const bool set = NotifyEventSet(events[i]);
            fired += set;
            wrong += set != expected;
        }
        before = after;
    }
    Check(!wrong, "notifications: %d set when the cursor did not pass them (or not set when it did)", wrong);
    Check(fired >= 22, "notifications over two laps: %d", fired);
    // The cursor moves with the mix (it may be ahead by what the mixer took in advance).
    const double expected = double(steps) * chunk * 4;
    Check(Near(double(advanced), expected, 4.0 * 4096), "cursor advanced %llu bytes for %.0f mixed",
          static_cast<unsigned long long>(advanced), expected);

    // Locks across the end.
    void *p1 = nullptr, *p2 = nullptr;
    DWORD s1 = 0, s2 = 0;
    Check(dev->Lock(b, size - 100, 300, &p1, &s1, &p2, &s2, 0) == DS_OK && s1 == 100 && s2 == 200 && p2, "Lock wraps: %lu + %lu",
          s1, s2);
    dev->Unlock(b, p1, s1, p2, s2);
    Check(dev->Lock(b, size, 4, &p1, &s1, &p2, &s2, 0) == DSERR_INVALIDPARAM, "Lock past the end refused");
    dev->Stop(b);
    dev->Release(notify);
    Check(dev->Release(b) == 0, "the last reference frees the buffer");
    for (HANDLE e : events)
        DeleteNotifyEvent(e);
}

// A one-shot buffer, Stop and Play, SetCurrentPosition, the frequency, a duplicate.
void TestPlayback(System *system)
{
    // One-shot: 0.1 s at 0.25, then silence; stopped at the end with the cursor at 0.
    Buffer *b = NewBuffer(system, DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_CTRLVOLUME, 1, 16, 8820);
    Write16(b, std::vector<int16_t>(4410, 8192));
    Notify *notify;
    dev->Query(b, &notify);
    HANDLE stopped = NewNotifyEvent();
    DSBPOSITIONNOTIFY stop = {DSBPN_OFFSETSTOP, stopped};
    dev->SetNotificationPositions(notify, 1, &stop);
    dev->Play(b, 0, 0, 0);
    const std::vector<float> out = Render(13230);
    const S_level during = Level(std::vector<float>(out.begin(), out.begin() + 2 * 3000), 1000);
    const S_level after = Level(out, 4410);
    Check(Near(during.left, 0.25, 1e-4) && Near(during.right, 0.25, 1e-4), "one-shot plays: %.5f", during.left);
    Check(after.power < 1e-12, "one-shot ends: power %g", after.power);
    DWORD status = 1;
    dev->GetStatus(b, &status);
    Check(status == 0, "one-shot status at the end: %lx", status);
    Check(Cursor(b) == 0, "one-shot cursor at the end: %lu", Cursor(b));
    Check(NotifyEventSet(stopped), "the stop notification at the end");
    // Played again from the start (DirectSound's way to replay a sound).
    dev->Play(b, 0, 0, 0);
    Check(Near(Level(Render(2000), 1000).left, 0.25, 1e-4), "one-shot replays");
    dev->Stop(b);
    Check(NotifyEventSet(stopped), "the stop notification on Stop");
    dev->Release(notify);
    dev->Release(b);
    DeleteNotifyEvent(stopped);

    // A ramp: sample i is i / frames (16-bit), so the output tells where the cursor is.
    const int frames = kRate;
    Buffer *r = NewBuffer(system, DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY, 1, 16, frames * 2);
    std::vector<int16_t> ramp(frames);
    for (int i = 0; i < frames; ++i)
        ramp[static_cast<size_t>(i)] = static_cast<int16_t>(i * 32767 / frames);
    Write16(r, ramp);
    dev->Play(r, 0, 0, DSBPLAY_LOOPING);
    Render(4096);
    const DWORD kept = Cursor(r);
    dev->Stop(r);
    const S_level silent = Level(Render(4096), 2048);
    Check(kept > 4096 * 2 && silent.power < 1e-12 && Cursor(r) == kept, "Stop: silent, cursor kept at %lu (%lu)", kept,
          Cursor(r));
    dev->Play(r, 0, 0, DSBPLAY_LOOPING);
    const std::vector<float> resumed = Render(1024);
    const double expectedResume = double(kept / 2 + 512) / frames;
    Check(Near(resumed[2 * 512], expectedResume, 2e-3), "Play resumes at the cursor: %.4f (expected %.4f)", resumed[2 * 512],
          expectedResume);
    // SetCurrentPosition while playing takes effect at once.
    dev->SetCurrentPosition(r, 20000 * 2);
    const std::vector<float> moved = Render(1024);
    const double expectedMoved = double(20000 + 512) / frames;
    Check(Near(moved[2 * 512], expectedMoved, 2e-3), "SetCurrentPosition while playing: %.4f (expected %.4f)", moved[2 * 512],
          expectedMoved);
    // Half the frequency: the cursor moves half as fast.
    dev->SetCurrentPosition(r, 0);
    dev->SetFrequency(r, kRate / 2);
    const DWORD from = Cursor(r);
    Render(20000);
    const double half = double(Cursor(r) - from) / 2;
    Check(Near(half, 10000, 1500), "frequency 22050: %.0f frames taken for 20000 mixed", half);
    Check(dev->SetFrequency(r, 50) == DSERR_INVALIDPARAM, "a frequency under the minimum is refused");
    dev->Stop(r);

    // A duplicate shares the bytes and starts with the original's volume.
    dev->SetVolume(r, -2000);
    Buffer *d = nullptr;
    Check(dev->DuplicateSoundBuffer(system, r, &d) == DS_OK && d, "DuplicateSoundBuffer");
    Write16(r, std::vector<int16_t>(frames, 16384));
    dev->Play(d, 0, 0, DSBPLAY_LOOPING);
    const S_level dup = Level(Render(8192), 2048);
    Check(Near(dup.left, 0.05, 1e-4), "duplicate: the original's bytes and volume: %.5f", dup.left);
    dev->Stop(d);
    dev->Release(d);
    dev->Release(r);
}

// A 3D buffer at 0.5 (mono); the listener at the origin facing +z (DirectSound's axes).
void Test3D(System *system, Listener *listener)
{
    Buffer *b = NewBuffer(system, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME, 1, 16, kRate * 2);
    Write16(b, std::vector<int16_t>(kRate, 16384));
    Buffer3D *b3 = nullptr;
    Check(dev->Query(b, &b3) == DS_OK && b3, "Query(3D)");
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    auto power = [&](float x, float y, float z) {
        dev->SetPosition(b3, x, y, z, DS3D_IMMEDIATE);
        return Level(Render(8192), 2048);
    };
    const double p1 = power(0, 0, 1).power, p2 = power(0, 0, 2).power, p4 = power(0, 0, 4).power;
    Check(Near(std::sqrt(p2 / p4), 2.0, 0.02) && Near(std::sqrt(p1 / p2), 2.0, 0.02),
          "distance: amplitude ratios %.4f (1 / 2 m) %.4f (2 / 4 m), expected 2", std::sqrt(p1 / p2), std::sqrt(p2 / p4));
    const S_level right = power(3, 0, 0), left = power(-3, 0, 0);
    Check(right.right > 2 * std::fabs(right.left) && left.left > 2 * std::fabs(left.right),
          "+x is right (%.4f %.4f), -x left (%.4f %.4f)", right.left, right.right, left.left, left.right);
    // The maximum distance: no quieter beyond it.
    dev->SetMaxDistance(b3, 3.0f, DS3D_IMMEDIATE);
    const double p3 = power(0, 0, 3).power, p10 = power(0, 0, 10).power;
    Check(Near(p10 / p3, 1.0, 0.01), "max distance 3: %.4f", p10 / p3);
    dev->SetMaxDistance(b3, DS3D_DEFAULTMAXDISTANCE, DS3D_IMMEDIATE);
    // The listener's rolloff factor 2: 1 / (1 + 2 (d - 1)).
    DS3DLISTENER params = {};
    params.dwSize = sizeof params;
    dev->GetAllParameters(listener, &params);
    params.flRolloffFactor = 2.0f;
    dev->SetAllParameters(listener, &params, DS3D_IMMEDIATE);
    const double r2 = power(0, 0, 2).power;
    Check(Near(std::sqrt(p2 / r2), 1.5, 0.02), "rolloff 2 at 2 m: %.4f quieter, expected 1.5", std::sqrt(p2 / r2));
    params.flRolloffFactor = 1.0f;
    dev->SetAllParameters(listener, &params, DS3D_IMMEDIATE);
    // 3D processing off: as close as the minimum distance, wherever the buffer and the listener are.
    dev->SetMode(b3, DS3DMODE_DISABLE, DS3D_IMMEDIATE);
    params.vPosition = {30.0f, 0.0f, -20.0f};
    dev->SetAllParameters(listener, &params, DS3D_IMMEDIATE);
    const double off = power(0, 0, 50).power;
    Check(Near(off / p1, 1.0, 0.02), "3D off at 50 m, the listener elsewhere: %.4f of the level at 1 m", off / p1);
    params.vPosition = {0.0f, 0.0f, 0.0f};
    dev->SetAllParameters(listener, &params, DS3D_IMMEDIATE);
    dev->SetMode(b3, DS3DMODE_NORMAL, DS3D_IMMEDIATE);
    // The cone, pointing away from the listener: outside it (180 degrees off the axis), -20 dB.
    dev->SetConeOrientation(b3, 0, 0, 1, DS3D_IMMEDIATE);
    dev->SetConeAngles(b3, 90, 180, DS3D_IMMEDIATE);
    dev->SetConeOutsideVolume(b3, -2000, DS3D_IMMEDIATE);
    const double cone = power(0, 0, 2).power;
    Check(Near(std::sqrt(p2 / cone), 10.0, 0.2), "outside the cone: %.3f quieter, expected 10", std::sqrt(p2 / cone));
    dev->Stop(b);
    dev->Release(b3);
    dev->Release(b);

    WAVEFORMATEX f = Format(2, 16);
    DSBUFFERDESC desc = {sizeof desc, DSBCAPS_CTRL3D, 4000, 0, &f, {}};
    Buffer *stereo3D = nullptr;
    Check(dev->CreateSoundBuffer(system, &desc, &stereo3D) == DSERR_INVALIDPARAM, "a stereo 3D buffer is refused");
}

// HRTF: the headphones' speaker configuration turns it on, the speakers' off.
void TestHrtf(System *system, Listener *listener)
{
    // A click (one sample of 0.5) every 8192 frames.
    const int kPeriod = 8192;
    Buffer *b = NewBuffer(system, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME, 1, 16, kPeriod * 2);
    std::vector<int16_t> click(kPeriod);
    click[kPeriod / 2] = 16384;
    Write16(b, click);
    Buffer3D *b3 = nullptr;
    dev->Query(b, &b3);
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    // One period: each ear's power and highest sample, and the largest difference between the ears.
    struct S_ears {
        double left, right, peakLeft, peakRight, difference;
    };
    auto ears = [&] {
        Render(kPeriod);                    // (past the change of position or mode)
        const std::vector<float> v = Render(kPeriod);
        S_ears e = {};
        for (size_t i = 0; i + 1 < v.size(); i += 2) {
            const double l = v[i], r = v[i + 1];
            e.left += l * l;
            e.right += r * r;
            e.peakLeft = std::fmax(e.peakLeft, std::fabs(l));
            e.peakRight = std::fmax(e.peakRight, std::fabs(r));
            e.difference = std::fmax(e.difference, std::fabs(l - r));
        }
        return e;
    };
    // Unchanged: still a click of one sample (all its power in the peak), the same in both ears.
    auto checkPlain = [&](const char *when) {
        const S_ears e = ears();
        const double expected = 0.5 / std::sqrt(2.0);
        Check(Near(e.peakLeft, expected, 1e-3) && e.difference < 1e-5 && Near(e.left / (e.peakLeft * e.peakLeft), 1.0, 1e-3),
              "%s, 3D off: peak %.4f (expected %.4f), ears %.5f apart, power / peak^2 %.4f", when, e.peakLeft, expected,
              e.difference, e.left / (e.peakLeft * e.peakLeft));
    };
    auto checkRight = [&](const char *when) {
        dev->SetPosition(b3, 0.5f, 0, 0, DS3D_IMMEDIATE);   // (inside the radius of a sound without 3D)
        const S_ears e = ears();
        Check(e.left > 1e-6 && e.right > 2 * e.left && e.right / (e.peakRight * e.peakRight) > 1.05,
              "%s, +x: power left %g right %g, power / peak^2 %.3f", when, e.left, e.right,
              e.right / (e.peakRight * e.peakRight));
    };

    // 3D processing already off when HRTF comes on.
    dev->SetMode(b3, DS3DMODE_DISABLE, DS3D_IMMEDIATE);
    Check(dev->SetSpeakerConfig(system, DSSPEAKER_HEADPHONE) == DS_OK, "SetSpeakerConfig(headphones)");
    DWORD status = 0;
    dev->GetStatus(b, &status);
    Check(status == (DSBSTATUS_PLAYING | DSBSTATUS_LOOPING), "still playing with HRTF on: %lx", status);
    checkPlain("HRTF turned on");
    dev->SetMode(b3, DS3DMODE_NORMAL, DS3D_IMMEDIATE);
    checkRight("HRTF, 3D on again");
    dev->SetMode(b3, DS3DMODE_DISABLE, DS3D_IMMEDIATE);
    checkPlain("HRTF, off again");
    // A sound made while HRTF is on.
    Buffer *made = nullptr;
    Check(dev->DuplicateSoundBuffer(system, b, &made) == DS_OK && made, "a duplicate with HRTF on");
    dev->Stop(b);
    dev->Release(b3);
    dev->Release(b);
    b = made;
    dev->Query(b, &b3);
    dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    checkRight("HRTF, a new sound");

    // The speakers' configuration (with an angle in the upper bits): no HRTF, as before.
    Check(dev->SetSpeakerConfig(system, DSSPEAKER_STEREO | 10u << 16) == DS_OK, "SetSpeakerConfig(stereo)");
    dev->SetPosition(b3, 3, 0, 0, DS3D_IMMEDIATE);
    const S_ears off = ears();
    Check(Near(off.right / (off.peakRight * off.peakRight), 1.0, 1e-3), "speakers: no HRTF, power / peak^2 %.4f",
          off.right / (off.peakRight * off.peakRight));
    dev->Stop(b);
    dev->Release(b3);
    dev->Release(b);
    Test3D(system, listener);
}

// EAX 3: the listener's properties through a 3D buffer's property set, and the reverb.
void TestEax(System *system)
{
    Buffer *b = NewBuffer(system, DSBCAPS_CTRL3D | DSBCAPS_STATIC | DSBCAPS_LOCHARDWARE, 1, 16, 0x40);
    Buffer3D *b3 = nullptr;
    PropertySet *eax = nullptr;
    // (Made before EAX is first used.)
    Buffer *before = NewBuffer(system, DSBCAPS_CTRLVOLUME, 1, 16, 4410 * 2);
    Buffer *before3D = NewBuffer(system, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME, 1, 16, 4410 * 2);
    dev->Query(b, &b3);
    Check(dev->Query(b3, &eax) == DS_OK && eax, "Query(property set)");
    ULONG support = 0;
    const HRESULT hr = dev->QuerySupport(eax, ls3d::snd::kEaxListenerProperties, ls3d::snd::kEaxAllParameters, &support);
    Check(SUCCEEDED(hr) && support == (KSPROPERTY_SUPPORT_GET | KSPROPERTY_SUPPORT_SET), "EAX 3 supported: %08lx %lx", hr,
          support);
    ls3d::snd::S_eaxListenerProperties props = {};
    ULONG returned = 0;
    Check(dev->Get(eax, ls3d::snd::kEaxListenerProperties, ls3d::snd::kEaxAllParameters, nullptr, 0, &props, sizeof props,
                   &returned) == S_OK && returned == sizeof props,
          "EAX listener properties read");

    // A burst, then what follows it: a reverb tail with the room at 0 dB, none at -100 dB.
    auto play = [&](Buffer *s) {
        std::vector<int16_t> burst(4410);
        uint32_t seed = 1;
        for (int16_t &v : burst)
            v = static_cast<int16_t>((seed = seed * 1664525u + 1013904223u) >> 17) - 16384;
        Write16(s, burst);
        dev->Play(s, 0, 0, 0);
        const S_level after = Level(Render(kRate / 2), kRate / 4);  // 0.25 - 0.5 s
        dev->Release(s);
        return after.power;
    };
    auto tail = [&](long room) {
        props.room = room;
        props.decayTime = 1.5f;
        dev->Set(eax, ls3d::snd::kEaxListenerProperties, ls3d::snd::kEaxAllParameters, nullptr, 0, &props, sizeof props);
        Buffer *s = NewBuffer(system, DSBCAPS_CTRL3D | DSBCAPS_CTRLVOLUME, 1, 16, 4410 * 2);
        Buffer3D *s3;
        dev->Query(s, &s3);
        dev->SetPosition(s3, 0, 0, 1, DS3D_IMMEDIATE);
        dev->Release(s3);
        return play(s);
    };
    const double dry = tail(-10000), wet = tail(0);
    ls3d::snd::S_eaxListenerProperties back = {};
    dev->Get(eax, ls3d::snd::kEaxListenerProperties, ls3d::snd::kEaxAllParameters, nullptr, 0, &back, sizeof back, &returned);
    Check(back.room == 0 && Near(back.decayTime, 1.5, 1e-6), "EAX listener properties kept: room %ld decay %.3f", back.room,
          back.decayTime);
    Check(dry < 1e-10 && wet > 1e-6, "reverb tail: %g without, %g with the room", dry, wet);
    // With the room on, 2D buffers have none (after the 3D one's tail has died away).
    Render(kRate * 6);
    const double flat = play(before);
    Check(flat < 1e-10, "2D, made before EAX: tail %g", flat);
    const double flatNew = play(NewBuffer(system, DSBCAPS_CTRLVOLUME, 1, 16, 4410 * 2));
    Check(flatNew < 1e-10, "2D, made with EAX on: tail %g", flatNew);
    const double old3D = play(before3D);
    Check(old3D > 1e-6, "3D, made before EAX: tail %g", old3D);
    Render(kRate * 6);
    // The room stays through the resets of HRTF.
    dev->SetSpeakerConfig(system, DSSPEAKER_HEADPHONE);
    const double headphones = tail(0);
    dev->SetSpeakerConfig(system, DSSPEAKER_STEREO);
    Render(kRate * 6);
    const double stereo = tail(0);
    Check(headphones > 1e-6 && Near(stereo / wet, 1.0, 0.1), "reverb tail with HRTF %g, after it %g (before %g)", headphones,
          stereo, wet);
    Render(kRate * 6);
    const double off = tail(-10000);
    Check(off < 1e-10, "the room off again: tail %g", off);
    dev->Release(eax);
    dev->Release(b3);
    dev->Release(b);
}

// Muffled sounds (behind walls): `when` says whether EAX is in use.
void TestMuffling(System *system, const char *when)
{
    // Tones of `low` and `high` Hz, each 0.25 (a second of whole periods), in a mono or a 2D stereo buffer.
    auto tones = [&](DWORD flags, int low, int high) {
        const int channels = flags & DSBCAPS_CTRL3D ? 1 : 2;
        Buffer *b = NewBuffer(system, flags | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY, channels, 16, kRate * 2u * channels);
        std::vector<int16_t> v(static_cast<size_t>(kRate) * channels);
        for (int i = 0; i < kRate; ++i) {
            const double t = 6.283185307179586 * i / kRate, l = std::sin(t * low), h = std::sin(t * high);
            v[static_cast<size_t>(i) * channels] = static_cast<int16_t>(8192 * (l + h));
            if (channels == 2)
                v[static_cast<size_t>(i) * 2 + 1] = static_cast<int16_t>(-4096 * (l + h));
        }
        Write16(b, v);
        return b;
    };
    // The amplitude of a tone of `hz` in a channel of the last 4410 frames (hz: a multiple of 10).
    auto amplitude = [](const std::vector<float> &v, int channel, int hz) {
        double s = 0, c = 0;
        const size_t n = v.size() / 2;
        for (size_t i = n - 4410; i < n; ++i) {
            const double t = 6.283185307179586 * hz * static_cast<double>(i) / kRate;
            s += v[2 * i + channel] * std::sin(t);
            c += v[2 * i + channel] * std::cos(t);
        }
        return std::sqrt(s * s + c * c) / 2205;
    };
    auto restart = [&](Buffer *b) {
        dev->Stop(b);
        Render(kRate / 2);                  // (what was playing is gone)
        dev->SetCurrentPosition(b, 0);
        dev->Play(b, 0, 0, DSBPLAY_LOOPING);
    };
    Check(dev->CanMuffle(), "%s: CanMuffle", when);

    Buffer *b = tones(DSBCAPS_CTRL3D, 200, 6000);
    Buffer3D *b3 = nullptr;
    dev->Query(b, &b3);
    dev->SetPosition(b3, 0, 0, 1, DS3D_IMMEDIATE);
    restart(b);
    const std::vector<float> plain = Render(kRate / 2);
    const double low = amplitude(plain, 0, 200), high = amplitude(plain, 0, 6000);
    // The largest difference from another play: none, but with EAX in use as little as between two never muffled.
    auto difference = [&](const std::vector<float> &v, const std::vector<float> &from) {
        double d = 0;
        for (size_t i = 0; i < v.size(); ++i)
            d = std::fmax(d, std::fabs(double(v[i]) - from[i]));
        return d;
    };
    restart(b);
    const double again = difference(Render(kRate / 2), plain);
    Check(again < 1e-6, "%s: played twice: %g apart", when, again);
    dev->SetMuffling(b, 0.0f, true);
    restart(b);
    const double none = difference(Render(kRate / 2), plain);
    Check(none <= 2 * again, "%s: muffling 0 leaves every sample: %g apart, %g without", when, none, again);

    // A wall from the first sample on.
    dev->SetMuffling(b, 1.0f, true);
    restart(b);
    const std::vector<float> wall = Render(kRate / 2);
    const double wallLow = amplitude(wall, 0, 200) / low, wallHigh = amplitude(wall, 0, 6000) / high;
    Check(Near(wallLow, 0.47, 0.02) && wallHigh < 0.02 && wallHigh > 1e-4, "%s: a wall keeps %.4f of 200 Hz, %.4f of 6 kHz",
          when, wallLow, wallHigh);
    auto start = [](const std::vector<float> &v) {
        double p = 0;
        for (size_t i = 0; i < 400; ++i)
            p += double(v[i]) * v[i];
        return p;
    };
    Check(start(wall) < 0.15 * start(plain), "%s: its first 200 frames: %g, plain %g", when, start(wall), start(plain));
    // Started again: nothing left in the filter.
    dev->SetMuffling(b, 1.0f, true);
    restart(b);
    const double replay = difference(Render(kRate / 2), wall);
    Check(replay < 1e-6, "%s: a wall, played again: %g apart", when, replay);
    // Half way: between the two.
    dev->SetMuffling(b, 0.5f, true);
    restart(b);
    const double half = amplitude(Render(kRate / 2), 0, 6000) / high;
    Check(half < 0.6 && half > 5 * wallHigh, "%s: half a wall keeps %.4f of 6 kHz", when, half);

    // Gradually while it plays, there and back; then as if it never had been.
    dev->SetMuffling(b, 0.0f, true);
    restart(b);
    Render(8820);
    dev->SetMuffling(b, 1.0f, false);
    const std::vector<float> change = Render(kRate / 2);
    double early = 0, open = 0;                         // (the first 20 ms, and as it was: whole periods)
    for (size_t i = 0; i < 1764; ++i) {
        early += double(change[i]) * change[i];
        open += double(plain[i + 17640]) * plain[i + 17640];
    }
    // 60 - 160 ms after the change (150 ms long), and 160 - 260 ms.
    const std::vector<float> within(change.begin(), change.begin() + 2 * 7056), done(change.begin(), change.begin() + 2 * 11466);
    const double highWithin = amplitude(within, 0, 6000) / high, highDone = amplitude(done, 0, 6000) / high;
    Check(early > 0.5 * open && early < open && highWithin > 2 * wallHigh && Near(highDone, wallHigh, 1e-3),
          "%s: muffled gradually: %.2f of the first 20 ms, %.4f of 6 kHz within, %.4f after", when, early / open, highWithin,
          highDone);
    dev->SetMuffling(b, 0.0f, false);
    const std::vector<float> clear = Render(kRate / 2);
    Check(Near(amplitude(clear, 0, 200) / low, 1.0, 1e-3) && Near(amplitude(clear, 0, 6000) / high, 1.0, 1e-3),
          "%s: clear again: %.4f %.4f", when, amplitude(clear, 0, 200) / low, amplitude(clear, 0, 6000) / high);
    restart(b);
    const double after = difference(Render(kRate / 2), plain);
    Check(after <= 2 * again, "%s: clear again leaves every sample: %g apart, %g without", when, after, again);
    dev->Stop(b);
    dev->Release(b3);
    dev->Release(b);
    Render(kRate / 2);

    // A loop of 8 frames is muffled as fast as the same tone in a long buffer.
    std::vector<float> loops[2];
    for (int k = 0; k < 2; ++k) {
        const int count = k ? 44096 : 8;
        Buffer *loop = NewBuffer(system, DSBCAPS_CTRLVOLUME, 1, 16, count * 2u);
        std::vector<int16_t> v(static_cast<size_t>(count));
        for (int i = 0; i < count; ++i)
            v[static_cast<size_t>(i)] = static_cast<int16_t>(8192 * std::sin(0.7853981633974483 * (i % 8)));
        Write16(loop, v);
        restart(loop);
        Render(8820);
        dev->SetMuffling(loop, 1.0f, false);
        loops[k] = Render(kRate / 2);
        dev->Stop(loop);
        dev->Release(loop);
        Render(kRate / 2);
    }
    const double apart = difference(loops[0], loops[1]), loud = difference(loops[1], std::vector<float>(loops[1].size()));
    Check(loud > 0.1 && apart < 0.03 * loud, "%s: a loop of 8 frames, muffled gradually: %g from a long one, of %g", when, apart, loud);

    // 2D (a stereo sound's frame): both channels, each with its own signal; another buffer keeps its own.
    Buffer *flat = tones(0, 200, 6000), *other = tones(0, 300, 5000);
    restart(flat);
    const std::vector<float> flatPlain = Render(kRate / 2);
    dev->SetMuffling(flat, 1.0f, true);
    dev->Play(other, 0, 0, DSBPLAY_LOOPING);
    const std::vector<float> two = Render(kRate / 2);
    for (int c = 0; c < 2; ++c) {
        const double l = amplitude(two, c, 200) / amplitude(flatPlain, c, 200), h = amplitude(two, c, 6000) / amplitude(flatPlain, c, 6000);
        const double kept = amplitude(two, c, 5000) / amplitude(flatPlain, c, 6000);
        Check(Near(l, 0.47, 0.02) && h < 0.02 && Near(kept, 1.0, 0.01), "%s: 2D channel %d: %.4f %.4f, the other buffer %.4f",
              when, c, l, h, kept);
    }
    dev->Stop(other);
    dev->Release(other);
    dev->Stop(flat);
    dev->Release(flat);
    Render(kRate / 2);

    // The cutoff is what is heard, whatever the buffer's frequency: 800 Hz at half the rate as at the whole.
    for (int slow = 0; slow < 2; ++slow) {
        Buffer *s = tones(0, slow ? 1600 : 800, 0);
        dev->SetFrequency(s, slow ? kRate / 2 : 0);
        restart(s);
        const double open = amplitude(Render(kRate / 2), 0, 800);
        dev->SetMuffling(s, 1.0f, true);
        const double kept = amplitude(Render(kRate / 2), 0, 800) / open;
        Check(Near(kept, 0.25, 0.02), "%s: 800 Hz at %s frequency: %.4f", when, slow ? "half" : "the whole", kept);
        dev->Stop(s);
        dev->Release(s);
        Render(kRate / 2);
    }
}

}  // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (!openal::UseLoopback(kRate)) {
        std::printf("no OpenAL Soft with a loopback device (soft_oal.dll next to the test)\n");
        return 2;
    }
    dev = OpenALDevice();

    int devices = 0;
    dev->Enumerate([](LPGUID, LPCSTR, LPCSTR, LPVOID context) -> BOOL {
        ++*static_cast<int *>(context);
        return TRUE;
    }, &devices);
    Check(devices >= 1, "Enumerate: %d", devices);

    // The sound driver's start-up: EAX Unified's class, then the primary buffer and its listener.
    static const GUID kEaxDirectSound8 = {0xca503b60, 0xb176, 0x11d4, {0xa0, 0x94, 0xd0, 0xc0, 0xbf, 0x3a, 0x56, 0x0c}};
    System *system = nullptr;
    Check(dev->CreateInstance(kEaxDirectSound8, &system) == DS_OK && system, "CreateInstance(EAX DirectSound 8)");
    Check(dev->Initialize(system, nullptr) == DS_OK, "Initialize");
    DSCAPS caps = {};
    caps.dwSize = sizeof caps;
    dev->GetCaps(system, &caps);
    Check(caps.dwMinSecondarySampleRate == 100 && caps.dwMaxSecondarySampleRate == 100000 && caps.dwFreeHw3DAllBuffers == 0,
          "GetCaps: %lu - %lu Hz, %lu 3D buffers", caps.dwMinSecondarySampleRate, caps.dwMaxSecondarySampleRate,
          caps.dwFreeHw3DAllBuffers);
    Check(dev->SetCooperativeLevel(system, nullptr, DSSCL_PRIORITY) == DS_OK, "SetCooperativeLevel");
    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
    Buffer *primary = nullptr;
    Check(dev->CreateSoundBuffer(system, &desc, &primary) == DS_OK && primary, "primary buffer");
    WAVEFORMATEX format = Format(2, 16, 22050);
    Check(dev->SetFormat(primary, &format) == DS_OK, "SetFormat(primary)");
    Listener *listener = nullptr;
    Check(dev->Query(primary, &listener) == DS_OK && listener, "Query(listener)");
    DS3DLISTENER params = {};
    params.dwSize = sizeof params;
    dev->GetAllParameters(listener, &params);
    Check(params.vOrientFront.z == 1.0f && params.vOrientTop.y == 1.0f && params.flRolloffFactor == 1.0f,
          "listener defaults");
    Check(dev->SetSpeakerConfig(system, DSSPEAKER_STEREO) == DS_OK, "SetSpeakerConfig");

    TestVolumeAndPan(system);
    TestFormats(system);
    TestNotifications(system);
    TestPlayback(system);
    Test3D(system, listener);
    TestHrtf(system, listener);
    TestMuffling(system, "no EAX");
    TestEax(system);
    TestMuffling(system, "EAX");
    dev->SetSpeakerConfig(system, DSSPEAKER_HEADPHONE);
    TestMuffling(system, "HRTF");
    dev->SetSpeakerConfig(system, DSSPEAKER_STEREO);

    dev->Release(listener);
    dev->Release(primary);
    Check(dev->Release(system) == 0, "the device goes with its last reference");
    std::printf("test_audio_openal: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}

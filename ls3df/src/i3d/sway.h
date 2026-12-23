// (Port enhancement.) A mesh that sways in the wind: "sway <x> <z> <bottom> <top> <path> <seconds>" in its frame's user
// properties. It leans: what is `bottom` high (in the mesh's own space) stays, what is `top` high moves by up to `x` and `z`
// along those axes, the rest in proportion. It wanders from one random place to the next; each place comes from its own
// number, so the lean depends on the time alone: it never repeats, needs nothing kept, and a mirror's or a replayed frame
// has the same one. Nothing here needs the engine (tests/test_sway.cpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace ls3d::i3d {

struct S_sway {
    float x = 0.0f, z = 0.0f;               // the furthest it moves at `top`
    float bottom = 0.0f, top = 1.0f;        // heights
    float path = 0.0f;                      // which way it wanders: meshes with the same number move together
    float seconds = 1.3f;                   // from one place to the next, on average

    // Reads the key (numbers left out keep their values above); false: `props` (may be null) has none, or it moves nothing.
    bool Read(const char *props)
    {
        static constexpr char KEY[] = "sway";
        const char *at = props ? std::strstr(props, KEY) : nullptr;
        if (!at)
            return false;
        at += sizeof(KEY) - 1;
        for (float *value : {&x, &z, &bottom, &top, &path, &seconds}) {
            char *end = nullptr;
            const float read = std::strtof(at, &end);
            if (end == at)
                break;
            *value = read;
            at = end;
        }
        return std::isfinite(x) && std::isfinite(z) && (x != 0.0f || z != 0.0f) && std::isfinite(bottom) &&
               std::isfinite(top) && top - bottom > 1e-3f && path >= 0.0f && path < 65536.0f && seconds >= 0.05f &&
               seconds <= 1000.0f;
    }
};

struct S_lean {
    float x, z;                             // of the furthest: -1 to 1
};

// Where path `path` is at `ms` (the driver's time).
inline S_lean SwayLean(int path, float seconds, int ms)
{
    constexpr double EARLY = 0.15;          // a place is reached this much of `seconds` early or late

    struct S_place {
        double time;
        float x, z;
    };
    // The place's own three numbers (SplitMix64, from four times its number on: no other place of any path has them).
    auto place = [path](int64_t i) {
        uint64_t state = ((static_cast<uint64_t>(path) << 40) + static_cast<uint64_t>(i)) * 4 * 0x9E3779B97F4A7C15ull;
        auto random = [&state]() {          // -1 to 1
            uint64_t x = state += 0x9E3779B97F4A7C15ull;
            x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ x >> 27) * 0x94D049BB133111EBull;
            return static_cast<float>((x ^ x >> 31) >> 40) / 8388608.0f - 1.0f;
        };
        S_place p;
        p.time = static_cast<double>(i) + random() * EARLY;
        p.x = random();
        p.z = random();
        return p;
    };
    const double now = ms * 0.001 / seconds;
    int64_t i = static_cast<int64_t>(std::floor(now));
    if (now < place(i).time)
        --i;
    else if (now >= place(i + 1).time)
        ++i;
    const S_place before = place(i - 1), from = place(i), to = place(i + 1), after = place(i + 2);
    const float length = static_cast<float>(to.time - from.time);
    const float t = static_cast<float>(now - from.time) / length, s = 1.0f - t;
    // A cubic curve that goes through each place in the direction from the one before it to the one after it. Its control
    // points stay within the furthest, so the curve does.
    auto curve = [&](float p0, float p1, float p2, float p3) {
        const float leave = (p2 - p0) / static_cast<float>(to.time - before.time) * length / 3.0f;
        const float arrive = (p3 - p1) / static_cast<float>(after.time - from.time) * length / 3.0f;
        const float a = std::min(std::max(p1 + leave, -1.0f), 1.0f), b = std::min(std::max(p2 - arrive, -1.0f), 1.0f);
        return s * s * s * p1 + 3.0f * s * s * t * a + 3.0f * s * t * t * b + t * t * t * p2;
    };
    return {curve(before.x, from.x, to.x, after.x), curve(before.z, from.z, to.z, after.z)};
}

}  // namespace ls3d::i3d

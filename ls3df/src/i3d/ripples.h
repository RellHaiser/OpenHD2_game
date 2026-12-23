// (Port enhancement.) Water whose ripples bend its reflection: "ripples <bend> <growth> <speed>" in a mesh's frame's user
// properties. The ripples are rings that open at random places of a square tile and fade, one over another; their slope,
// as a bump map, moves where the reflection is read. Each ring comes from its own number, so the tile depends on the time
// alone: it never repeats, needs nothing kept, and a mirror's or a replayed frame has the same one. Nothing here needs the
// engine (tests/test_ripples.cpp).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace ls3d::i3d {

struct S_ripples {
    float bend = 0.1f;          // how far the steepest slope moves the reflection, in its texture's widths
    float growth = 0.1f;        // how much wider a ring's radius gets, tiles per second (0 to FASTEST)
    float speed = -0.75f;       // the waves inside a ring, per second: outwards; negative: towards its middle

    // (Rings much wider than the tile lie over themselves many times: no new look, and slow to work out.)
    static constexpr float FASTEST = 0.3f;

    // Reads the key (numbers left out keep their values above); false: `props` (may be null) has none.
    bool Read(const char *props)
    {
        static constexpr char KEY[] = "ripples";
        const char *at = props ? std::strstr(props, KEY) : nullptr;
        if (!at)
            return false;
        at += sizeof(KEY) - 1;
        for (float *value : {&bend, &growth, &speed}) {
            char *end = nullptr;
            const float read = std::strtof(at, &end);
            if (end == at)
                break;
            *value = read;
            at = end;
        }
        if (!std::isfinite(bend) || !std::isfinite(growth) || !std::isfinite(speed) || growth < 0.0f)
            return false;
        growth = std::min(growth, FASTEST);
        return true;
    }
};

constexpr int RIPPLE_SIZE = 32;             // the tile's texels along each side

struct S_rippleTexel {
    int8_t du, dv;                          // D3DFMT_V8U8's: how the height changes across the texel
};

// The tile at `ms` (the driver's time), rows of RIPPLE_SIZE.
inline void RippleTile(const S_ripples &r, int ms, S_rippleTexel *out)
{
    constexpr int N = RIPPLE_SIZE;
    constexpr int EVERY = 60;               // a ring opens in each of these many ms,
    constexpr int SHORTEST = 150, LONGEST = 3800;       // lasts from one to the other,
    constexpr float FIRST = 0.15f;          // starts with this radius (tiles),
    constexpr float WAVES = 1.5f;           // and has this many waves from its middle to its edge
    constexpr float HEIGHT = 29.0f;         // (of 127) a wave at the middle of a ring at its strongest
    constexpr float LATE = 0.4f;            // how much of a ring's strength comes late in its life
    constexpr float PI = 3.14159265f;

    float height[N * N] = {};
    const int64_t now = ms;
    const int64_t newest = (now >= 0 ? now : now - (EVERY - 1)) / EVERY;
    for (int64_t slot = newest - LONGEST / EVERY - 1; slot <= newest; ++slot) {
        // The ring's own four numbers (SplitMix64, from four times its slot on: no other ring has them).
        uint64_t state = static_cast<uint64_t>(slot) * 4 * 0x9E3779B97F4A7C15ull;
        auto random = [&state]() {          // 0 to 1
            uint64_t x = state += 0x9E3779B97F4A7C15ull;
            x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ x >> 27) * 0x94D049BB133111EBull;
            return static_cast<float>((x ^ x >> 31) >> 40) / 16777216.0f;
        };
        const float middleX = random() * N, middleY = random() * N;
        const float life = SHORTEST + random() * (LONGEST - SHORTEST);
        const float age = static_cast<float>(now - slot * EVERY) - random() * EVERY;
        if (age <= 0.0f || age >= life)
            continue;
        const float seconds = age * 0.001f, left = 1.0f - age / life;
        const float early = std::sin(left * PI);
        const float late = 1.0f - std::fabs(std::cos(left * PI));       // (pointed at the half of its life)
        const float strength = HEIGHT * ((1.0f - LATE) * early + LATE * late);
        const float radius = (FIRST + r.growth * seconds) * N;
        const float turned = r.speed * seconds;
        // Its whole square, over the tile's edges and, once it is wider than the tile, over itself.
        const int top = static_cast<int>(std::ceil(middleY - radius)), bottom = static_cast<int>(std::floor(middleY + radius));
        for (int y = top; y <= bottom; ++y) {
            const float dy = (y - middleY) / radius;
            const float reach = std::sqrt(std::max(0.0f, 1.0f - dy * dy)) * radius;
            const int first = static_cast<int>(std::ceil(middleX - reach)), last = static_cast<int>(std::floor(middleX + reach));
            float *row = height + (y & N - 1) * N;
            for (int x = first; x <= last; ++x) {
                const float dx = (x - middleX) / radius;
                const float d = std::sqrt(dx * dx + dy * dy);
                if (d < 1.0f)
                    row[x & N - 1] += (1.0f - d) * strength * std::cos(2.0f * PI * (d * WAVES - turned));
            }
        }
    }
    auto slope = [](float change) {
        return static_cast<int8_t>(std::lround(std::min(std::max(change, -127.0f), 127.0f)));
    };
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x, ++out) {
            out->du = slope(height[y * N + (x + 1 & N - 1)] - height[y * N + (x - 1 & N - 1)]);
            out->dv = slope(height[(y + 1 & N - 1) * N + x] - height[(y - 1 & N - 1) * N + x]);
        }
}

}  // namespace ls3d::i3d

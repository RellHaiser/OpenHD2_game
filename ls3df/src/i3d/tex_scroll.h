// (Port enhancement.) A mesh whose texture moves: "uvscroll <u> <v>" in its frame's user properties, how many textures a
// second along each axis (a river, drifting clouds). Nothing here needs the engine (tests/test_tex_scroll.cpp).
#pragma once

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ls3d::i3d {

struct S_texScroll {
    float u = 0.0f, v = 0.0f;               // textures per second

    // Reads the key; false: `props` (may be null) has none, or it moves nothing.
    bool Read(const char *props)
    {
        static constexpr char KEY[] = "uvscroll";
        const char *at = props ? std::strstr(props, KEY) : nullptr;
        if (!at)
            return false;
        at += sizeof(KEY) - 1;
        char *end = nullptr;
        u = std::strtof(at, &end);
        v = end != at ? std::strtof(end, nullptr) : 0.0f;
        return std::isfinite(u) && std::isfinite(v) && (u != 0.0f || v != 0.0f);
    }
};

// How far `speed` has moved a texture that repeats after `ms` milliseconds: 0 to 1. (In doubles: hours of play move it
// as evenly as the first minute.)
inline float ScrollOffset(float speed, int ms)
{
    const double moved = static_cast<double>(speed) * ms * 0.001;
    return static_cast<float>(moved - std::floor(moved));
}

}  // namespace ls3d::i3d

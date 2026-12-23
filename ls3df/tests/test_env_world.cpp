// Unit test of the reflection that stays in the world (src/i3d/env_world.h; environment coordinates' source 1).
//
// Usage: test_env_world.exe
#include <cmath>
#include <cstdio>

#include "../src/i3d/env_world.h"

using ls3d::i3d::WorldReflectionMatrix;

namespace {

struct S_test { float m[4][4]; };

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// A camera at a place, turned by its heading, then its pitch and roll: the rows are its axes.
S_test Camera(float heading, float pitch, float roll)
{
    const float a[3] = {roll, pitch, heading};
    const int axes[3][2] = {{0, 1}, {1, 2}, {2, 0}};
    S_test c = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
    for (int k = 0; k < 3; ++k) {
        const float s = std::sin(a[k]), t = std::cos(a[k]);
        for (int r = 0; r < 3; ++r) {
            const float x = c.m[r][axes[k][0]], y = c.m[r][axes[k][1]];
            c.m[r][axes[k][0]] = x * t - y * s;
            c.m[r][axes[k][1]] = x * s + y * t;
        }
    }
    // (Its place, and what the engine keeps in the fourth column, are not to matter.)
    c.m[3][0] = 120.0f, c.m[3][1] = -7.0f, c.m[3][2] = 35.0f;
    c.m[0][3] = 3.0f, c.m[1][3] = 4.0f, c.m[2][3] = 5.0f;
    return c;
}

void Unturned()
{
    S_test m;
    WorldReflectionMatrix(m, Camera(0.0f, 0.0f, 0.0f));
    // (g_texProjectXZ, igraph.cpp.)
    const float expected[4][4] = {{0.5f, 0, 0, 0}, {0, 0, 0, 0}, {0, -0.5f, 0, 0}, {0.5f, -0.5f, 0, 0}};
    bool same = true;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            same = same && Near(m.m[r][c], expected[r][c]);
    Check(same, "an unturned camera: the original's matrix");
}

void Turned()
{
    const float world[][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.6f, 0.0f, -0.8f}, {-0.48f, 0.6f, 0.64f}};
    bool same = true;
    for (int i = 0; i < 200; ++i) {
        const S_test camera = Camera(i * 0.37f, i * 0.11f - 1.4f, i * 0.05f);
        S_test m;
        WorldReflectionMatrix(m, camera);
        for (const float (&v)[3] : world) {
            float seen[3], uv[2];       // the vector as the device has it, then its u, v
            for (int r = 0; r < 3; ++r)
                seen[r] = v[0] * camera.m[r][0] + v[1] * camera.m[r][1] + v[2] * camera.m[r][2];
            for (int c = 0; c < 2; ++c)
                uv[c] = seen[0] * m.m[0][c] + seen[1] * m.m[1][c] + seen[2] * m.m[2][c] + m.m[3][c];
            same = same && Near(uv[0], 0.5f * v[0] + 0.5f) && Near(uv[1], -0.5f * v[2] - 0.5f);
        }
    }
    Check(same, "a turned camera: the same u, v for the same direction in the world");
}

}  // namespace

int main()
{
    Unturned();
    Turned();
    std::printf("test_env_world: %s\n", g_failures ? "FAILED" : "all passed");
    return g_failures ? 1 : 0;
}

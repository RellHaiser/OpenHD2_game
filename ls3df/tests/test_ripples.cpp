// Unit test of the water's ripples (src/i3d/ripples.h; the frame property "ripples").
//
// Usage: test_ripples.exe
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/i3d/ripples.h"

using namespace ls3d::i3d;

namespace {

constexpr int N = RIPPLE_SIZE;
struct S_tile { S_rippleTexel t[N][N]; };

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

S_tile Tile(const S_ripples &r, int ms)
{
    S_tile tile;
    RippleTile(r, ms, tile.t[0]);
    return tile;
}

bool Same(const S_tile &a, const S_tile &b) { return std::memcmp(&a, &b, sizeof a) == 0; }

// The most a texel's slope differs.
int Furthest(const S_tile &a, const S_tile &b)
{
    int most = 0;
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x)
            most = std::max({most, std::abs(a.t[y][x].du - b.t[y][x].du), std::abs(a.t[y][x].dv - b.t[y][x].dv)});
    return most;
}

void Key()
{
    S_ripples r;
    Check(!r.Read(nullptr) && !r.Read("") && !r.Read("uvscroll 1 2"), "no key");
    Check(r.Read("ripples") && r.bend == 0.1f && r.growth == 0.1f && r.speed == -0.75f, "no numbers: the usual ones");
    Check(r.Read("ripples 0.2") && r.bend == 0.2f && r.growth == 0.1f && r.speed == -0.75f, "the bend alone");
    r = {};
    Check(r.Read("uvscroll -0.2 0\r\nripples 0.05 0.2 -1\r\n") && r.bend == 0.05f && r.growth == 0.2f && r.speed == -1.0f,
          "after another key");
    r = {};
    Check(r.Read("ripples 0.3 uvscroll 1 1") && r.bend == 0.3f && r.growth == 0.1f, "before another key");
    r = {};
    Check(!r.Read("ripples nan") && !r.Read("ripples 0.1 -1"), "numbers that cannot be");
    r = {};
    Check(r.Read("ripples 0.1 1e9") && r.growth == S_ripples::FASTEST, "a growth beyond the fastest: the fastest");
}

void Motion(const S_ripples &r, const char *name)
{
    std::printf("%s\n", name);
    Check(Same(Tile(r, 123456), Tile(r, 123456)), "the same time: the same tile");
    Check(!Same(Tile(r, 10000), Tile(r, 13840)) && Furthest(Tile(r, 10000), Tile(r, 13840)) > 20, "it does not repeat");
    int step = 0, frame = 0;
    for (int from : {-2000, 0, 50000, INT_MAX - 5000}) {
        S_tile last = Tile(r, from);
        for (int ms = 1; ms < 4000; ++ms) {
            const S_tile next = Tile(r, from + ms);
            step = std::max(step, Furthest(last, next));
            last = next;
        }
        for (int ms = 16; ms < 4000; ms += 16)
            frame = std::max(frame, Furthest(Tile(r, from + ms - 16), Tile(r, from + ms)));
    }
    std::printf("  the most a slope changes: %d in 1 ms, %d in 16 ms\n", step, frame);
    Check(step <= 8, "it moves smoothly");
    // How steep it is, over many times; and level on average, along the rows and the columns (it repeats at its edges).
    double squares = 0;
    bool level = true;
    int clipped = 0;
    constexpr int TIMES = 400;
    for (int i = 0; i < TIMES; ++i) {
        const S_tile tile = Tile(r, i * 977);
        bool clips = false;
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const S_rippleTexel &t = tile.t[y][x];
                squares += t.du * t.du + t.dv * t.dv;
                clips = clips || std::abs(t.du) == 127 || std::abs(t.dv) == 127;
            }
        clipped += clips;
        for (int k = 0; k < N && !clips; ++k) {
            int row = 0, column = 0;
            for (int j = 0; j < N; ++j)
                row += tile.t[k][j].du, column += tile.t[j][k].dv;
            level = level && std::abs(row) <= N / 2 && std::abs(column) <= N / 2;     // (each rounded by up to a half)
        }
    }
    Check(level, "its edges meet");
    const double steep = std::sqrt(squares / (2.0 * TIMES * N * N));
    std::printf("  the slope's root mean square %.1f of 127, %d of %d tiles reach the most\n", steep, clipped, TIMES);
    Check(steep > 5.0 && steep < 40.0, "neither flat nor clipped");
    const auto start = std::chrono::steady_clock::now();
    int sum = 0;
    for (int i = 0; i < 500; ++i)
        sum += Tile(r, i * 1009).t[3][5].du;
    const double took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 500;
    std::printf("  %.3f ms a tile (%d)\n", took, sum & 1);
}

}  // namespace

int main()
{
    Key();
    Motion({}, "the usual ripples");
    S_ripples fast;
    fast.growth = 0.2f, fast.speed = -1.0f;
    Motion(fast, "wider, faster");
    fast.growth = S_ripples::FASTEST;
    Motion(fast, "the widest");
    std::printf("test_ripples: %s\n", g_failures ? "FAILED" : "all passed");
    return g_failures ? 1 : 0;
}

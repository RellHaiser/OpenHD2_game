// Unit test of the meshes that sway (src/i3d/sway.h; the frame property "sway").
//
// Usage: test_sway.exe
#include <climits>
#include <cmath>
#include <cstdio>

#include "../src/i3d/sway.h"

using namespace ls3d::i3d;

namespace {

int g_failures = 0;

void Check(bool ok, const char *what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAILED: %s\n", what);
    }
}

void Key()
{
    S_sway s;
    Check(!s.Read(nullptr) && !s.Read("") && !s.Read("ripples 0.1"), "no key");
    Check(s.Read("sway 0.05 0.06 -2 4.5 3 1.1") && s.x == 0.05f && s.z == 0.06f && s.bottom == -2.0f && s.top == 4.5f &&
              s.path == 3.0f && s.seconds == 1.1f, "all numbers");
    s = {};
    Check(s.Read("uvscroll 1 0\r\nsway 0 0.1 0 2") && s.x == 0.0f && s.z == 0.1f && s.top == 2.0f && s.path == 0.0f &&
              s.seconds == 1.3f, "after another key, the last two left out");
    for (const char *bad : {"sway", "sway 0 0 0 1", "sway 0.1 0.1 2 2", "sway 0.1 0.1 3 2", "sway nan 0 0 1", "sway 0.1 0 0 inf",
                            "sway 0.1 0 0 1 -1", "sway 0.1 0 0 1 0 0", "sway 0.1 0 0 1 0 nan"}) {
        s = {};
        Check(!s.Read(bad), bad);
    }
}

void Path(int path, float seconds)
{
    float step = 0, turn = 0, most = 0;
    double squares = 0, sum = 0;
    int count = 0;
    for (int from : {INT_MIN, -20000, 0, 3600000, INT_MAX - 60000}) {
        S_lean last = SwayLean(path, seconds, from), lastMove = {0, 0};
        for (int ms = 1; ms < 60000; ++ms, ++count) {
            const S_lean now = SwayLean(path, seconds, from + ms);
            const S_lean move = {now.x - last.x, now.z - last.z};
            step = std::max({step, std::fabs(move.x), std::fabs(move.z)});
            if (ms > 1)
                turn = std::max({turn, std::fabs(move.x - lastMove.x), std::fabs(move.z - lastMove.z)});
            most = std::max({most, std::fabs(now.x), std::fabs(now.z)});
            squares += now.x * now.x + now.z * now.z;
            sum += now.x + now.z;
            last = now;
            lastMove = move;
        }
    }
    const double wide = std::sqrt(squares / (2.0 * count)), middle = sum / (2.0 * count);
    std::printf("path %d, %.2f s: at most %.3f, root mean square %.2f, middle %.3f, in 1 ms %.4f (its change %.4f)\n", path,
                seconds, most, wide, middle, step, turn);
    Check(most <= 1.0001f, "within the furthest");
    Check(wide > 0.35 && wide < 0.75, "it uses the room it has");
    Check(std::fabs(middle) < 0.15, "about the middle");
    // (From one end to the other in the shortest time a place takes, at a cubic's fastest.)
    Check(step < 0.001f / (0.7f * seconds) * 2.0f * 1.6f, "no jumps");
}

}  // namespace

int main()
{
    Key();
    Path(0, 1.3f);
    Path(1, 1.1f);
    Path(65535, 1.45f);
    double same = 0;
    for (int ms = 0; ms < 200000; ms += 10) {
        const S_lean a = SwayLean(0, 1.3f, ms), b = SwayLean(1, 1.3f, ms);
        same += a.x * b.x + a.z * b.z;
    }
    std::printf("two paths' likeness %.3f\n", same / 40000);
    Check(std::fabs(same / 40000) < 0.06, "two paths are not alike");
    const S_lean a = SwayLean(2, 1.3f, 777777), b = SwayLean(2, 1.3f, 777777);
    Check(a.x == b.x && a.z == b.z, "the same time: the same lean");
    std::printf("test_sway: %s\n", g_failures ? "FAILED" : "all passed");
    return g_failures ? 1 : 0;
}

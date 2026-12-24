// What the original does once a frame (game/frame_steps.h): the same up to 100 frames a second, and at the pace of 100
// above it.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "game/frame_steps.h"

namespace {

int g_failed;

void Check(bool ok, int ms, const char *what, double value)
{
    std::printf("%s frames of %3d ms, %s: %.4f\n", ok ? "ok    " : "FAILED", ms, what, value);
    g_failed += !ok;
}

} // namespace

int main()
{
    // A step in every frame, as before.
    for (const int ms : {10, 11, 16, 17, 33, 100}) {
        C_FrameStepCounter counter;
        int steps = 0;
        for (int i = 0; i < 1000; ++i)
            steps += counter.Advance(ms);
        Check(steps == 1000, ms, "steps in 1000 frames", steps);
        Check(FrameStepPart(ms) == 1.0f, ms, "part of a step", FrameStepPart(ms));
    }
    // 100 steps in a second.
    for (const int ms : {1, 2, 4, 5, 8}) {
        C_FrameStepCounter counter;
        int steps = 0;
        float moved = 0.0f, speed = 1.0f;
        for (int time = 0; time < 1000; time += ms) {
            steps += counter.Advance(ms);
            moved += 0.1f * FrameStepPart(ms);
            speed *= std::pow(0.9f, FrameStepPart(ms));
        }
        Check(steps == 100, ms, "steps in a second", steps);
        Check(std::fabs(moved - 10.0f) < 1e-3f, ms, "0.1 a step, in a second", moved);
        Check(std::fabs(speed / std::pow(0.9f, 100.0f) - 1.0f) < 1e-3f, ms, "0.9 times a step, in a second", speed);
    }
    // A scaled time in whole milliseconds: the original's up to 100 frames a second (also what it rounds away), above it as
    // much in a second as at 100.
    for (const float scale : {1.4f, 1.0f / 1.4f, 1.5f, 0.5f, 1.4f * 0.83f, 0.2f, 0.0f}) {
        const auto original = [&](float ms) { return static_cast<int>(ms * scale); };
        for (const int ms : {10, 11, 16, 17, 100, 2000}) {
            C_FrameStepTime time;
            bool same = true;
            for (int i = 0; i < 50; ++i) {
                time.Advance(ms);
                same = same && time.Of(original) == original(static_cast<float>(ms));
            }
            Check(same, ms, "a scaled time, the original's", scale);
        }
        for (const int ms : {1, 2, 3, 4, 5, 7, 9}) {
            C_FrameStepTime time;
            int sum = 0, elapsed = 0;
            for (; elapsed < 6300; elapsed += ms) {
                time.Advance(ms);
                sum += time.Of(original);
            }
            Check(sum == elapsed / 10 * original(10.0f), ms, "a scaled time, in 6.3 s", sum);
        }
        // 240 a second: 4 ms, now and then 5.
        C_FrameStepTime time;
        int sum = 0;
        for (int i = 0; i < 2400; ++i) {
            time.Advance(i % 6 == 5 ? 5 : 4);
            sum += time.Of(original);
        }
        Check(sum == 1000 * original(10.0f), 4, "a scaled time, in 10 s at 240 a second", sum);
    }
    // The clock's frames at the limit: 10 ms, now and then 9 and 11.
    C_FrameStepCounter counter;
    int steps = 0;
    for (int i = 0; i < 1000; ++i)
        steps += counter.Advance(i % 10 == 3 ? 9 : i % 10 == 4 ? 11 : 10);
    Check(steps >= 990, 10, "steps in 1000 frames of 9 to 11 ms", steps);

    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed != 0;
}

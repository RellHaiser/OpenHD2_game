// Test of LowLatency's frame pacing (ls3df/src/gfx/fixed/frame_pacer.cpp) on a made-up CPU and GPU: with the GPU at its
// limit, nearly as many frames as without waiting at all, and a delay from a frame's beginning to its picture near the
// least there can be; with time to spare, no waiting; and back to that within a few frames after the load changed.
#include <algorithm>
#include <cstdio>
#include <vector>

#include "gfx/fixed/frame_pacer.h"

using ls3d::gfx::fixed::FramePacer;

namespace {

int g_failed;

// What the pacer means to hand over early, and a little for what it cannot know: ms.
double Early(double gpu) { return 0.05 * gpu + 0.6; }

void Check(bool ok, const char *what)
{
    std::printf("%s: %s\n", what, ok ? "ok" : "FAILED");
    if (!ok)
        ++g_failed;
}

struct S_result {
    double frame;       // ms a frame
    double delay;       // ms from a frame's beginning to its picture
    double worst;       // the longest delay
    double spread;      // ms between the frames handed over soonest and latest before the GPU was done
};

// `frames` frames from `first` on; the CPU takes `cpu` ms, the GPU `gpu` and up to a tenth more or less, a frame lasts
// `limit` at least. `mode`: 0 waits for the frame before only (frames overlap), 1 for each frame itself, 2 paces.
struct C_Machine {
    FramePacer pacer;
    double begun = 1000, drawnBefore = 0;
    unsigned seed = 1;

    static FramePacer::Clock::time_point At(double ms)
    {
        return FramePacer::Clock::time_point(
            std::chrono::duration_cast<FramePacer::Clock::duration>(std::chrono::duration<double, std::milli>(ms)));
    }
    S_result Run(int mode, int frames, double cpu, double gpu, double limit)
    {
        S_result r = {};
        const double start = begun;
        double soonest = -1e9, latest = 1e9;
        for (int i = 0; i < frames; ++i) {
            seed = seed * 1103515245u + 12345u;
            const double vary = 0.9 + 0.2 * ((seed >> 16) & 0x7fff) / 32767.0;
            const double handed = begun + cpu, before = std::max(handed, drawnBefore), drawn = before + gpu * vary;
            double next = before;
            if (mode == 1)
                next = drawn;
            if (mode == 2) {
                const double until = std::chrono::duration<double, std::milli>(pacer.Until(At(handed), At(drawnBefore) - At(handed)).time_since_epoch()).count();
                next = std::max(before, std::min(until, drawn));
                if (drawn <= until && drawn > before)
                    pacer.Drawn(At(drawn));
            }
            r.delay += (drawn - begun) / frames;
            r.worst = std::max(r.worst, drawn - begun);
            soonest = std::max(soonest, drawnBefore - handed);
            latest = std::min(latest, drawnBefore - handed);
            pacer.Begin(At(next));      // (the frame limit's sleep comes after it, as in the game)
            begun = std::max(next, begun + limit);
            drawnBefore = drawn;
        }
        r.frame = (begun - start) / frames;
        r.spread = soonest - latest;
        return r;
    }
};

}  // namespace

int main()
{
    for (const double gpu : {4.4, 15.0}) {
        S_result r[3];
        for (int mode = 0; mode < 3; ++mode) {
            C_Machine m;
            m.Run(mode, 100, 1.3, gpu, 4.0);
            r[mode] = m.Run(mode, 2000, 1.3, gpu, 4.0);
            std::printf("GPU %.1f ms, mode %d: %.2f ms a frame, delay %.2f, longest %.2f\n", gpu, mode, r[mode].frame, r[mode].delay, r[mode].worst);
        }
        Check(r[2].frame < r[0].frame * 1.01, "at the GPU's limit: at most 1 % fewer frames than overlapping");
        Check(r[2].delay < r[1].delay + Early(gpu), "at the GPU's limit: hardly more delay than waiting for each frame");
        Check(r[2].delay < r[0].delay - 0.5 * gpu, "at the GPU's limit: far less delay than overlapping");
        // (The frames themselves differ by a fifth, and what is thought of them by a little.)
        Check(r[2].spread < 0.3 * gpu, "at the GPU's limit: settled, not swinging");
    }
    {
        C_Machine m;
        const S_result r = m.Run(2, 1000, 1.3, 2.0, 10.0);
        Check(r.frame < 10.01 && r.delay < 3.6, "time to spare: every frame, and no delay but the work");
    }
    {
        C_Machine m;
        m.Run(2, 500, 1.3, 4.4, 4.0);
        m.Run(2, 10, 1.3, 15.0, 4.0);
        const S_result heavy = m.Run(2, 20, 1.3, 15.0, 4.0);
        Check(heavy.delay < 1.3 + 15.0 * 1.2 + 0.5, "ten frames after the load grew: the delay is back");
        m.Run(2, 10, 1.3, 4.4, 4.0);
        const S_result light = m.Run(2, 20, 1.3, 4.4, 4.0);
        Check(light.frame < 4.4 * 1.06, "ten frames after it fell: the frames are back");
    }
    {
        C_Machine m;
        m.Run(2, 500, 1.3, 4.4, 4.0);
        m.Run(2, 1, 1.3, 1000.0, 4.0);
        m.Run(2, 1, 1.3, 4.4, 4.0);
        const S_result after = m.Run(2, 10, 1.3, 4.4, 4.0);
        Check(after.frame < 4.4 * 1.05 && after.delay < 1.3 + 4.4 + 2 * Early(4.4), "one frame of a second: the next ones as before");
    }
    {
        C_Machine m;
        m.Run(2, 500, 1.3, 4.2, 4.2);
        const S_result r = m.Run(2, 2000, 1.3, 4.2, 4.2);
        std::printf("GPU 4.2 ms, limit 4.2 ms: %.2f ms a frame, delay %.2f\n", r.frame, r.delay);
        Check(r.frame < 4.2 * 1.02 && r.delay < 1.3 + 4.2 + 2 * Early(4.2), "the limit and the GPU alike: every frame, and little delay");
    }
    std::printf(g_failed ? "%d FAILED\n" : "all ok\n", g_failed);
    return g_failed ? 1 : 0;
}

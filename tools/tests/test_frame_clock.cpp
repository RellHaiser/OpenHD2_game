// The main loop's clock (game/frame_clock.h) on made-up times: the game's time keeps up with the real one at any frame
// rate, and the frame limit holds its rate although every wait ends late.
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

#include "game/frame_clock.h"

namespace {

int g_failed;

void Check(bool ok, const char *what, double value)
{
    std::printf("%s %s: %.3f\n", ok ? "ok    " : "FAILED", what, value);
    g_failed += !ok;
}

struct S_result {
    int64_t real;       // microseconds
    int64_t game;       // milliseconds
    int frames;
    uint32_t shortest, longest;
};

// `frames` frames that take `work` microseconds, held to `minMicros`; each wait ends `late` (+ 0 to `spread`) after its time.
S_result Run(int frames, int64_t work, int64_t minMicros, int64_t late, int spread)
{
    C_FrameClock clock;
    int64_t now = 5000000000;   // (past 32 bits)
    clock.StartFrame(now, now, false);
    clock.Advance(now, 100);
    const int64_t start = now;
    S_result r = {0, 0, frames, 1000, 0};
    std::srand(1);
    for (int i = 0; i < frames; ++i) {
        now += work;
        const int64_t due = clock.Due(minMicros);
        const bool wait = now < due;
        if (wait)
            now = due + late + (spread ? std::rand() % spread : 0);
        clock.StartFrame(now, due, wait);
        const uint32_t ms = clock.Advance(now, 100);
        r.game += ms;
        r.shortest = ms < r.shortest ? ms : r.shortest;
        r.longest = ms > r.longest ? ms : r.longest;
    }
    r.real = now - start;
    return r;
}

} // namespace

int main()
{
    // Rates with a rest of a millisecond in each frame. The original dropped it: 4 % slow at 60 a second, 14 % at 144.
    for (const int rate : {30, 60, 75, 90, 144, 165, 240, 999}) {
        const S_result r = Run(20000, 1000000 / rate, 0, 0, 0);
        char what[64];
        std::snprintf(what, sizeof what, "%d a second: game ms - real ms", rate);
        const double off = static_cast<double>(r.game) - static_cast<double>(r.real) / 1000.0;
        Check(off > -1.001 && off < 1.001, what, off);
        Check(r.shortest >= 1 && r.longest - r.shortest <= 1, "  longest - shortest frame", r.longest - r.shortest);
    }

    // The limit: 100 a second although each wait is 0.4 to 0.9 ms late, and the clock right.
    S_result r = Run(20000, 3000, 10000, 400, 500);
    Check(r.real / 1e6 > 199.9 && r.real / 1e6 < 200.1, "limit 100: seconds for 20000 frames", r.real / 1e6);
    Check(std::llabs(r.game - r.real / 1000) <= 1, "  game ms - real ms", static_cast<double>(r.game - r.real / 1000));
    Check(r.shortest >= 9 && r.longest <= 11, "  shortest frame, ms", r.shortest);

    // The same with waits that end up to 1 ms early or late.
    r = Run(20000, 3000, 10000, -1000, 2000);
    Check(r.real / 1e6 > 199.9 && r.real / 1e6 < 200.1, "early waits: seconds for 20000 frames", r.real / 1e6);
    Check(std::llabs(r.game - r.real / 1000) <= 1, "  game ms - real ms", static_cast<double>(r.game - r.real / 1000));

    // Waits that end 5 ms late are not made up for.
    r = Run(1000, 3000, 10000, 5000, 0);
    Check(r.shortest == 15 && r.longest == 15, "late waits: shortest frame, ms", r.shortest);

    // The dedicated server at its highest rate, 1000 a second: a frame is never 0 ms, and the clock still right.
    r = Run(20000, 100, 1000, 0, 300);
    Check(r.shortest >= 1, "limit 1000: shortest frame, ms", r.shortest);
    Check(std::llabs(r.game - r.real / 1000) <= 1, "  game ms - real ms", static_cast<double>(r.game - r.real / 1000));

    // A long stop (a mission's loading) counts as the longest frame, and nothing of it is made up for after.
    C_FrameClock clock;
    int64_t now = 1000000;
    clock.StartFrame(now, now, false);
    clock.Advance(now, 100);
    now += 7300400;
    clock.StartFrame(now, clock.Due(10000), false);
    Check(clock.Advance(now, 100) == 100, "a 7.3 s stop: ms", 100);
    now += 10000;
    Check(clock.Due(10000) == now, "  the next frame's wait from the stop's end", 0);
    Check(clock.Advance(now, 100) == 10, "  the next frame: ms", 10);

    // The time jumps back: one frame of 1 ms, then as before.
    now = 5000;
    int64_t due = clock.Due(10000);
    clock.StartFrame(now, due, now < due);
    Check(clock.Advance(now, 100) == 1, "the time jumps back: ms", 1);
    now += 10000;
    due = clock.Due(10000);
    Check(due == now, "  the next frame's wait from there", static_cast<double>(due - now));
    clock.StartFrame(now, due, false);
    const uint32_t ms = clock.Advance(now, 100);
    Check(ms == 9 || ms == 10, "  the next frame: ms", ms);

    // The counter after 60 days: 10 MHz (Windows), 1 GHz (elsewhere), 24 MHz.
    for (const uint64_t frequency : {10000000ull, 1000000000ull, 24000000ull}) {
        const uint64_t seconds = 60 * 86400;
        Check(CounterMicroseconds(seconds * frequency + frequency / 4, frequency) == seconds * 1000000 + 250000,
              "60 days of a counter of (Hz)", static_cast<double>(frequency));
    }

    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed != 0;
}

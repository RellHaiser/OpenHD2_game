// Shots between the ticks (game/shot_timing.h): as many as the delay says at every frame rate, and the server's check.
#include <cstdio>
#include <initializer_list>

#include "game/shot_timing.h"

namespace {

int g_failed;

void Check(bool ok, const char *what, int delay, int frame, int value)
{
    std::printf("%s %s, delay %d ms, frames of %d ms: %d\n", ok ? "ok    " : "FAILED", what, delay, frame, value);
    g_failed += !ok;
}

struct S_Gun {
    explicit S_Gun(int ms) : delay(ms) {}
    // As the game's shooters do it: the shots of a frame.
    int Hold(uint32_t now)
    {
        int shots = 0;
        while (shots < MAX_SHOTS_A_FRAME && trigger.Pull(now, due)) {
            due = trigger.Next(due, delay);
            ++shots;
        }
        return shots;
    }
    C_ShotTrigger trigger;
    uint32_t due = 0;
    int delay;
};

} // namespace

int main()
{
    for (const int delay : {100, 200, 1400, 0, -5})
        Check(!IsFineDelay(delay) && WholeTicksDelay(delay) == delay, "whole ticks", delay, 0, WholeTicksDelay(delay));
    Check(IsFineDelay(75) && WholeTicksDelay(75) == 100, "rounded up", 75, 0, WholeTicksDelay(75));
    Check(IsFineDelay(133) && WholeTicksDelay(133) == 200, "rounded up", 133, 0, WholeTicksDelay(133));

    // Ten seconds of fire, from a time when the weapon has long been ready.
    for (const int delay : {25, 50, 75, 90, 133, 461}) {
        for (const int frame : {1, 4, 7, 16, 33, 50, 99}) {
            S_Gun gun(delay);
            int shots = 0, most = 0;
            for (uint32_t now = 5000; now < 15000; now += static_cast<uint32_t>(frame)) {
                const int fired = gun.Hold(now);
                shots += fired;
                most = fired > most ? fired : most;
            }
            const int expected = 10000 / delay;
            Check(shots >= expected - 1 && shots <= expected + 1, "shots in 10 s", delay, frame, shots);
            Check(most <= (frame + delay - 1) / delay, "the most in a frame", delay, frame, most);
        }
    }
    // Single shots, each long after the weapon is ready, make up no time: the next one waits the whole delay.
    {
        S_Gun gun(75);
        gun.Hold(1000);
        gun.Hold(1140);
        Check(gun.due == 1215, "due after a pause", 75, 0, static_cast<int>(gun.due));
    }
    // A frame that takes for ever brings no salvo.
    {
        S_Gun gun(50);
        for (uint32_t now = 1000; now < 1100; now += 10)
            gun.Hold(now);
        const int shots = gun.Hold(6000);
        Check(shots == 1, "shots after 5 s without a frame", 50, 0, shots);
    }

    // The server: a client that keeps to the delay is never refused, also when its shots come in heaps.
    for (const int delay : {50, 75, 133, 461, 1450}) {
        for (const int heap : {1, 16, 300, 900}) {
            C_ShotLimit limit;
            int refused = 0;
            for (uint32_t sent = 3000; sent < 63000; sent += static_cast<uint32_t>(delay)) {
                const uint32_t came = (sent + static_cast<uint32_t>(heap) - 1) / static_cast<uint32_t>(heap) * static_cast<uint32_t>(heap);
                refused += !limit.Allow(came, delay, delay / SHOT_TICK_MS);
            }
            Check(refused == 0, "refused of an honest client", delay, heap, refused);
        }
        // One that fires every 10 ms gets no more than the delay allows, and the reserve.
        C_ShotLimit limit;
        int fired = 0;
        for (uint32_t now = 3000; now < 63000; now += 10)
            fired += limit.Allow(now, delay, delay / SHOT_TICK_MS);
        Check(fired <= 61000 / delay + 1, "shots of a cheat in 60 s", delay, 10, fired);
    }
    {
        C_ShotLimit limit;
        Check(!limit.Allow(5000, 1450, 5), "a too short interval refused", 1450, 0, 0);
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}

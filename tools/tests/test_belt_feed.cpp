// A belt or strip going through its gun (game/belt_feed.h): the rounds that are fired, how it moves on, several barrels.
#include <cmath>
#include <cstdio>

#include "game/belt_feed.h"

namespace {

int g_failed;

void Check(bool ok, const char *what, double value)
{
    std::printf("%s %s: %g\n", ok ? "ok    " : "FAILED", what, value);
    g_failed += !ok;
}

} // namespace

int main()
{
    // A strip of 20, one shot after another at 133 ms, at several frame rates.
    for (const int frame : {1, 3, 7, 16, 33, 100}) {
        C_BeltFeed feed;
        feed.Start(20);
        feed.Update(20, false, frame, BELT_STEP_MS);
        bool steady = feed.GetFed() == 0.0f && feed.IsThere() && !feed.IsFired(0), arrived = true;
        for (int left = 19; left >= 0; --left) {
            const float before = feed.GetFed();
            float last = before;
            for (int ms = 0; ms < 133; ms += frame) {
                feed.Update(left, false, frame, BELT_STEP_MS);
                steady = steady && feed.GetFed() >= last && feed.GetFed() <= static_cast<float>(20 - left);
                last = feed.GetFed();
                // No jump, unless the frame is as long as the step.
                if (ms == 0 && frame < 40)
                    steady = steady && std::fabs(last - before - static_cast<float>(frame) / BELT_STEP_MS) < 1e-4f;
            }
            arrived = arrived && feed.GetFed() == static_cast<float>(20 - left);
            arrived = arrived && feed.IsFired(19 - left) && !feed.IsFired(20 - left);
        }
        Check(steady, "moves steadily, frames of ms", frame);
        Check(arrived, "a round on after each shot, frames of ms", frame);
        Check(feed.GetFired() == 20 && feed.IsThere(), "empty, but still in the gun", feed.GetFired());

        // Reloading: nothing there, then a full one at its start.
        feed.Update(20, true, frame, BELT_STEP_MS);
        Check(!feed.IsThere(), "gone while reloading", 0);
        feed.Update(20, false, frame, BELT_STEP_MS);
        Check(feed.IsThere() && feed.GetFed() == 0.0f && feed.GetFired() == 0, "full after it", feed.GetFed());
    }

    C_BeltFeed feed;
    // A saved game's half strip is where it was at once; so is one that has more rounds than before, or far fewer.
    feed.Start(20);
    feed.Update(8, false, 16, BELT_STEP_MS);
    Check(feed.GetFed() == 12.0f, "a loaded game", feed.GetFed());
    feed.Update(11, false, 16, BELT_STEP_MS);
    Check(feed.GetFed() == 9.0f, "more rounds again", feed.GetFed());
    feed.Update(2, false, 16, BELT_STEP_MS);
    Check(feed.GetFed() == 18.0f, "far behind", feed.GetFed());
    // Three shots in one frame take no longer than one.
    feed.Start(20);
    feed.Update(20, false, 16, BELT_STEP_MS);
    for (int ms = 0; ms < 200; ms += 20)
        feed.Update(17, false, 20, BELT_STEP_MS);
    Check(feed.GetFed() == 3.0f, "three shots in a frame", feed.GetFed());
    // More rounds than it holds, or fewer than none.
    feed.Update(50, false, 16, BELT_STEP_MS);
    Check(feed.GetFired() == 0, "no more than full", feed.GetFired());
    feed.Update(-3, false, 16, BELT_STEP_MS);
    Check(feed.GetFired() == 20, "no less than empty", feed.GetFired());
    // No time between two shots: it is there at once.
    feed.Start(20);
    feed.Update(20, false, 16, 0.0f);
    feed.Update(19, false, 16, 0.0f);
    Check(feed.GetFed() == 1.0f, "no time for a step", feed.GetFed());

    // Several barrels: every shot takes a round from the barrel whose turn it is, and together they have them all.
    for (int barrels = 1; barrels <= 4; ++barrels) {
        for (const int capacity : {250, 75, 1}) {
            bool right = true;
            for (int first = 0; first < barrels; ++first) {
                int next = first;
                for (int left = capacity; left > 0; --left) {
                    int sum = 0;
                    for (int barrel = 0; barrel < barrels; ++barrel) {
                        const int now = BarrelRounds(left, barrel, barrels, next);
                        const int then = BarrelRounds(left - 1, barrel, barrels, (next + 1) % barrels);
                        right = right && now - then == (barrel == next ? 1 : 0);
                        sum += now;
                    }
                    right = right && sum == left;
                    next = (next + 1) % barrels;
                }
                for (int barrel = 0; barrel < barrels; ++barrel)
                    right = right && BarrelRounds(0, barrel, barrels, next) == 0;
            }
            Check(right, "barrels in turn, rounds", capacity);
        }
    }

    Check(FrameProperty("strip=strip_breda37,pitch=0.015", "strip") == "strip_breda37", "a property", 0);
    Check(FrameProperty("strip=strip_breda37,pitch=0.015", "pitch") == "0.015", "the last one", 0);
    Check(FrameProperty("matid12, pitch=1\r\nstrip=a", "strip") == "a", "after others", 0);
    Check(FrameProperty("oldstrip=x,strip", "strip").empty(), "only the whole name", 0);
    Check(FrameProperty("", "strip").empty(), "no properties", 0);

    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}

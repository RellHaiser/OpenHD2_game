// The main loop's clock and its frame limit (LimitFrameTime, game/app.cpp): the arithmetic only, on times in microseconds
// that the caller reads. The game advances in whole milliseconds, once a frame.
#pragma once

#include <cstdint>

class C_FrameClock {
public:
    // The time the next frame may start at, `minMicros` after the one before; `now` or earlier: no wait.
    int64_t Due(int64_t minMicros) const { return m_frameStart + minMicros; }

    // A frame starts at `now`, after the wait for `due` if there was one.
    void StartFrame(int64_t now, int64_t due, bool waited)
    {
        // A wait ends a little late, or early on a timer of whole milliseconds. The next frame is counted from when this one
        // was due, so that this does not add up; not after a long delay, nor when the frame itself took longer: the frames
        // after it are not hurried.
        const int64_t late = now - due;
        m_frameStart = waited && late > -MAX_LATE && late < MAX_LATE ? due : now;
    }

    // The whole milliseconds since the last call, `maxMs` at most (what is above that is dropped, as in the original). The
    // rest of a millisecond counts for the next frame. Never 0: the game divides by it. A millisecond given too early is
    // taken from the next frame.
    uint32_t Advance(int64_t now, uint32_t maxMs)
    {
        const int64_t elapsedMs = (now - m_counted) / 1000;
        if (elapsedMs > maxMs) {
            m_counted = now;
            return maxMs;
        }
        const uint32_t ms = elapsedMs > 0 ? static_cast<uint32_t>(elapsedMs) : 1;
        m_counted += static_cast<int64_t>(ms) * 1000;
        return ms;
    }

private:
    static constexpr int64_t MAX_LATE = 2000;

    int64_t m_frameStart = 0;
    int64_t m_counted = 0;      // the time up to which the game was given its milliseconds
};

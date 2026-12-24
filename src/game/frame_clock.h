// The main loop's clock and its frame limit (LimitFrameTime, game/app.cpp): the arithmetic only, on times in microseconds
// that the caller reads. The game advances in whole milliseconds, once a frame.
#pragma once

#include <cstdint>

// A counter's microseconds. (Not counter * 1000000 / frequency: that passes 64 bits after 21 days of a 10 MHz counter, and
// after 5 hours of the nanoseconds the other systems count, and starts from 0 again.)
constexpr uint64_t CounterMicroseconds(uint64_t counter, uint64_t frequency)
{
    return counter / frequency * 1000000 + counter % frequency * 1000000 / frequency;
}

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
        if (now < m_counted - static_cast<int64_t>(maxMs) * 1000)
            m_counted = now;    // (the time jumped back: counted from there)
        const int64_t elapsedMs = (now - m_counted) / 1000;
        if (elapsedMs > maxMs) {
            m_counted = now;
            return maxMs;
        }
        const uint32_t ms = elapsedMs > 0 ? static_cast<uint32_t>(elapsedMs) : 1;
        m_counted += static_cast<int64_t>(ms) * 1000;
        return ms;
    }

    // The original's way to count, for the 1.12-compatible build's network games (game/compat_112.h): the whole
    // milliseconds since the last frame's start, the rest dropped, and a frame that was held counted as `minMs` although
    // the wait ends later. So the game runs a few per cent slow, as the original's players' do.
    uint32_t OriginalElapsed(int64_t now) const
    {
        return now > m_frameStart ? static_cast<uint32_t>((now - m_frameStart) / 1000) : 0;
    }
    // A frame starts at `now`, after the wait if `elapsedMs` was under `minMs`.
    uint32_t OriginalAdvance(int64_t now, uint32_t elapsedMs, uint32_t minMs, uint32_t maxMs)
    {
        m_frameStart = m_counted = now;     // (both, so that a change between the two ways makes up for nothing)
        return elapsedMs < minMs ? minMs : elapsedMs > maxMs ? maxMs : elapsedMs;
    }

private:
    static constexpr int64_t MAX_LATE = 2000;

    int64_t m_frameStart = 0;
    int64_t m_counted = 0;      // the time up to which the game was given its milliseconds
};

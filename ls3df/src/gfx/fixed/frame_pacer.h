// (Port enhancement, LS3DF.ini LowLatency) When the next frame may begin, so that the GPU is given it just as it has drawn
// the last one: begun sooner, the frame waits for the GPU with its input getting older; begun later, the GPU has nothing
// to draw and frames are lost.
//
// No clock of the GPU's is needed. When a frame is ready, the renderer sees whether the GPU is still drawing the one before,
// and for how long: that tells when that one was done, and so how long it took. This frame will be done as much later; the
// next one begins the CPU's part of a frame, and a moment to spare, before then.
#pragma once

#include <chrono>

namespace ls3d::gfx::fixed {

class FramePacer {
public:
    using Clock = std::chrono::steady_clock;

    // A frame was ready for the GPU at `ready`, `early` before the GPU was done with the frame before it (0: it was
    // already). Until when to wait for this frame's own drawing, at most, before the next is begun.
    Clock::time_point Until(Clock::time_point ready, Clock::duration early);
    // The frame was seen to be drawn at `now`, before that time was up.
    void Drawn(Clock::time_point now) { m_drawn = now; }
    // The waits are over, the next frame begins.
    void Begin(Clock::time_point now) { m_started = now; }
    // When the frame just handed over began.
    Clock::time_point Started() const { return m_started; }

private:
    using Ms = std::chrono::duration<double, std::milli>;

    // What the GPU may still have to draw when it gets the next frame: a share of its time, which varies from frame to
    // frame, and a fixed part, for the CPU's, which varies by some tenths of a millisecond.
    static constexpr double kSpare = 0.05;
    static constexpr double kSpareMs = 0.5;
    static constexpr double kLongest = 100.0;   // ms; a longer frame (loading, a stopped game) says nothing of the next

    Clock::time_point m_started, m_ready, m_drawn;
    double m_early = 0;     // ms, the last frame's
    double m_cpu = 0;       // ms from a frame's beginning until it is ready (smoothed), the frame limit's sleep included:
                            // where that takes the time to spare, there is less to wait here
    double m_gpu = 0;       // ms the GPU takes for a frame (smoothed)
};

}  // namespace ls3d::gfx::fixed

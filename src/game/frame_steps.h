// What the original does once a frame, whatever the frame's length. It never drew more than 100 frames a second, so a step
// is a frame of 10 ms or more: below 100 frames a second these are the original's, above it they go at the pace of 100.
// (At a limit of 100 the frames are 9 to 11 ms: the pace is the original's on average.)
#pragma once

constexpr int FRAME_STEP_MS = 10;

// The part of a step that a frame of `timeDelta` ms is, 1 at most.
inline float FrameStepPart(int timeDelta)
{
    return timeDelta >= FRAME_STEP_MS ? 1.0f : static_cast<float>(timeDelta) / static_cast<float>(FRAME_STEP_MS);
}

// For what counts frames.
class C_FrameStepCounter {
public:
    // A frame of `timeDelta` ms: true when it completes a step. Never more than one step a frame, as in the original.
    bool Advance(int timeDelta)
    {
        m_ms += timeDelta < FRAME_STEP_MS ? timeDelta : FRAME_STEP_MS;
        if (m_ms < FRAME_STEP_MS)
            return false;
        m_ms -= FRAME_STEP_MS;
        return true;
    }

private:
    int m_ms = 0;
};

// For what plays at a multiple of the time, in whole milliseconds a frame: 14 of 10 ms at 1.4 times, but only 5 of 4 ms.
// A frame shorter than a step gets its share of what a step gives, with nothing lost to the rounding.
class C_FrameStepTime {
public:
    // A frame of `timeDelta` ms; Of is asked after it.
    void Advance(int timeDelta)
    {
        m_from = m_to % FRAME_STEP_MS;
        m_to = m_from + timeDelta;
    }
    // The frame's milliseconds by `original`, the original's formula: float ms -> int.
    template <typename F>
    int Of(F original) const
    {
        const int timeDelta = m_to - m_from;
        if (timeDelta >= FRAME_STEP_MS || timeDelta <= 0)
            return original(static_cast<float>(timeDelta));
        const int step = original(static_cast<float>(FRAME_STEP_MS));
        return m_to * step / FRAME_STEP_MS - m_from * step / FRAME_STEP_MS;
    }

private:
    int m_from = 0, m_to = 0;   // the frame's start and end, from the start of a step
};

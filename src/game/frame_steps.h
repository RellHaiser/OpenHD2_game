// What the original does once a frame, whatever the frame's length. It never drew more than 100 frames a second, so a step
// is a frame of 10 ms or more: up to 100 frames a second these are the original's, above it they go at the pace of 100.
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

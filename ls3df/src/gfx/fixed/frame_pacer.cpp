// See frame_pacer.h.
#include "gfx/fixed/frame_pacer.h"

#include <algorithm>

namespace ls3d::gfx::fixed {

FramePacer::Clock::time_point FramePacer::Until(Clock::time_point ready, Clock::duration early)
{
    const double ahead = std::max(0.0, Ms(early).count());
    const double cpu = Ms(ready - m_started).count();
    if (cpu <= kLongest)
        m_cpu += 0.1 * (cpu - m_cpu);
    // The last frame's time on the GPU, which began it when it was ready or, if later, when the one before was done:
    // until it was done now, or was seen to be. Else it was done some time before now: that long at most.
    const double since = Ms(ready - m_ready).count() - m_early;
    if (since <= kLongest) {
        double gpu = since + ahead;
        if (ahead <= 0)
            gpu = m_drawn > m_ready ? Ms(m_drawn - m_ready).count() - m_early : std::min(m_gpu, since);
        m_gpu += 0.25 * (std::max(0.0, gpu) - m_gpu);
    }
    m_ready = ready;
    m_early = ahead;
    m_drawn = {};
    return ready + std::chrono::duration_cast<Clock::duration>(Ms(ahead + m_gpu - m_cpu - kSpare * m_gpu - kSpareMs));
}

}  // namespace ls3d::gfx::fixed

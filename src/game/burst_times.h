// (Port) How long a soldier of the computer fires and pauses, by the distance to his target (items.toml): each of the two
// has a value (ms) near and one far, and between the two distances (m) one in between.
#pragma once

struct S_BurstTimes {
    int burst, burstSpread, pause, pauseSpread;         // ms; -1: the fire order's own
};

inline S_BurstTimes BurstTimesAt(float distance2, const int (&burst)[2], const float (&burstRange)[2],
                                 const int (&pause)[2], const float (&pauseRange)[2])
{
    // (The original's sums, whose results are rounded down; the burst's runs from far to near.)
    S_BurstTimes times = {-1, -1, -1, -1};
    if (burst[0] != -1) {
        const float near2 = burstRange[0] * burstRange[0];
        const float far2 = burstRange[1] * burstRange[1];
        if (distance2 <= near2) {
            times.burst = burst[0];
        } else if (far2 <= distance2) {
            times.burst = burst[1];
        } else {
            const float x = (distance2 - near2) / (far2 - near2);
            times.burst = static_cast<int>((1.0f - x) * static_cast<float>(burst[0] - burst[1]) + static_cast<float>(burst[1]));
        }
        times.burstSpread = static_cast<int>(static_cast<float>(times.burst) * 0.1f);
    }
    if (pause[0] != -1) {
        const float near2 = pauseRange[0] * pauseRange[0];
        const float far2 = pauseRange[1] * pauseRange[1];
        if (distance2 <= near2) {
            times.pause = pause[0];
        } else if (far2 <= distance2) {
            times.pause = pause[1];
        } else {
            const float x = (distance2 - near2) / (far2 - near2);
            times.pause = static_cast<int>(x * static_cast<float>(pause[1] - pause[0]) + static_cast<float>(pause[0]));
        }
        times.pauseSpread = static_cast<int>(static_cast<float>(times.pause) * 0.1f);
    }
    return times;
}

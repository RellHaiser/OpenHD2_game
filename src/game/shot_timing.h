// (Port) Shots between the game's ticks. The original fires on its 100 ms ticks (but for a network client's own player,
// who fires in his frames), so an attack_delay counts as the next multiple of 100: nothing fires faster than 600 rounds a
// minute, and 133 ms are 200. A weapon whose delay is no multiple of 100, a "fine" one, fires between the ticks instead,
// as often as its delay says. Only the trigger is asked more often: bullets, the AI and the rest keep to the ticks. The
// original's weapons all have multiples of 100, and fire as they always did.
//
// The times are GetShotTime()'s (game/game.h): the mission's, with the part of a tick that has gone by.
#pragma once

#include <cstdint>

constexpr int SHOT_TICK_MS = 100;                       // the server's tick, and the unit of a shot interval that is sent
constexpr int MAX_SHOTS_A_FRAME = 4;                    // of one weapon, when the frames are longer than its delay

inline bool IsFineDelay(int delay)
{
    return delay > 0 && delay % SHOT_TICK_MS != 0;
}

// The delay as the original counts it.
inline int WholeTicksDelay(int delay)
{
    return IsFineDelay(delay) ? (delay / SHOT_TICK_MS + 1) * SHOT_TICK_MS : delay;
}

// A fine weapon's trigger. A shot comes in the first frame after it is due, so it is late by a part of a frame; the next
// one is due a delay after this one should have come, or 75 ms would be 83 at 60 frames a second. That is only so while
// the trigger is held, so in frames of 100 ms at the most: after a pause the delay counts from the shot.
class C_ShotTrigger {
public:
    // The trigger is held at `now`: true when the shot that is due at `due` can go.
    bool Pull(uint32_t now, uint32_t due)
    {
        if (!m_pulled || now != m_lastPull) {
            const int gap = static_cast<int>(now - m_lastPull);
            m_waited = m_pulled && gap > 0 && gap <= SHOT_TICK_MS && static_cast<int>(m_lastPull - due) < 0;
            m_lastPull = now;
            m_pulled = true;
        }
        return static_cast<int>(now - due) >= 0;
    }
    // When the shot after the one just fired is due. (Of the same Pull, for several shots in a frame.)
    uint32_t Next(uint32_t due, int delay) const
    {
        return m_waited && static_cast<int>(m_lastPull - due) >= 0 ? due + static_cast<uint32_t>(delay)
                                                                   : m_lastPull + static_cast<uint32_t>(delay);
    }

private:
    uint32_t m_lastPull = 0;
    bool m_pulled = false;
    bool m_waited = false;                              // held already before the shot was due
};

// The server's check of a client's fine weapon. A client sends the time between its shots in whole 100 ms, which says too
// little about these, so they are counted as they come: no more than the delay allows, with a second's worth in reserve
// since a connection that falters brings several at once.
class C_ShotLimit {
public:
    // A shot that came at `now`, `interval` the client's own word (in 100 ms, rounded down): false to refuse it.
    bool Allow(uint32_t now, int delay, int interval)
    {
        if ((interval + 1) * SHOT_TICK_MS + INTERVAL_SLACK_MS < delay)
            return false;
        if (!m_started || static_cast<int>(now - m_next) > RESERVE_MS || static_cast<int>(m_next - now) > delay)
            m_next = now - RESERVE_MS;
        m_started = true;
        if (static_cast<int>(now - m_next) < 0)
            return false;
        m_next += static_cast<uint32_t>(delay);
        return true;
    }

private:
    static constexpr int RESERVE_MS = 1000;
    static constexpr int INTERVAL_SLACK_MS = 200;       // a shot can be late, and the next one on time
    uint32_t m_next = 0;
    bool m_started = false;
};

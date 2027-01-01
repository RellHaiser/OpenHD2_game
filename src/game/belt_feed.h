// (Port) How far a gun's belt or strip has gone through it, from the rounds that are left. Without the engine, so that
// tools/tests/test_belt_feed.cpp can have it; game/weapon_strip.h moves the models by it.
#pragma once

#include <algorithm>
#include <cstring>
#include <string>

// A shot moves the belt on by a round within this time, or within the gun's own time between two shots when that is shorter.
constexpr float BELT_STEP_MS = 80.0f;
// Farther behind than that it does not move there but is there: rounds that a loaded game or the server has set.
constexpr float BELT_MAX_BEHIND = 4.0f;

// The share of barrel `barrel` of `rounds` that are fired by `barrels` barrels in turn, `next` being the next one.
inline int BarrelRounds(int rounds, int barrel, int barrels, int next)
{
    const int turn = ((barrel - next) % barrels + barrels) % barrels;
    return rounds <= turn ? 0 : (rounds - turn - 1) / barrels + 1;
}

class C_BeltFeed {
public:
    // A full belt of `capacity` rounds.
    void Start(int capacity)
    {
        m_capacity = capacity;
        m_fired = 0;
        m_fed = 0.0f;
        m_known = false;
        m_there = true;
    }

    // `left` rounds are left after `ms` more. While reloading there is no belt: the new one is there when the gun is ready.
    void Update(int left, bool reloading, int ms, float stepMs)
    {
        m_there = !reloading;
        if (reloading) {
            m_known = false;
            return;
        }
        m_fired = m_capacity - std::clamp(left, 0, m_capacity);
        const float behind = static_cast<float>(m_fired) - m_fed;
        if (!m_known || behind < 0.0f || behind > BELT_MAX_BEHIND || !(stepMs > 0.0f)) {
            m_fed = static_cast<float>(m_fired);
            m_known = true;
            return;
        }
        // (Several rounds behind, it has to go as many times as fast.)
        m_fed = std::min(static_cast<float>(m_fired),
                         m_fed + static_cast<float>(ms) / stepMs * std::max(behind, 1.0f));
    }

    bool IsThere() const { return m_there; }
    // Round `index` (0: the first) has been fired.
    bool IsFired(int index) const { return index < m_fired; }
    int GetFired() const { return m_fired; }
    // The rounds that the belt has moved on by.
    float GetFed() const { return m_fed; }

private:
    int m_capacity = 0;
    int m_fired = 0;
    float m_fed = 0.0f;
    bool m_known = false;                               // m_fed is the belt's, not that of the one before or none
    bool m_there = false;
};

// The value of `key` in a frame's properties ("<key>=<value>", separated by commas or white space), empty without it.
inline std::string FrameProperty(const char *props, const char *key)
{
    const char *const separators = ", \t\r\n";
    const std::size_t length = std::strlen(key);
    for (const char *at = props + std::strspn(props, separators); *at; at += std::strspn(at, separators)) {
        const std::size_t size = std::strcspn(at, separators);
        if (size > length && at[length] == '=' && std::strncmp(at, key, length) == 0)
            return std::string(at + length + 1, size - length - 1);
        at += size;
    }
    return std::string();
}

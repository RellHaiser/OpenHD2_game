// (Port) The free part of a gun's ammunition belt: a chain of cartridges between the gun and the box, which hangs by its
// weight. Without the engine, so that tools/tests/test_belt_chain.cpp can have it; game/weapon_belt.h moves the models by it.
//
// Each round is a rod with a point near either end. Its neighbours are a pitch away, and may roll about the rod but hardly
// fan out or slide along it: a belt rolls up, and does not bend to its side. Verlet integration in fixed steps, so that it
// moves alike at every frame rate; the links are kept by going over the chain several times a step, and its length by solving for all
// of it at once: pair by pair a long belt stretches under its weight.
//
// Round k is at (k - fed) pitches along the belt's way, 0 being the way's start in the gun. On the way the gun holds it, and
// behind the box's opening the box does; between them it is free. So with each shot one goes into the gun and the next comes
// out of the box, until the last has left that: then the end swings.
#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "ls3d/math.h"

constexpr float BELT_CHAIN_STEP = 1.0f / 240.0f;        // seconds
constexpr int BELT_CHAIN_PASSES = 8;
// None moves faster (metres a step): the links of a belt that is caught would throw it about.
constexpr float BELT_CHAIN_FASTEST = 2.5f * BELT_CHAIN_STEP;
// More than this in one frame is left out.
constexpr float BELT_CHAIN_MAX_TIME = 0.1f;
// How much of the turn between a round and its two neighbours goes in a step: a belt is a little stiff against being wound.
constexpr float BELT_CHAIN_UNWINDS = 0.02f;
// Slower than this (metres a step) for so many steps, and it rests until something moves it.
constexpr float BELT_CHAIN_STILL = 4e-6f;
constexpr int BELT_CHAIN_REST_STEPS = 60;
// Or it only creeps: no farther than this in so many steps.
constexpr float BELT_CHAIN_CREEP = 0.0003f;
constexpr int BELT_CHAIN_CREEP_STEPS = 240;
// Nor does it go on for longer than this when nothing has moved it.
constexpr int BELT_CHAIN_LAST_STEPS = 1440;
// Stretched by more than this part of its length (the shots alone do not), it draws more out of the box, at most so many metres
// a step.
constexpr float BELT_CHAIN_TAUT = 0.03f;
constexpr float BELT_CHAIN_DRAWN = 0.002f;
// Stretched by less than this, what it has drawn sinks back in: so many metres a step.
constexpr float BELT_CHAIN_SLACK = 0.02f;
constexpr float BELT_CHAIN_SINKS = 0.1f * BELT_CHAIN_STEP;
// Nor more in all than this part of the straight way: it lies in folds otherwise.
constexpr float BELT_CHAIN_MOST_DRAWN = 0.4f;
// Moved on by more rounds than this at once, it is another belt: a loaded game's, or one that the server has set.
constexpr float BELT_CHAIN_JUMP = 4.0f;
// A new belt finds its place in so many steps.
constexpr int BELT_CHAIN_SETTLE_STEPS = 360;
// C_GunBelt: drawn out or twisted for so long, it may be caught, and goes over to a new one in so long. If a new one would be no better, it
// is not asked again until the gun has turned by so much (radians) or moved by so many metres.
constexpr float GUN_BELT_CAUGHT = 1.0f;
constexpr float GUN_BELT_TWISTED = 0.75f;               // the cosine: a round that points farther from where it should
constexpr float GUN_BELT_TURNED_OVER = 0.0f;            // and then it waits for a quarter of that only
constexpr float GUN_BELT_CHANGE = 0.5f;
constexpr float GUN_BELT_TURNED = 0.05f;
constexpr float GUN_BELT_MOVED = 0.01f;
// The new one finds its place in so many frames, not all at once.
constexpr int GUN_BELT_FRAMES = 12;

struct S_BeltShape {
    float pitch = 0.0155f;
    float half = 0.035f;                                // from a round's middle to its points
    float thick = 0.006f;                               // a round's radius
    float roll = 0.7f;                                  // how far a round turns against the next one about its own axis
    float fan = 0.08f;                                  // and across it (radians)
};

// What the chain cannot pass through.
struct S_BeltCapsule {
    S_vector from, to;
    float radius;
};

// What holds the chain. The positions are in the chain's space: the world's axes, about any origin near by.
struct S_BeltEnds {
    std::vector<S_vector> way;                          // in the gun, from the round in the chamber to where the belt is free
    std::vector<S_vector> aheads;                       // where its bullets point at each of those (some do not tilt with the gun)
    S_vector ahead;                                     // and at the last one
    bool box = false;
    S_vector opening, boxUp, boxAhead;
    float slack = 1.0f;                                 // the free part is at least so many times as long as the straight way
    float fed = 0.0f;                                   // the rounds that the belt has moved on by
    int rounds = 0;                                     // on the whole belt
};

struct S_BeltRound {
    S_vector at;                                        // its middle
    S_vector ahead;                                     // where its bullet points
    S_vector out;                                       // along the belt, away from the gun
};

class C_BeltChain {
public:
    void Init(const S_BeltShape &shape) { m_shape = shape; m_nodes.clear(); m_set = false; }
    void SetObstacles(const std::vector<S_BeltCapsule> &capsules)
    {
        m_capsules.clear();
        for (const S_BeltCapsule &capsule : capsules) {
            const float reach = 0.5f * (capsule.to - capsule.from).Magnitude() + capsule.radius + m_shape.half + m_shape.thick;
            m_capsules.push_back({capsule, (capsule.from + capsule.to) * 0.5f, reach * reach});
        }
    }
    // Nothing falls below `y`.
    void SetFloor(float y) { m_floor = y; m_hasFloor = true; }
    void ClearFloor() { m_hasFloor = false; }

    // A new belt, at rest.
    void Reset(const S_BeltEnds &ends)
    {
        Begin(ends);
        Settle(ends, BELT_CHAIN_SETTLE_STEPS);
    }

    // The same in parts: Settle until it has had its steps.
    void Begin(const S_BeltEnds &ends)
    {
        m_now = m_last = ends;
        m_set = true;
        m_time = 0.0f;
        m_still = m_creeping = m_alone = 0;
        m_nodes.clear();
        m_then.clear();
        m_drawn = 0.0f;
        Measure(ends);
        m_first = FirstFree(ends);
        const int end = EndFree(ends);
        const S_vector edge = ends.way.back();
        const S_vector target = ends.box ? ends.opening : edge + S_vector(0.0f, -m_free, 0.0f);
        // (In a curve that leaves the gun and comes into the box as the belt does, so that it lies over the box's edge, not below it.)
        const S_vector after = edge + Out(ends) * (0.3f * m_free), before = target + ends.boxUp * (ends.box ? 0.5f * m_free : 0.0f);
        for (int k = m_first; k < end; ++k) {
            const float t = std::clamp(Beyond(ends, k) / m_free, 0.0f, 1.0f);
            S_Node node;
            const S_vector ahead = Unit(ends.ahead * (1.0f - t) + (ends.box ? ends.boxAhead : ends.ahead) * t, ends.ahead);
            const float u = 1.0f - t;
            const S_vector at = ends.box ? edge * (u * u * u) + after * (3.0f * u * u * t) + before * (3.0f * u * t * t) + target * (t * t * t)
                                         : edge * u + target * t;
            Place(node, at, ahead);
            m_nodes.push_back(node);
        }
    }

    void Settle(const S_BeltEnds &ends, int steps)
    {
        m_now = m_last = ends;
        for (int i = 0; i < steps; ++i) {
            Step(ends);
            // (Braked as much as lets it find its place the soonest: a pendulum as long as a belt, critically damped.)
            for (S_Node &node : m_nodes) {
                for (int j = 0; j < 2; ++j)
                    node.before[j] = node.before[j] + (node.at[j] - node.before[j]) * 0.05f;
            }
        }
        for (S_Node &node : m_nodes)
            node.before[0] = node.at[0], node.before[1] = node.at[1];
    }

    // `seconds` more, in which the ends moved from where they were to `ends`.
    void Update(const S_BeltEnds &ends, float seconds)
    {
        if (!m_set || ends.fed < m_now.fed - 0.001f || ends.fed > m_now.fed + BELT_CHAIN_JUMP ||
            ends.rounds != m_now.rounds || ends.way.size() != m_now.way.size()) {
            Reset(ends);
            return;
        }
        if (Moved(m_now, ends)) {
            m_still = m_creeping = m_alone = 0;
            m_then.clear();
        }
        m_last = m_now;
        m_now = ends;
        if (IsResting()) {
            m_time = 0.0f;
            return;
        }
        m_time += std::min(seconds, BELT_CHAIN_MAX_TIME);
        const int steps = static_cast<int>(m_time / BELT_CHAIN_STEP);
        m_time -= static_cast<float>(steps) * BELT_CHAIN_STEP;
        for (int i = 1; i <= steps; ++i)
            Step(Between(m_last, m_now, static_cast<float>(i) / static_cast<float>(steps)));
    }

    // The space goes along with a vehicle, which has become faster by `by` (metres a second): the free part has not.
    void Push(const S_vector &by)
    {
        m_still = m_creeping = m_alone = 0;
        m_then.clear();
        for (S_Node &node : m_nodes) {
            for (S_vector &before : node.before)
                before += by * BELT_CHAIN_STEP;
        }
    }

    bool IsResting() const { return m_still >= BELT_CHAIN_REST_STEPS; }
    // Some of the belt is still in the box.
    bool IsInBox() const { return m_now.box && Beyond(m_now, m_now.rounds - 1) >= m_free; }
    // Of the free part.
    float GetFreeLength() const { return m_free; }
    float GetDrawn() const { return m_drawn; }
    // The least cosine between a round and where the gun and the box point it.
    float GetStraightness() const
    {
        float least = 1.0f;
        for (std::size_t i = 0; i < m_nodes.size(); ++i) {
            const float part = static_cast<float>(i + 1) / static_cast<float>(m_nodes.size() + 1);
            const S_vector there = Unit(m_now.ahead * (1.0f - part) + m_now.boxAhead * part, m_now.ahead);
            least = std::min(least, Unit(m_nodes[i].at[1] - m_nodes[i].at[0], there).Dot(there));
        }
        return least;
    }
    float GetPitch() const { return m_shape.pitch; }

    // The rounds in view, from the one in the gun that is fired next: those on the way and the free ones. With those below them in
    // the box, if there are fewer than `least`.
    void GetRounds(std::vector<S_BeltRound> &rounds, int fired, int least = 0) const
    {
        rounds.clear();
        if (!m_set)
            return;
        // (The steps do not end with the frame: between the last two.)
        const float part = std::clamp(m_time / BELT_CHAIN_STEP, 0.0f, 1.0f);
        const int start = std::max(fired, static_cast<int>(std::floor(m_now.fed)));
        const int free = m_first + static_cast<int>(m_nodes.size()), end = std::max(free, std::min(start + least, m_now.rounds));
        for (int k = start; k < end; ++k) {
            S_Node node;
            if (k < m_first || k >= free) {
                node = Held(m_now, k);
            } else {
                node = m_nodes[static_cast<std::size_t>(k - m_first)];
                if (!IsResting()) {
                    for (int j = 0; j < 2; ++j)
                        node.at[j] = node.before[j] + (node.at[j] - node.before[j]) * part;
                }
            }
            rounds.push_back({node.Middle(), Unit(node.at[1] - node.at[0], m_now.ahead), S_vector(0.0f, 0.0f, 0.0f)});
        }
        // Each lies across the line from the one before it to the one after it.
        const int n = static_cast<int>(rounds.size());
        for (int i = 0; i < n; ++i) {
            const S_vector from = i > 0 ? rounds[static_cast<std::size_t>(i - 1)].at : rounds[static_cast<std::size_t>(i)].at;
            const S_vector to = i + 1 < n ? rounds[static_cast<std::size_t>(i + 1)].at : rounds[static_cast<std::size_t>(i)].at;
            S_BeltRound &round = rounds[static_cast<std::size_t>(i)];
            const S_vector along = to - from;
            round.out = Unit(along - round.ahead * along.Dot(round.ahead), Out(m_now));
        }
    }

private:
    struct S_Node {
        S_vector at[2];                                 // the base's point and the bullet's
        S_vector before[2];                             // a step ago
        float weight = 1.0f;                            // 0: held

        S_vector Middle() const { return (at[0] + at[1]) * 0.5f; }
        void Move(const S_vector &by) { at[0] += by; at[1] += by; }
    };

    struct S_Obstacle {
        S_BeltCapsule capsule;
        S_vector middle;
        float reach;                                    // squared: no round farther from the middle touches it
    };

    struct S_Link {
        S_vector along;
        float pull, own, next;
    };

    static S_vector Unit(const S_vector &v, const S_vector &otherwise)
    {
        const float square = v.Square();
        return square > 1e-12f ? v * (1.0f / std::sqrt(square)) : otherwise;
    }

    void Place(S_Node &node, const S_vector &middle, const S_vector &ahead) const
    {
        node.at[0] = middle - ahead * m_shape.half;
        node.at[1] = middle + ahead * m_shape.half;
        node.before[0] = node.at[0];
        node.before[1] = node.at[1];
    }

    // Where the belt leaves the gun.
    static S_vector Out(const S_BeltEnds &ends)
    {
        const std::size_t n = ends.way.size();
        return n < 2 ? S_vector(0.0f, -1.0f, 0.0f) : Unit(ends.way[n - 1] - ends.way[n - 2], S_vector(0.0f, -1.0f, 0.0f));
    }

    void Measure(const S_BeltEnds &ends)
    {
        m_held = 0.0f;
        for (std::size_t i = 1; i < ends.way.size(); ++i)
            m_held += (ends.way[i] - ends.way[i - 1]).Magnitude();
        m_free = ends.box ? std::max((ends.opening - ends.way.back()).Magnitude() * ends.slack, 2.0f * m_shape.pitch) + m_drawn : 1e6f;
    }

    // How far round `k` is past the end of the way.
    float Beyond(const S_BeltEnds &ends, int k) const { return (static_cast<float>(k) - ends.fed) * m_shape.pitch - m_held; }
    int FirstFree(const S_BeltEnds &ends) const
    {
        return std::min(ends.rounds, static_cast<int>(std::floor(ends.fed + m_held / m_shape.pitch)) + 1);
    }
    int EndFree(const S_BeltEnds &ends) const
    {
        const float end = std::ceil(ends.fed + (m_held + m_free) / m_shape.pitch);
        return std::max(FirstFree(ends), end >= static_cast<float>(ends.rounds) ? ends.rounds : static_cast<int>(end));
    }

    // Round `k`, held by the gun or the box. Past the end of the way it goes straight on.
    S_Node Held(const S_BeltEnds &ends, int k) const
    {
        S_Node node;
        node.weight = 0.0f;
        const float beyond = Beyond(ends, k);
        if (ends.box && beyond > 0.5f * m_free) {
            Place(node, ends.opening + ends.boxUp * (m_free - beyond), ends.boxAhead);
            return node;
        }
        float left = beyond + m_held;
        S_vector at = ends.way.back() + Out(ends) * beyond, ahead = beyond < 0.0f ? ends.aheads.front() : ends.ahead;
        for (std::size_t i = 1; i < ends.way.size() && beyond < 0.0f; ++i) {
            const S_vector piece = ends.way[i] - ends.way[i - 1];
            const float length = piece.Magnitude();
            if (left <= length || i + 1 == ends.way.size()) {
                const float part = length > 0.0f ? left / length : 0.0f, turned = std::clamp(part, 0.0f, 1.0f);
                at = ends.way[i - 1] + piece * part;
                ahead = Unit(ends.aheads[i - 1] * (1.0f - turned) + ends.aheads[i] * turned, ends.ahead);
                break;
            }
            left -= length;
        }
        Place(node, at, ahead);
        return node;
    }

    static bool Differ(const S_vector &a, const S_vector &b) { return (a - b).Square() > 1e-10f; }
    static bool Moved(const S_BeltEnds &a, const S_BeltEnds &b)
    {
        bool moved = a.fed != b.fed || a.box != b.box || Differ(a.ahead, b.ahead);
        for (std::size_t i = 0; i < a.way.size(); ++i)
            moved = moved || Differ(a.way[i], b.way[i]) || Differ(a.aheads[i], b.aheads[i]);
        return moved || (b.box && (Differ(a.opening, b.opening) || Differ(a.boxUp, b.boxUp) || Differ(a.boxAhead, b.boxAhead)));
    }

    static S_BeltEnds Between(const S_BeltEnds &a, const S_BeltEnds &b, float t)
    {
        if (t >= 1.0f)
            return b;
        const auto mix = [t](const S_vector &p, const S_vector &q) { return p * (1.0f - t) + q * t; };
        S_BeltEnds ends = b;
        for (std::size_t i = 0; i < a.way.size(); ++i) {
            ends.way[i] = mix(a.way[i], b.way[i]);
            ends.aheads[i] = Unit(mix(a.aheads[i], b.aheads[i]), b.aheads[i]);
        }
        ends.ahead = Unit(mix(a.ahead, b.ahead), b.ahead);
        ends.opening = mix(a.opening, b.opening);
        ends.boxUp = Unit(mix(a.boxUp, b.boxUp), b.boxUp);
        ends.boxAhead = Unit(mix(a.boxAhead, b.boxAhead), b.boxAhead);
        ends.fed = a.fed + (b.fed - a.fed) * t;
        return ends;
    }

    // --- a step --------------------------------------------------------------------------------------

    void Step(const S_BeltEnds &ends)
    {
        Measure(ends);
        // Into the gun and out of the box (or back, as the gun turns).
        const int first = FirstFree(ends), end = EndFree(ends);
        while (!m_nodes.empty() && m_first < first) {
            m_nodes.erase(m_nodes.begin());
            ++m_first;
        }
        if (m_nodes.empty())
            m_first = first;
        while (m_first > first) {
            --m_first;
            m_nodes.insert(m_nodes.begin(), Free(Held(ends, m_first)));
        }
        while (m_first + static_cast<int>(m_nodes.size()) > end && !m_nodes.empty())
            m_nodes.pop_back();
        while (m_first + static_cast<int>(m_nodes.size()) < end)
            m_nodes.push_back(Free(Held(ends, m_first + static_cast<int>(m_nodes.size()))));
        if (m_nodes.empty()) {
            // (Not at rest at once: the last rounds, all in the gun, still go along with it.)
            m_still = std::min(m_still + 1, BELT_CHAIN_REST_STEPS);
            return;
        }

        // Free fall, with some of the speed lost in the cloth and the air.
        constexpr float KEPT = 1.0f - 3.0f * BELT_CHAIN_STEP;
        const S_vector fall(0.0f, -9.81f * BELT_CHAIN_STEP * BELT_CHAIN_STEP, 0.0f);
        for (S_Node &node : m_nodes) {
            for (int j = 0; j < 2; ++j) {
                const S_vector was = node.at[j];
                const S_vector speed = (was - node.before[j]) * KEPT + fall;
                const float square = speed.Square();
                node.at[j] += square > BELT_CHAIN_FASTEST * BELT_CHAIN_FASTEST ? speed * (BELT_CHAIN_FASTEST / std::sqrt(square)) : speed;
                node.before[j] = was;
            }
        }

        // With the two rounds held at either end.
        m_work.clear();
        m_work.push_back(Held(ends, m_first - 2));
        m_work.push_back(Held(ends, m_first - 1));
        m_work.insert(m_work.end(), m_nodes.begin(), m_nodes.end());
        for (int k = end; k < end + 2 && k < ends.rounds; ++k)
            m_work.push_back(Held(ends, k));
        const std::size_t n = m_work.size(), last = m_nodes.size() + 1;
        for (int pass = 0; pass < BELT_CHAIN_PASSES; ++pass) {
            if (pass % 2 == 0)
                Straighten();
            // (From the gun down, then up again.)
            for (std::size_t at = 1; at + 1 < n; ++at) {
                const std::size_t i = pass % 2 ? n - 1 - at : at;
                Roll(m_work[i - 1], m_work[i], m_work[i + 1]);
                pass % 2 ? Link(m_work[i], m_work[i + 1]) : Link(m_work[i - 1], m_work[i]);
            }
            pass % 2 ? Link(m_work[0], m_work[1]) : Link(m_work[n - 2], m_work[n - 1]);
            // What goes in or comes out does so without a jump: the nearer the end, the more it is held.
            Guide(m_work[2], Held(ends, m_first), 1.0f - Beyond(ends, m_first) / m_shape.pitch);
            if (ends.box && end < ends.rounds)
                Guide(m_work[last], Held(ends, end - 1), 1.0f - (m_free - Beyond(ends, end - 1)) / m_shape.pitch);
            for (std::size_t i = 2; i <= last; ++i) {
                Rod(m_work[i]);
                Collide(m_work[i]);
            }
        }
        float fastest = 0.0f;
        for (std::size_t i = 0; i < m_nodes.size(); ++i) {
            S_Node &node = m_nodes[i];
            for (int j = 0; j < 2; ++j) {
                node.at[j] = m_work[i + 2].at[j];
                if (m_hasFloor && node.at[j].y < m_floor + m_shape.thick + 1e-4f) {
                    node.before[j].x = node.at[j].x;    // (it does not slide on the ground)
                    node.before[j].z = node.at[j].z;
                }
                fastest = std::max(fastest, (node.at[j] - node.before[j]).Square());
            }
        }
        Unwind();
        const bool draws = Draw(ends, end);
        m_still = !draws && fastest < BELT_CHAIN_STILL * BELT_CHAIN_STILL ? std::min(m_still + 1, BELT_CHAIN_REST_STEPS) : 0;
        const bool creeps = ++m_creeping >= BELT_CHAIN_CREEP_STEPS && Creeps();
        if (++m_alone >= BELT_CHAIN_LAST_STEPS || creeps)
            m_still = BELT_CHAIN_REST_STEPS;
    }

    // Turns each round towards where its neighbours point, without making it any faster.
    void Unwind()
    {
        m_aheads.clear();
        for (std::size_t i = 0; i < m_nodes.size(); ++i) {
            const S_Node &last = m_work[i + 1], &next = m_work[std::min(i + 3, m_work.size() - 1)];
            const S_vector own = m_nodes[i].at[1] - m_nodes[i].at[0];
            const S_vector between = (last.at[1] - last.at[0] + next.at[1] - next.at[0]) * 0.5f;
            m_aheads.push_back((between - own) * (0.5f * BELT_CHAIN_UNWINDS));
        }
        for (std::size_t i = 0; i < m_nodes.size(); ++i) {
            for (S_vector (*points)[2] : {&m_nodes[i].at, &m_nodes[i].before}) {
                (*points)[0] -= m_aheads[i];
                (*points)[1] += m_aheads[i];
            }
        }
    }

    // Whether it has hardly moved since this was asked last.
    bool Creeps()
    {
        bool creeps = m_drawn == m_drawnThen && m_then.size() == m_nodes.size();
        for (std::size_t i = 0; i < m_nodes.size() && creeps; ++i) {
            for (int j = 0; j < 2; ++j)
                creeps = creeps && (m_nodes[i].at[j] - m_then[i].at[j]).Square() < BELT_CHAIN_CREEP * BELT_CHAIN_CREEP;
        }
        m_then = m_nodes;
        m_drawnThen = m_drawn;
        m_creeping = 0;
        return creeps;
    }

    // A taut belt draws more out of the box: when the gun turns, for instance. What is too much then goes in with the next shots,
    // or sinks back. Returns whether that goes on.
    bool Draw(const S_BeltEnds &ends, int end)
    {
        if (!ends.box || end >= ends.rounds || m_work.size() < 4)
            return false;
        float length = 0.0f;
        for (std::size_t i = 2; i < m_work.size(); ++i)
            length += (m_work[i].Middle() - m_work[i - 1].Middle()).Magnitude();
        const float pitches = static_cast<float>(m_work.size() - 2) * m_shape.pitch;
        const float over = length - pitches * (1.0f + BELT_CHAIN_TAUT);
        const float before = m_drawn;
        if (over > 0.0f)
            m_drawn = std::min(m_drawn + std::min(0.25f * over, BELT_CHAIN_DRAWN),
                               std::max(m_drawn, BELT_CHAIN_MOST_DRAWN * (ends.opening - ends.way.back()).Magnitude()));
        else if (ends.fed > m_fedBefore)
            m_drawn = std::max(0.0f, m_drawn - (ends.fed - m_fedBefore) * m_shape.pitch);
        else if (length < pitches * (1.0f + BELT_CHAIN_SLACK))
            m_drawn = std::max(0.0f, m_drawn - BELT_CHAIN_SINKS);
        m_fedBefore = ends.fed;
        return m_drawn != before;
    }

    static S_Node Free(S_Node node) { node.weight = 1.0f; return node; }

    // All the neighbours a pitch apart: how much each link pulls, from all of them together (they are in a row, so each depends on the two
    // beside it only).
    void Straighten()
    {
        const std::size_t links = m_work.size() - 1;
        m_links.resize(links);
        for (std::size_t i = 0; i < links; ++i) {
            const S_vector between = m_work[i + 1].Middle() - m_work[i].Middle();
            const float length = between.Magnitude(), weights = m_work[i].weight + m_work[i + 1].weight;
            S_Link &link = m_links[i];
            link.along = length > 1e-6f ? between * (1.0f / length) : S_vector(0.0f, 0.0f, 0.0f);
            link.pull = length > 1e-6f ? length - m_shape.pitch : 0.0f;
            // (The little more keeps it solvable where the belt lies straight between two held rounds.)
            link.own = weights + 1e-3f;
            link.next = 0.0f;
            if (i == 0)
                continue;
            S_Link &last = m_links[i - 1];
            last.next = -m_work[i].weight * last.along.Dot(link.along);
            const float part = last.next / last.own;
            link.own -= part * last.next;
            link.pull -= part * last.pull;
        }
        for (std::size_t i = links; i-- > 0;) {
            S_Link &link = m_links[i];
            link.pull = (link.pull - (i + 1 < links ? link.next * m_links[i + 1].pull : 0.0f)) / link.own;
            const S_vector by = link.along * link.pull;
            m_work[i].Move(by * m_work[i].weight);
            m_work[i + 1].Move(by * -m_work[i + 1].weight);
        }
    }

    // Two neighbours: a pitch apart, side by side.
    void Link(S_Node &a, S_Node &b) const
    {
        const float weights = a.weight + b.weight;
        if (weights <= 0.0f)
            return;
        const float pa = a.weight / weights, pb = b.weight / weights;
        const S_vector axis = Unit((a.at[1] - a.at[0]) + (b.at[1] - b.at[0]), S_vector(0.0f, 0.0f, 1.0f));
        S_vector between = b.Middle() - a.Middle();
        // None slides along its neighbour.
        const float slid = between.Dot(axis), most = m_shape.fan * m_shape.pitch;
        const float over = slid - std::clamp(slid, -most, most);
        a.Move(axis * (over * pa));
        b.Move(axis * (-over * pb));
        between -= axis * over;
        const float length = between.Magnitude();
        if (length > 1e-6f) {
            const S_vector by = between * ((length - m_shape.pitch) / length);
            a.Move(by * pa);
            b.Move(by * -pb);
        }
        // Nor do they fan out: the points at either end stay about as far apart.
        const float fan = m_shape.fan * m_shape.half;
        for (int j = 0; j < 2; ++j) {
            const S_vector apart = b.at[j] - a.at[j];
            const float distance = apart.Magnitude();
            const float wrong = distance - std::clamp(distance, m_shape.pitch - fan, m_shape.pitch + fan);
            if (wrong == 0.0f || distance < 1e-6f)
                continue;
            const S_vector by = apart * (wrong / distance);
            a.at[j] += by * pa;
            b.at[j] += by * -pb;
        }
    }

    // How tightly the belt rolls up: the two beside `b` keep apart.
    void Roll(S_Node &a, S_Node &b, S_Node &c) const
    {
        const float weights = a.weight + 2.0f * b.weight + c.weight;
        const S_vector between = c.Middle() - a.Middle();
        const float distance = between.Magnitude(), least = 2.0f * m_shape.pitch * std::cos(0.5f * m_shape.roll);
        if (distance >= least || weights <= 0.0f)
            return;
        // The bend is taken out of the middle one and its two neighbours alike.
        const S_vector bent = b.Middle() - (a.Middle() + c.Middle()) * 0.5f;
        const float part = std::min(1.0f, (least - distance) / (0.25f * m_shape.pitch)) * 0.5f;
        a.Move(bent * (part * 2.0f * a.weight / weights));
        b.Move(bent * (part * -2.0f * b.weight / weights));
        c.Move(bent * (part * 2.0f * c.weight / weights));
    }

    void Rod(S_Node &node) const
    {
        const S_vector along = node.at[1] - node.at[0];
        const float length = along.Magnitude();
        if (length < 1e-6f)
            return;
        const S_vector by = along * (0.5f * (length - 2.0f * m_shape.half) / length);
        node.at[0] += by;
        node.at[1] -= by;
    }

    static void Guide(S_Node &node, const S_Node &to, float part)
    {
        if (node.weight <= 0.0f || part <= 0.0f)
            return;
        part = std::min(part, 1.0f);
        for (int j = 0; j < 2; ++j)
            node.at[j] = node.at[j] + (to.at[j] - node.at[j]) * part;
    }

    void Collide(S_Node &node) const
    {
        for (const S_Obstacle &obstacle : m_capsules) {
            if ((node.Middle() - obstacle.middle).Square() < obstacle.reach)
                PushOut(node, obstacle.capsule);
        }
        if (m_hasFloor) {
            for (S_vector &p : node.at)
                p.y = std::max(p.y, m_floor + m_shape.thick);
        }
    }

    // Out of a capsule, from the nearest points of the two axes (C. Ericson, Real-Time Collision Detection, 5.1.9).
    void PushOut(S_Node &node, const S_BeltCapsule &capsule) const
    {
        const S_vector d1 = node.at[1] - node.at[0], d2 = capsule.to - capsule.from, r = node.at[0] - capsule.from;
        const float a = d1.Square(), e = d2.Square(), f = d2.Dot(r), c = d1.Dot(r);
        if (a < 1e-10f)
            return;
        float s, t;
        if (e < 1e-10f) {
            t = 0.0f;
            s = std::clamp(-c / a, 0.0f, 1.0f);
        } else {
            const float b = d1.Dot(d2), det = a * e - b * b;
            s = det > 1e-10f * a * e ? std::clamp((b * f - c * e) / det, 0.0f, 1.0f) : 0.5f;
            t = (b * s + f) / e;
            if (t < 0.0f || t > 1.0f) {
                t = std::clamp(t, 0.0f, 1.0f);
                s = std::clamp((b * t - c) / a, 0.0f, 1.0f);
            }
        }
        const S_vector apart = (node.at[0] + d1 * s) - (capsule.from + d2 * t);
        const float distance = apart.Magnitude(), least = capsule.radius + m_shape.thick;
        if (distance >= least || distance < 1e-6f)
            return;
        // (The nearer point moves more, so that the place they touch moves by what is missing.)
        const S_vector by = apart * ((least - distance) / distance / ((1.0f - s) * (1.0f - s) + s * s));
        node.at[0] += by * (1.0f - s);
        node.at[1] += by * s;
    }

    S_BeltShape m_shape;
    std::vector<S_Obstacle> m_capsules;
    std::vector<S_Node> m_nodes, m_work;                // the free rounds, from m_first on
    std::vector<S_Node> m_then;                         // (Creeps)
    std::vector<S_Link> m_links;                        // (Straighten)
    std::vector<S_vector> m_aheads;                     // (Unwind)
    float m_drawnThen = 0.0f;
    int m_creeping = 0;
    int m_alone = 0;                                    // the steps since something moved it
    S_BeltEnds m_now, m_last;
    int m_first = 0;
    int m_still = 0;                                    // the steps that nothing has moved for
    float m_held = 0.0f, m_free = 0.0f;                 // the way's length, and the free part's
    float m_drawn = 0.0f;                               // of it, what the belt has drawn out of the box (Draw)
    float m_fedBefore = 0.0f;
    float m_time = 0.0f;                                // not stepped yet
    float m_floor = 0.0f;
    bool m_hasFloor = false;
    bool m_set = false;
};

// The belt of a gun: a chain that does not stay caught. Torn around by the gun, it can turn about itself or get to the wrong side of
// the tripod's leg, and held at both ends it never gets out of that. Then it is drawn out of the box for no reason, and goes over to
// a new one that hangs as it should.
class C_GunBelt {
public:
    void Init(const S_BeltShape &shape) { m_chain.Init(shape); m_next.Init(shape); m_changing = false; m_settling = 0; }
    void SetObstacles(const std::vector<S_BeltCapsule> &capsules) { m_chain.SetObstacles(capsules); m_next.SetObstacles(capsules); }
    void SetFloor(float y) { m_chain.SetFloor(y); m_next.SetFloor(y); }
    void ClearFloor() { m_chain.ClearFloor(); m_next.ClearFloor(); }

    void Reset(const S_BeltEnds &ends)
    {
        m_chain.Reset(ends);
        m_changing = m_asked = false;
        m_settling = 0;
        m_caught = 0.0f;
    }

    void Update(const S_BeltEnds &ends, float seconds)
    {
        m_chain.Update(ends, seconds);
        if (m_settling > 0) {
            m_next.Settle(ends, BELT_CHAIN_SETTLE_STEPS / GUN_BELT_FRAMES);
            if (--m_settling == 0)
                Ask(ends);
            return;
        }
        if (m_changing) {
            m_next.Update(ends, seconds);
            m_part += seconds / GUN_BELT_CHANGE;
            if (m_part >= 1.0f) {
                std::swap(m_chain, m_next);
                m_changing = false;
            }
            return;
        }
        if (m_asked && ((ends.way.back() - m_askedAt).Square() > GUN_BELT_MOVED * GUN_BELT_MOVED ||
                        (ends.ahead - m_askedAhead).Square() > GUN_BELT_TURNED * GUN_BELT_TURNED))
            m_asked = false;
        const float straight = m_chain.GetStraightness();
        const bool caught = straight < GUN_BELT_TWISTED || m_chain.GetDrawn() > m_chain.GetPitch();
        m_caught = caught && !m_asked && m_chain.IsInBox() ? m_caught + (straight < GUN_BELT_TURNED_OVER ? 4.0f : 1.0f) * seconds : 0.0f;
        if (m_caught < GUN_BELT_CAUGHT)
            return;
        m_next.Begin(ends);
        m_settling = GUN_BELT_FRAMES;
        m_caught = 0.0f;
    }

    void Push(const S_vector &by)
    {
        m_chain.Push(by);
        m_next.Push(by);
    }

    bool IsResting() const { return !m_changing && m_settling == 0 && m_caught == 0.0f && m_chain.IsResting(); }
    bool IsInBox() const { return m_chain.IsInBox(); }
    float GetFreeLength() const { return m_chain.GetFreeLength(); }

    void GetRounds(std::vector<S_BeltRound> &rounds, int fired)
    {
        m_chain.GetRounds(rounds, fired);
        if (!m_changing)
            return;
        m_next.GetRounds(m_others, fired, static_cast<int>(rounds.size()));
        if (m_others.size() > rounds.size())
            m_chain.GetRounds(rounds, fired, static_cast<int>(m_others.size()));
        const float part = m_part * m_part * (3.0f - 2.0f * m_part);
        const auto mix = [part](const S_vector &a, const S_vector &b) {
            const S_vector v = a * (1.0f - part) + b * part;
            const float square = v.Square();
            return square > 1e-6f ? v * (1.0f / std::sqrt(square)) : b;
        };
        for (std::size_t i = 0; i < rounds.size() && i < m_others.size(); ++i) {
            S_BeltRound &round = rounds[i];
            round.at = round.at * (1.0f - part) + m_others[i].at * part;
            round.ahead = mix(round.ahead, m_others[i].ahead);
            const S_vector out = mix(round.out, m_others[i].out), level = out - round.ahead * out.Dot(round.ahead);
            const float square = level.Square();
            round.out = square > 1e-6f ? level * (1.0f / std::sqrt(square)) : m_others[i].out;
        }
    }

private:
    // Whether the new one is better.
    void Ask(const S_BeltEnds &ends)
    {
        m_changing = m_next.GetDrawn() < m_chain.GetDrawn() - m_chain.GetPitch() ||
                     (m_chain.GetStraightness() < GUN_BELT_TWISTED && m_next.GetStraightness() >= GUN_BELT_TWISTED);
        m_part = 0.0f;
        m_asked = true;
        m_askedAt = ends.way.back();
        m_askedAhead = ends.ahead;
    }

    C_BeltChain m_chain, m_next;
    int m_settling = 0;                                 // the frames that the next one still needs
    std::vector<S_BeltRound> m_others;
    bool m_changing = false;                            // from the one to the next: so much of it done
    float m_part = 0.0f;
    float m_caught = 0.0f;                              // seconds
    bool m_asked = false;                               // with the gun there
    S_vector m_askedAt = S_vector(0.0f, 0.0f, 0.0f), m_askedAhead = S_vector(0.0f, 0.0f, 1.0f);
};

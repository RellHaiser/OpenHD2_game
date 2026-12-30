// (Port) Smoke that cannot be seen through (game/smoke.h).
#include "game/smoke.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "common/chunk.h"
#include "game/game.h"
#include "game/game_tables.h"
#include "ls3d/i3d.h"

namespace smoke {

namespace {

constexpr int NO_HANDLE = -1;
constexpr uint16_t CHUNK_SMOKE = 1, CHUNK_SMOKE_PARENT = 2;     // in the sight module's

// What is saved of a ball of smoke. (Times: the mission's, ms.)
struct S_SavedSmoke {
    int32_t effect;
    int32_t handle;
    uint32_t start;
    uint32_t finish;                                    // when it was finished by a script
    int32_t finished;                                   // 0: it was not
    float x, y, z;                                      // the effect's place (a parent's: when it was last asked for)
};
static_assert(sizeof(S_SavedSmoke) == 32, "S_SavedSmoke is saved as is");

struct S_Ball {
    S_SavedSmoke saved;
    I3D_frame *parent;                                  // it moves along with this one (holds a reference), or null
};

std::vector<S_Ball> s_balls;

// How it is now.
struct S_Now {
    S_vector center;
    float radius;
    float density;                                      // 1: full, 0: gone
};

void LetGo(S_Ball &ball)
{
    if (ball.parent)
        ball.parent->Release();
    ball.parent = nullptr;
}

void Follow(S_Ball &ball)
{
    if (!ball.parent)
        return;
    const S_vector &pos = ball.parent->GetWorldPos();
    ball.saved.x = pos.x;
    ball.saved.y = pos.y;
    ball.saved.z = pos.z;
}

// False once it is over.
bool GetNow(S_Ball &ball, S_Now &now)
{
    const game_tables::S_Smoke *smoke = game_tables::Smoke(ball.saved.effect);
    if (!smoke)
        return false;
    // (A client's clock is set from the server's now and then, so it can be a little before the start.)
    const uint32_t time = GetGame()->GetMissionTime();
    int age = std::max(static_cast<int>(time - ball.saved.start), 0);
    int fading = smoke->hold < 0 ? 0 : age - smoke->grow - smoke->hold;
    if (ball.saved.finished) {
        const int finishAge = std::max(static_cast<int>(ball.saved.finish - ball.saved.start), 0);
        fading = std::max(fading, age - finishAge);
        age = std::min(age, finishAge);                 // (it grows no more)
    }
    if (fading > 0 && fading >= smoke->fade)
        return false;
    Follow(ball);
    now.center = S_vector(ball.saved.x, ball.saved.y + smoke->height, ball.saved.z);
    now.radius = smoke->radius * (age < smoke->grow ? static_cast<float>(age) / static_cast<float>(smoke->grow) : 1.0f);
    now.density = fading > 0 ? 1.0f - static_cast<float>(fading) / static_cast<float>(smoke->fade) : 1.0f;
    return true;
}

// Forgets those that are over.
void RemoveOver()
{
    S_Now now;
    for (size_t i = s_balls.size(); i-- > 0;) {
        if (!GetNow(s_balls[i], now)) {
            LetGo(s_balls[i]);
            s_balls.erase(s_balls.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }
}

void Add(int effect, const S_vector &pos, I3D_frame *parent, int handle)
{
    if (!game_tables::Smoke(effect))
        return;
    RemoveOver();
    if (parent)
        parent->AddRef();
    s_balls.push_back({{effect, handle, GetGame()->GetMissionTime(), 0, 0, pos.x, pos.y, pos.z}, parent});
}

// (Handles can repeat, as the particle module's: the newest.)
S_Ball *Find(int handle)
{
    if (handle == NO_HANDLE)
        return nullptr;
    const auto ball = std::find_if(s_balls.rbegin(), s_balls.rend(), [&](const S_Ball &one) { return one.saved.handle == handle; });
    return ball == s_balls.rend() ? nullptr : &*ball;
}

// How much of the way from `from` along `way`, `length` long, is in the ball, in metres.
float LengthInside(const S_vector &from, const S_vector &way, float length, const S_Now &ball)
{
    const S_vector offset = ball.center - from;
    const float middle = offset.Dot(way) / length;      // from `from` to where the line is nearest to the centre
    const float half = ball.radius * ball.radius - (offset.Dot(offset) - middle * middle);
    if (half <= 0.0f)
        return 0.0f;
    const float root = std::sqrt(half);
    return std::max(std::min(middle + root, length) - std::max(middle - root, 0.0f), 0.0f);
}

}  // namespace

void Start(int effect, const S_vector &pos)
{
    Add(effect, pos, nullptr, NO_HANDLE);
}

void Start(int effect, I3D_frame *frame)
{
    if (frame)
        Add(effect, frame->GetWorldPos(), frame, NO_HANDLE);
}

int StartIndexed(int effect, I3D_frame *frame, int handle)
{
#ifdef HD2_DEDICATED
    static int s_lastHandle = NO_HANDLE;
    if (handle == NO_HANDLE && game_tables::Smoke(effect))
        handle = --s_lastHandle;
#endif
    if (handle != NO_HANDLE && frame)
        Add(effect, frame->GetWorldPos(), frame, handle);
    return handle;
}

void Finish(int handle)
{
    S_Ball *ball = Find(handle);
    if (!ball || ball->saved.finished)
        return;
    Follow(*ball);
    LetGo(*ball);                                       // (as the emitter: C_ParticleEmitter::Finish)
    ball->saved.finish = GetGame()->GetMissionTime();
    ball->saved.finished = 1;
}

void Destroy(int handle)
{
    if (S_Ball *ball = Find(handle)) {
        LetGo(*ball);
        s_balls.erase(s_balls.begin() + (ball - s_balls.data()));
    }
}

bool Blocks(const S_vector &from, const S_vector &to)
{
    if (s_balls.empty())
        return false;
    RemoveOver();
    const S_vector way = to - from;
    const float length = way.Magnitude();
    if (length < 0.01f)
        return false;
    float share = 0.0f;                                 // of the smoke that hides what is behind it
    for (S_Ball &ball : s_balls) {
        S_Now now;
        if (GetNow(ball, now))
            share += LengthInside(from, way, length, now) * now.density / game_tables::Smoke(ball.saved.effect)->seeThrough;
    }
    return share >= 1.0f;
}

void Clear()
{
    for (S_Ball &ball : s_balls)
        LetGo(ball);
    s_balls.clear();
}

void SaveGame(C_chunk &chunk)
{
    RemoveOver();
    for (const S_Ball &ball : s_balls) {
        chunk.Begin(CHUNK_SMOKE);
        chunk.Write(ball.saved);
        if (ball.parent) {
            chunk.Begin(CHUNK_SMOKE_PARENT);
            chunk.WriteSizedString(ball.parent->GetName());
            chunk.Ascend();
        }
        chunk.Ascend();
    }
}

void LoadGame(C_chunk &chunk)
{
    Clear();
    uint16_t id;
    while (chunk.RemainingSize() > 0 && chunk.Descend(id)) {
        S_SavedSmoke saved;
        // (An effect that has no smoke any more: the tables were changed.)
        if (id == CHUNK_SMOKE && chunk.Read(saved) && game_tables::Smoke(saved.effect)) {
            I3D_frame *parent = nullptr;
            if (chunk.RemainingSize() > 0 && chunk.Descend(id)) {
                char name[0x400];
                if (id == CHUNK_SMOKE_PARENT && chunk.ReadSizedString(name, sizeof name) > 0)
                    parent = GetGame()->GetScene()->FindFrame(name, 0xFFFF);
                chunk.Ascend();
            }
            if (parent)
                parent->AddRef();
            s_balls.push_back({saved, parent});
        }
        chunk.Ascend();
    }
}

}  // namespace smoke

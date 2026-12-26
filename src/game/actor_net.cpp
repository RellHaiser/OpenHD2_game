// (Port) An actor's place on every machine: see game/actor_net.h.
#include "game/actor_net.h"

#include "net/net_object.h"

namespace {

// The object ids' 9 bits; the highest one ends the list (C_NetReplication::Write).
constexpr int OBJECT_ID_END = 0x1FF;
constexpr int PLACE_PROPERTY = 1;                       // as the cars'
constexpr int TRACK_FLAGS_FIELD = 2;
// NET_TRACK_*: all but the derived rate and, unlike the cars', the differences. A place always goes as such: after a message
// that is lost the differences would go on from a wrong place, up to a second or, where the whole one is lost too, longer.
constexpr int TRACK_FLAGS = 0x39;
constexpr float POSITION_STEP = 0.01f;                  // m
constexpr float SETTLE_SPEED = 1.0f;                    // m/s

// `v` in what `q` can send: past its ends the bits would wrap around.
S_vector4 Within(const S_vector4 &v, const S_NetQuantization &q)
{
    const auto clamp = [&q](float value, int i) {
        const float low = q.offset[i], high = q.offset[i] + q.range40[i];
        return value > low ? (value < high ? value : high) : low;
    };
    return {clamp(v.x, 0), clamp(v.y, 1), clamp(v.z, 2), v.w};
}

}  // namespace

C_NetProperty *C_ActorPlace::Property() const
{
    return m_object->GetProperty(PLACE_PROPERTY);
}

void C_ActorPlace::Start(int netId, const S_vector4 &pos, const S_vector4 &dir, const S_Setup &setup)
{
    Stop();
    if (!g_netReplication || netId < 0 || netId >= OBJECT_ID_END)
        return;
    m_setup = setup;
    if (C_NetObject *old = g_netReplication->FindObject(netId, false))
        g_netReplication->RemoveObject(old);
    m_object = g_netReplication->FindObject(netId, true);
    m_object->SetForwarding(false);
    // Each second it is sent also when it stands (for a late joiner), but not in the same message as the objects made at the
    // mission's start with it. On a large map theirs has over 1000 bytes, which the transport sends in parts, one player after
    // the other; the last player's come after the next message and are dropped as late.
    m_object->SetSecond(0.1f * static_cast<float>(1 + netId % 9));

    // The places: the level's, or wider. (A new object has the level's.)
    S_NetQuantization *level, *unused[2];
    m_object->GetReadQuantizations(&level, &unused[0], &unused[1]);
    m_value = *level;
    if (setup.beyondLevel > 0.0f) {
        const float more = setup.beyondLevel;
        m_value.Setup({level->range40[0] + 2.0f * more, level->range40[1] + 2.0f * more, level->range40[2] + 2.0f * more, 0.0f},
                      {level->offset[0] - more, level->offset[1] - more, level->offset[2] - more, 0.0f},
                      {POSITION_STEP, POSITION_STEP, POSITION_STEP, 0.0f}, 100);
    }
    const float speed = setup.maxSpeed, climb = setup.maxClimb;
    m_rate.Setup({2.0f * speed, 2.0f * climb, 2.0f * speed, 0.0f}, {-speed, -climb, -speed, 0.0f},
                 {speed * 0.01f, climb * 0.02f, speed * 0.01f, 0.0f}, 100);
    m_object->SetReadQuantizations(&m_value, nullptr, &m_rate);
    m_object->SetWriteQuantizations(&m_value, nullptr, &m_rate);

    C_NetProperty *property = Property();
    property->SetField(TRACK_FLAGS_FIELD, TRACK_FLAGS);
    property->GetTrack().SetValue(Within(pos, m_value));
    property->GetDirTrack().SetDirection(dir, 0.0f);
    if (g_gameRole & GAME_ROLE_SERVER) {
        g_netReplication->SetWriteEpoch(0);
        g_netReplication->SetReadEpoch(1);
    }
}

void C_ActorPlace::Stop()
{
    // (The replication may be gone, or have dropped its objects, by the end of a session: it looks the object up.)
    if (m_object && g_netReplication)
        g_netReplication->RemoveObject(m_object);
    m_object = nullptr;
}

void C_ActorPlace::Send(const S_vector4 &pos, const S_vector4 &dir, float roll, const S_vector &rate, int time)
{
    if (!m_object)
        return;
    m_object->SetLive(7);
    m_object->SetSendMask(NET_SEND_PROPERTIES);
    C_NetProperty *property = Property();
    property->GetTrack().SetValue(Within(pos, m_value));
    property->GetDirTrack().SetDirection(dir, roll);
    property->GetTrack().SetRate(Within({rate.x, rate.y, rate.z, 0.0f}, m_rate));
    m_object->Tick(static_cast<float>(time) * 0.001f);
}

void C_ActorPlace::Receive(int time)
{
    if (!m_object)
        return;
    m_object->SetLive(7);
    m_object->SetSendMask((g_gameRole & GAME_ROLE_SERVER) ? NET_SEND_PROPERTIES : 0);
    C_NetProperty *property = Property();
    const uint32_t flags = property->GetFlags();
    property->SetFlags(m_setup.extrapolate ? flags | NET_TRACK_MOVE_TARGET : flags & ~NET_TRACK_MOVE_TARGET);
    // A track goes to its target at the last rate's speed: next to none after a slow stop, and none on the machine that sent
    // the actor standing (it would stay up to 3 m from where the others have it).
    property->GetTrack().KeepSpeed(SETTLE_SPEED);
    m_object->Update(static_cast<float>(time) * 0.001f);
}

S_vector4 C_ActorPlace::GetPosition() const
{
    return Property()->GetTrack().GetCurrent();
}

S_vector4 C_ActorPlace::GetDirection() const
{
    return Property()->GetDirTrack().GetCurrent();
}

float C_ActorPlace::GetRoll() const
{
    return Property()->GetDirTrack().GetAngle();
}

S_vector C_ActorPlace::GetRate() const
{
    const S_vector4 &rate = Property()->GetTrack().GetRate();
    return S_vector(rate.x, rate.y, rate.z);
}

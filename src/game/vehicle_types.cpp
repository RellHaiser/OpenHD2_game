// The vehicles' values as a table (see vehicle_types.h).
#include "game/vehicle_types.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <functional>
#include <memory>
#include <utility>

#include "game/data_tables.h"
#include "game/table_check.h"
#include "game/table_fields.h"

namespace vehicle_types {

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Entry;
using toml_file::S_Value;

const char *const FILE_NAME = "vehicle_types";
constexpr float MUCH = 10000000.0f, REVS = 30000.0f, ANGLE = 90.0f, PERCENT = 100.0f, SPEED = 2000.0f, TIME = 60.0f;
constexpr float LOWEST_PITCH = 0.5f, HIGHEST_PITCH = 2.0f, RANGE = 5000.0f;
constexpr float LONGEST_BEAM = 100.0f, WIDEST_BEAM = 50.0f, LONGEST_LIGHT = 200.0f;
constexpr float SMALL = 0.0001f;                        // for what has to be above 0
constexpr int LONGEST_FILE_NAME = VEHICLE_SOUND_NAME - 1;
constexpr size_t LONGEST_NAME = 63;
const char *const STANDARD_HEADLIGHTS = "standard";

std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
    return text;
}

// --- the keys --------------------------------------------------------------------------------------
// (The limits are those of C_Vehicle::ApplyParams, which leaves a block with a wrong value half used.)

const Fields<S_Body> &BodyFields()
{
    using T = S_Body;
    static const Fields<T> fields = {
        Text("sounds", &T::sounds, 1),
        Text("damage", &T::damage, 1),
        Text("headlights", &T::headlights, 1),
        Field("mass", &T::mass, 1.0f, MUCH, USE_RULE),
        Field("inertia", &T::inertia, 0.01f, 1000000000.0f, USE_RULE),
        Field("centre", &T::centre, 0.0f, 1.0f, USE_RULE),
        Field("gravity", &T::gravity, 0.01f, 1000.0f, USE_RULE),
        Flag("roof", &T::roof, USE_RULE),
        Field("camera_height", &T::cameraHeight, -100.0f, 100.0f),
        Flag("own_friction", &T::ownFriction, USE_RULE),
        Field("friction", &T::friction, 0.0f, 100.0f, USE_RULE),
        Field("bounce", &T::bounce, 1.0f, 100.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_Engine> &EngineFields()
{
    using T = S_Engine;
    static const Fields<T> fields = {
        Field("power", &T::power, 0.01f, 100000.0f, USE_RULE),
        Field("efficiency", &T::efficiency, 0.01f, 1000.0f, USE_RULE),
        Field("torque", &T::torque, 0.01f, MUCH, USE_RULE),
        Field("idle_torque", &T::idleTorque, 0.01f, MUCH, USE_RULE),
        Field("limit_torque", &T::limitTorque, 0.01f, MUCH, USE_RULE),
        Pair("torque_revs", &T::torqueRevs, 1.0f, REVS, USE_RULE),
        Field("power_revs", &T::powerRevs, 1.0f, REVS, USE_RULE),
        Field("limit_revs", &T::limitRevs, 1.0f, REVS, USE_RULE),
        Field("idle_revs", &T::idleRevs, 1.0f, REVS, USE_RULE),
        Field("braking", &T::braking, 0.01f, MUCH, USE_RULE),
        Field("flywheel", &T::flywheel, 0.001f, 100000.0f, USE_RULE),
        Field("tank", &T::tank, 1.0f, MUCH, USE_RULE),
        Field("fuel_use", &T::fuelUse, SMALL, MUCH, USE_RULE),
    };
    return fields;
}
const Fields<S_Gears> &GearFields()
{
    using T = S_Gears;
    static const Fields<T> fields = {
        Field("reverse", &T::reverse, 0.01f, 10000.0f, USE_RULE),
        List("forward", &T::forward, GEARS, 0.01f, 10000.0f, USE_RULE),
        List("shift_up", &T::shiftUp, GEARS, 0.0f, PERCENT, USE_RULE),
        List("shift_down", &T::shiftDown, GEARS, 0.0f, PERCENT, USE_RULE),
        Field("clutch_torque", &T::clutchTorque, 0.0f, MUCH, USE_RULE),
        Field("clutch_time", &T::clutchTime, 0.001f, TIME, USE_RULE),
        Pair("clutch_revs", &T::clutchRevs, 0.0f, REVS, USE_RULE),
    };
    return fields;
}
const Fields<S_Steering> &SteeringFields()
{
    using T = S_Steering;
    static const Fields<T> fields = {
        Field("angle", &T::angle, 0.01f, ANGLE, USE_RULE),
        Field("fast_angle", &T::fastAngle, 0.01f, ANGLE, USE_RULE),
        Field("split", &T::split, 0.0f, 50.0f, USE_RULE),
        Field("rate", &T::rate, 0.01f, 100000.0f, USE_RULE),
        Field("fast_rate", &T::fastRate, 0.01f, 100000.0f, USE_RULE),
        Field("wheel", &T::wheel, -36000.0f, 36000.0f),
        Flag("with_tracks", &T::withTracks, USE_RULE),
    };
    return fields;
}
const Fields<S_Brakes> &BrakeFields()
{
    using T = S_Brakes;
    static const Fields<T> fields = {
        Field("torque", &T::torque, 0.0f, MUCH, USE_RULE),
        Field("time", &T::time, 0.001f, TIME, USE_RULE),
        Field("handbrake", &T::handbrake, 0.0f, MUCH, USE_RULE),
        Field("handbrake_time", &T::handbrakeTime, 0.001f, TIME, USE_RULE),
        Flag("antilock", &T::antilock, USE_RULE),
        Flag("stability", &T::stability, USE_RULE),
    };
    return fields;
}
const Fields<S_Traction> &TractionFields()
{
    using T = S_Traction;
    static const Fields<T> fields = {
        Field("most_acceleration", &T::mostAcceleration, 0.0f, 100000.0f, USE_RULE),
        Field("easing", &T::easing, 0.0f, 100000.0f, USE_RULE),
        Field("from_gear", &T::fromGear, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_Air> &AirFields()
{
    using T = S_Air;
    static const Fields<T> fields = {
        Field("drag", &T::drag, 0.0f, 1000.0f, USE_RULE),
        Field("front_downforce", &T::frontDownforce, 0.0f, 1000.0f, USE_RULE),
        Field("rear_downforce", &T::rearDownforce, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_Axles> &AxleFields()
{
    using T = S_Axles;
    constexpr int ALL = VEHICLE_AXLES;
    constexpr float LAST = static_cast<float>(VEHICLE_AXLES);
    static const Fields<T> fields = {
        Field("driven", &T::driven, 1.0f, LAST, USE_RULE),
        Field("steered", &T::steered, 1.0f, LAST, USE_RULE),
        Field("handbrake", &T::handbrake, 1.0f, LAST, USE_RULE),
        Field("effects", &T::effects, 1.0f, LAST),
        List("tyre", &T::tyre, ALL, 0.0f, 100000.0f, USE_RULE),
        List("spring", &T::spring, ALL, 0.001f, 100000.0f, USE_RULE),
        List("travel", &T::travel, ALL, 0.01f, 10.0f, USE_RULE),
        List("bump", &T::bump, ALL, 0.01f, MUCH, USE_RULE),
        List("rebound", &T::rebound, ALL, 0.01f, MUCH, USE_RULE),
        List("toe", &T::toe, ALL, -10.0f, 10.0f, USE_RULE),
        List("camber", &T::camber, ALL, -10.0f, 10.0f, USE_RULE),
        List("caster", &T::caster, ALL, 0.0f, ANGLE, USE_RULE),
        List("inclination", &T::inclination, ALL, 0.0f, ANGLE, USE_RULE),
        List("steer_share", &T::steerShare, ALL, 0.0f, PERCENT, USE_RULE),
        List("brake_share", &T::brakeShare, ALL, 0.0f, 100000.0f, USE_RULE),
        List("skid_angle", &T::skidAngle, ALL, 1.0f, ANGLE),
        List("squeal_from", &T::squealFrom, ALL, 1.0f, ANGLE),
        List("squeal_to", &T::squealTo, ALL, 1.0f, ANGLE),
    };
    return fields;
}
const Fields<S_OwnTyre> &OwnTyreFields()
{
    using T = S_OwnTyre;
    constexpr int ALL = VEHICLE_AXLES;
    static const Fields<T> fields = {
        List("most_grip", &T::mostGrip, ALL, 0.001f, 1000.0f, USE_RULE),
        List("peak_slip", &T::peakSlip, ALL, 1.0f, 180.0f, USE_RULE),
        List("full_slip", &T::fullSlip, ALL, 1.0f, 180.0f, USE_RULE),
        List("slide_grip", &T::slideGrip, ALL, 0.0f, 1.0f, USE_RULE),
        List("tilt_grip", &T::tiltGrip, ALL, 0.0f, 1.0f, USE_RULE),
        List("grip_along", &T::gripAlong, ALL, 0.001f, 100.0f, USE_RULE),
        List("grip_across", &T::gripAcross, ALL, 0.001f, 100.0f, USE_RULE),
        List("rolling", &T::rolling, ALL, 0.0f, 100.0f, USE_RULE),
        List("rim_most_grip", &T::rimMostGrip, ALL, 0.001f, 1000.0f, USE_RULE),
        List("rim_grip_along", &T::rimGripAlong, ALL, 0.001f, 100.0f, USE_RULE),
        List("rim_grip_across", &T::rimGripAcross, ALL, 0.001f, 100.0f, USE_RULE),
        List("rim_rolling", &T::rimRolling, ALL, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_Exhaust> &ExhaustFields()
{
    using T = S_Exhaust;
    static const Fields<T> fields = {
        Field("effect", &T::effect, 0.0f, 9999.0f),
        Field("speed", &T::speed, 0.0f, SPEED),
        Pair("blow", &T::blow, 0.0f, 1000.0f),
    };
    return fields;
}
const Fields<S_Bumps> &BumpFields()
{
    using T = S_Bumps;
    static const Fields<T> fields = {
        Flag("own", &T::own, USE_RULE),
        Pair("smooth", &T::smooth, 0.0f, 100000.0f, USE_RULE),
        Pair("rough", &T::rough, 0.0f, 100000.0f, USE_RULE),
        Field("height", &T::height, 0.0f, 10.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_Tracks> &TrackFields()
{
    static const Fields<S_Tracks> fields = {Field("scroll", &S_Tracks::scroll, -1000.0f, 1000.0f)};
    return fields;
}

const Fields<S_Glass> &CrackedFields()
{
    using T = S_Glass;
    static const Fields<T> fields = {
        Text("cracked_texture", &T::texture, 0, LONGEST_FILE_NAME),
        Text("cracked_alpha", &T::textureAlpha, 0, LONGEST_FILE_NAME),
    };
    return fields;
}
const Fields<S_EngineDamage> &EngineDamageFields()
{
    using T = S_EngineDamage;
    static const Fields<T> fields = {
        Field("hit", &T::hit, 0.0f, SPEED, USE_RULE),
        Field("health", &T::health, 0.01f, MUCH, USE_RULE),
        Field("absorbed", &T::absorbed, 0.0f, PERCENT, USE_RULE),
        Field("power_left", &T::powerLeft, 0.0f, 1.0f, USE_RULE),
        Field("smoke_health", &T::smokeHealth, 0.0f, MUCH),
        Field("heavy_smoke_health", &T::heavySmokeHealth, 0.0f, MUCH),
        Field("smoke_speed", &T::smokeSpeed, 0.0f, SPEED),
        Field("smoke_effect", &T::smokeEffect, 0.0f, 9999.0f),
        Field("heavy_smoke_effect", &T::heavySmokeEffect, 0.0f, 9999.0f),
    };
    return fields;
}
const Fields<S_GearboxDamage> &GearboxDamageFields()
{
    using T = S_GearboxDamage;
    static const Fields<T> fields = {
        Field("hit", &T::hit, 0.0f, SPEED, USE_RULE),
        Field("health", &T::health, 0.01f, MUCH, USE_RULE),
        Field("absorbed", &T::absorbed, 0.0f, PERCENT, USE_RULE),
    };
    return fields;
}
const Fields<S_WheelDamage> &WheelDamageFields()
{
    using T = S_WheelDamage;
    static const Fields<T> fields = {
        Field("hit", &T::hit, 0.0f, SPEED, USE_RULE),
        Field("health", &T::health, 0.01f, MUCH, USE_RULE),
        Field("absorbed", &T::absorbed, 0.0f, PERCENT, USE_RULE),
        Field("bend", &T::bend, 0.0f, ANGLE, USE_RULE),
        Field("bend_health", &T::bendHealth, 0.01f, MUCH, USE_RULE),
    };
    return fields;
}
const Fields<S_BodyDamage> &BodyDamageFields()
{
    using T = S_BodyDamage;
    static const Fields<T> fields = {
        Field("hit", &T::hit, 0.0f, SPEED, USE_RULE),
        Field("absorbed", &T::absorbed, 0.0f, PERCENT, USE_RULE),
        Field("dent", &T::dent, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_PartDamage> &PartDamageFields()
{
    using T = S_PartDamage;
    static const Fields<T> fields = {
        Field("hit", &T::hit, 0.0f, SPEED, USE_RULE),
        Field("health", &T::health, 0.01f, MUCH, USE_RULE),
        Field("absorbed", &T::absorbed, 0.0f, PERCENT, USE_RULE),
        Field("dent", &T::dent, 0.0f, 1000.0f, USE_RULE),
    };
    return fields;
}
const Fields<S_PartDamage> &GlassDamageFields()
{
    static const Fields<S_PartDamage> fields = [] {
        Fields<S_PartDamage> all = PartDamageFields();
        all.push_back(Field("crack_health", &S_PartDamage::crackHealth, 0.0f, MUCH, USE_RULE));
        return all;
    }();
    return fields;
}

const Fields<S_OneSounds> &OneSoundFields()
{
    using T = S_OneSounds;
    constexpr float LONGEST = static_cast<float>(LONGEST_FILE_NAME);
    static const Fields<T> fields = {
        Text("start", &T::start, 0, LONGEST),
        Text("stop", &T::stop, 0, LONGEST),
        Text("fail", &T::fail, 0, LONGEST),
        Text("idle", &T::idle, 0, LONGEST),
        Field("idle_until", &T::idleUntil, 0.0f, PERCENT),
        Field("idle_volume", &T::idleVolume, 0.0f, 1.0f),
        Text("simple", &T::simple, 0, LONGEST),
        Field("simple_pitch", &T::simplePitch, LOWEST_PITCH, HIGHEST_PITCH),
        Field("simple_full", &T::simpleFull, 0.0f, PERCENT),
        Field("simple_volume", &T::simpleVolume, 0.0f, 1.0f),
        Pair("range", &T::range, 0.0f, RANGE, USE_RULE),                // (the enemies hear it so far too)
        Field("range_volume", &T::rangeVolume, 0.0f, 1.0f),
        Field("load", &T::load, -PERCENT, PERCENT),
        Field("load_rise", &T::loadRise, 0.0f, 1000.0f),
        Field("load_fall", &T::loadFall, 0.0f, 1000.0f),
        Text("rolling", &T::rolling, 0, LONGEST),
        Field("rolling_pitch", &T::rollingPitch, LOWEST_PITCH, HIGHEST_PITCH),
        Field("rolling_from", &T::rollingFrom, 0.0f, PERCENT),
        Field("rolling_full", &T::rollingFull, 0.0f, PERCENT),
        Pair("rolling_range", &T::rollingRange, 0.0f, RANGE),
        Field("rolling_range_volume", &T::rollingRangeVolume, 0.0f, 1.0f),
        Text("gear", &T::gear, 0, LONGEST),
        Text("gear_2", &T::gear2, 0, LONGEST),
        Text("handbrake", &T::handbrake, 0, LONGEST),
        Text("squeal", &T::squeal, 0, LONGEST),
        Pair("squeal_spin", &T::squealSpin, 0.0f, SPEED),
        Field("squeal_rise", &T::squealRise, 0.0f, 1000.0f),
        Text("bump", &T::bump, 0, LONGEST),
        Text("burst", &T::burst, 0, LONGEST),
        Text("glass", &T::glass, 0, LONGEST),
        Text("door_open", &T::doorOpen, 0, LONGEST),
        Text("door_shut", &T::doorShut, 0, LONGEST),
        Pair("other_range", &T::otherRange, 0.0f, RANGE),
        Field("other_range_volume", &T::otherRangeVolume, 0.0f, 1.0f),
    };
    return fields;
}
const Fields<S_Layer> &LayerFields()
{
    using T = S_Layer;
    static const Fields<T> fields = {
        Text("sound", &T::sound, 0, static_cast<float>(LONGEST_FILE_NAME)),
        Field("pitch", &T::pitch, LOWEST_PITCH, HIGHEST_PITCH),
        Pair("revs", &T::revs, 0.0f, PERCENT),
        Pair("full", &T::full, 0.0f, PERCENT),
        Field("volume", &T::volume, 0.0f, 1.0f),
        Flag("not_in_neutral", &T::notInNeutral),
    };
    return fields;
}
const Fields<S_CrashSound> &CrashFields()
{
    using T = S_CrashSound;
    static const Fields<T> fields = {
        Text("sound", &T::sound, 0, static_cast<float>(LONGEST_FILE_NAME)),
        Text("sound_2", &T::sound2, 0, static_cast<float>(LONGEST_FILE_NAME)),
        Field("speed", &T::speed, 0.0f, SPEED),
        Flag("only_in_air", &T::onlyInAir),
    };
    return fields;
}

const Fields<S_Beam> &BeamFields()
{
    using T = S_Beam;
    static const Fields<T> fields = {
        Field("color", &T::color, 0.0f, 1.0f),
        Field("power", &T::power, 0.0f, 1.0f),
        Field("reach", &T::reach, 1.0f, LONGEST_BEAM),
        Field("width", &T::width, 0.1f, WIDEST_BEAM),
        Field("height", &T::height, 0.1f, WIDEST_BEAM),
    };
    return fields;
}
const Fields<S_SpotLight> &SpotLightFields()
{
    using T = S_SpotLight;
    static const Fields<T> fields = {
        Field("color", &T::color, 0.0f, 1.0f),
        Field("power", &T::power, 0.0f, 10.0f),
        Field("reach", &T::reach, 1.0f, LONGEST_LIGHT),
        Field("fade", &T::fade, 0.0f, 10.0f),
        Pair("angle", &T::angle, 1.0f, 170.0f),
    };
    return fields;
}
const Fields<S_Glow> &GlowFields()
{
    static const Fields<S_Glow> fields = {Field("color", &S_Glow::color, 0.0f, 1.0f)};
    return fields;
}

const Fields<S_Model> &ModelFields()
{
    static const Fields<S_Model> fields = {Text("type", &S_Model::type, 1), Flag("everywhere", &S_Model::everywhere)};
    return fields;
}
const Fields<S_Placed> &PlacedFields()
{
    static const Fields<S_Placed> fields = {Text("type", &S_Placed::type, 1)};
    return fields;
}

// The parts of an entry: `part(name, struct, fields)`. The one without a name has its values in the entry itself.
template <class F> void ForEachPart(S_Type &t, F part)
{
    part("", t.body, BodyFields());
    part("engine", t.engine, EngineFields());
    part("gears", t.gears, GearFields());
    part("steering", t.steering, SteeringFields());
    part("brakes", t.brakes, BrakeFields());
    part("traction", t.traction, TractionFields());
    part("air", t.air, AirFields());
    part("axles", t.axles, AxleFields());
    part("own_tyre", t.ownTyre, OwnTyreFields());
    part("exhaust", t.exhaust, ExhaustFields());
    part("bumps", t.bumps, BumpFields());
    part("tracks", t.tracks, TrackFields());
}
template <class F> void ForEachPart(S_Damage &d, F part)
{
    part("", d.cracked, CrackedFields());
    part("engine", d.engine, EngineDamageFields());
    part("gearbox", d.gearbox, GearboxDamageFields());
    part("wheels", d.wheels, WheelDamageFields());
    part("body", d.body, BodyDamageFields());
    part("bumper", d.bumper, PartDamageFields());
    part("glass", d.glass, GlassDamageFields());
    part("mirror", d.mirror, PartDamageFields());
    part("lamps", d.lamps, GlassDamageFields());
    part("wing", d.wing, PartDamageFields());
    part("plate", d.plate, PartDamageFields());
    part("door", d.door, PartDamageFields());
    part("roof", d.roof, PartDamageFields());
    part("spare_wheel", d.spareWheel, PartDamageFields());
}
template <class F> void ForEachPart(S_Sounds &s, F part)
{
    part("", s.one, OneSoundFields());
    const auto layers = [&part](const std::string &set, S_Layer (&all)[VEHICLE_SOUND_LAYERS]) {
        for (int i = 0; i < VEHICLE_SOUND_LAYERS; ++i)
            part(set + "." + std::to_string(i + 1), all[i], LayerFields());
    };
    layers("pull", s.pull);
    layers("coast", s.coast);
    layers("reverse", s.reverse);
    for (int i = 0; i < VEHICLE_CRASH_SOUNDS; ++i)
        part("crash." + std::to_string(i + 1), s.crash[i], CrashFields());
}

template <class F> void ForEachPart(S_Headlights &h, F part)
{
    part("beam", h.beam, BeamFields());
    part("light", h.light, SpotLightFields());
    part("glow", h.glow, GlowFields());
}

// --- the check of a file ---------------------------------------------------------------------------

template <class T> bool CheckEntry(S_Value &entry, const std::string &name, Problems &problems)
{
    if (!IsTable(entry, name, problems))
        return false;
    T parts;
    const auto unknown = [&problems](const S_Value &value, const std::string &what) {
        Say(problems, value, what, "is not known");
        return false;
    };
    Keep(entry, [&](const std::string &key, S_Value &value) {
        const std::string whole = name + "." + key;
        if (key == "like")
            return IsRight(IsName(value, LONGEST_NAME) && !value.text.empty(), value, whole, "the name of another one", problems);
        bool known = false, right = false, group = false;
        ForEachPart(parts, [&](const std::string &part, auto &, const auto &fields) {
            if (part == key) {
                known = true;
                right = Check(value, whole, fields, problems);
            } else if (part.empty()) {
                std::string wanted;
                if (const auto *field = Find(fields, key)) {
                    known = true;
                    right = IsRight(IsFieldValue(*field, value, wanted), value, whole, wanted, problems);
                }
            } else if (part.compare(0, key.size() + 1, key + ".") == 0) {
                group = true;
            }
        });
        if (known)
            return right;
        if (!group)
            return unknown(value, whole);
        if (!IsTable(value, whole, problems))
            return false;
        Keep(value, [&](const std::string &number, S_Value &one) {
            bool there = false, good = false;
            ForEachPart(parts, [&](const std::string &part, auto &, const auto &fields) {
                if (part != key + "." + number)
                    return;
                there = true;
                good = Check(one, whole + "." + number, fields, problems);
            });
            return there ? good : unknown(one, whole + "." + number);
        });
        return true;
    });
    return true;
}

template <class T> void CheckEntries(S_Value &section, const std::string &name, Problems &problems)
{
    Keep(section, [&](const std::string &key, S_Value &entry) {
        if (!key.empty() && key.size() <= LONGEST_NAME)
            return CheckEntry<T>(entry, name + "." + key, problems);
        Say(problems, entry, name + "." + key, "has to have a name of 1 to " + std::to_string(LONGEST_NAME) + " characters");
        return false;
    });
}

// The keys in small letters: two files may write one differently.
void LowerKeys(S_Value &table)
{
    S_Value lower;
    for (S_Entry &entry : table.entries) {
        S_Value one;
        one.entries.push_back({Lower(entry.key), std::move(entry.value)});
        toml_file::Merge(lower, std::move(one));
    }
    table.entries = std::move(lower.entries);
}

void CheckLayer(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &key, S_Value &section) {
        const bool known = key == "defaults" || key == "types" || key == "damage" || key == "sounds" || key == "headlights" ||
                           key == "models" || key == "missions";
        if (!known || !IsTable(section, key, problems))
            return known;
        if (key == "types") {
            CheckEntries<S_Type>(section, key, problems);
        } else if (key == "damage") {
            CheckEntries<S_Damage>(section, key, problems);
        } else if (key == "sounds") {
            CheckEntries<S_Sounds>(section, key, problems);
        } else if (key == "headlights") {
            CheckEntries<S_Headlights>(section, key, problems);
        } else if (key == "defaults") {
            Keep(section, [&](const std::string &of, S_Value &entry) {
                const std::string name = key + "." + of;
                if (of == "types")
                    return CheckEntry<S_Type>(entry, name, problems);
                if (of == "damage")
                    return CheckEntry<S_Damage>(entry, name, problems);
                if (of == "sounds")
                    return CheckEntry<S_Sounds>(entry, name, problems);
                if (of == "headlights")
                    return CheckEntry<S_Headlights>(entry, name, problems);
                Say(problems, entry, name, "is not known");
                return false;
            });
        } else if (key == "models") {
            Keep(section, [&](const std::string &model, S_Value &entry) { return Check(entry, key + "." + model, ModelFields(), problems); });
            LowerKeys(section);
        } else {
            Keep(section, [&](const std::string &mission, S_Value &vehicles) {
                const std::string name = key + "." + mission;
                if (!IsTable(vehicles, name, problems))
                    return false;
                Keep(vehicles, [&](const std::string &vehicle, S_Value &entry) {
                    return Check(entry, name + "." + vehicle, PlacedFields(), problems);
                });
                LowerKeys(vehicles);
                return true;
            });
            LowerKeys(section);
        }
        return true;
    });
}

// --- its reading -----------------------------------------------------------------------------------

template <class T> void ApplyEntry(T &object, const S_Value *entry)
{
    if (!entry)
        return;
    ForEachPart(object, [entry](const std::string &part, auto &values, const auto &fields) {
        const size_t dot = part.find('.');
        const S_Value *table = part.empty() ? entry : entry->Find(part.substr(0, dot));
        if (table && dot != std::string::npos)
            table = table->Find(part.substr(dot + 1));
        Apply(values, table, fields);
    });
}

// What two values have to be to each other: said, and put right.
struct S_Rules {
    const S_Value &entry;
    const std::string &name;
    Problems &problems;
    void operator()(bool right, const char *what, const std::function<void()> &repair) const
    {
        if (right)
            return;
        Say(problems, entry, name + "." + what, "");
        problems.back().pop_back();
        repair();
    }
};

void Repair(S_Type &t, const S_Rules &rule)
{
    S_Engine &e = t.engine;
    rule(e.idleRevs < e.torqueRevs[0], "engine.torque_revs has to be above idle_revs", [&] {
        e.torqueRevs[0] = e.idleRevs + 1.0f;
        e.torqueRevs[1] = std::max(e.torqueRevs[0], e.torqueRevs[1]);
    });
    rule(e.torqueRevs[1] < e.powerRevs, "engine.power_revs has to be above torque_revs", [&] { e.powerRevs = e.torqueRevs[1] + 1.0f; });
    rule(e.powerRevs < e.limitRevs, "engine.limit_revs has to be above power_revs", [&] { e.limitRevs = e.powerRevs + 1.0f; });
    S_Gears &g = t.gears;
    rule(g.clutchRevs[1] <= e.powerRevs, "gears.clutch_revs has to be up to engine.power_revs", [&] {
        g.clutchRevs[1] = e.powerRevs;
        g.clutchRevs[0] = std::min(g.clutchRevs[0], g.clutchRevs[1]);
    });
    S_Steering &s = t.steering;
    rule(s.split <= s.angle, "steering.split has to be up to steering.angle", [&] { s.split = s.angle; });
    for (const float *air : {t.air.drag, t.air.frontDownforce, t.air.rearDownforce}) {
        rule(air[0] >= 0.029f && air[0] <= 1.331f, "air has to have first numbers from 0.029 to 1.331",
             [&] { const_cast<float *>(air)[0] = std::clamp(air[0], 0.029f, 1.331f); });
    }
    std::vector<float> &to = t.axles.squealTo;
    const std::vector<float> &from = t.axles.squealFrom;
    const auto at = [](const std::vector<float> &list, size_t i) { return list[std::min(i, list.size() - 1)]; };
    for (size_t i = 0; i < VEHICLE_AXLES; ++i) {
        rule(at(from, i) <= at(to, i), "axles.squeal_to has to be no smaller than squeal_from", [&] { to = from; });
    }
    rule(!t.axles.driven.empty(), "axles.driven has to have an axle", [&] { t.axles.driven = {1}; });
}

void Repair(S_Damage &, const S_Rules &) {}
void Repair(S_Headlights &, const S_Rules &) {}

void Repair(S_Sounds &s, const S_Rules &rule)
{
    const auto rising = [&rule](bool used, float (&pitch)[2], const std::string &what) {
        rule(!used || pitch[0] < pitch[1], (what + " has to be two numbers, the second larger").c_str(), [&] {
            pitch[0] = std::min(pitch[0], HIGHEST_PITCH - 0.01f);
            pitch[1] = pitch[0] + 0.01f;
        });
    };
    rising(!s.one.simple.empty(), s.one.simplePitch, "simple_pitch");
    rising(!s.one.rolling.empty(), s.one.rollingPitch, "rolling_pitch");
    const auto layers = [&](const std::string &set, S_Layer (&all)[VEHICLE_SOUND_LAYERS]) {
        for (int i = 0; i < VEHICLE_SOUND_LAYERS; ++i)
            rising(!all[i].sound.empty(), all[i].pitch, set + "." + std::to_string(i + 1) + ".pitch");
    };
    layers("pull", s.pull);
    layers("coast", s.coast);
    layers("reverse", s.reverse);
}

// The entries of a section. One without a `like` starts with the defaults.
template <class T>
void ReadEntries(const S_Value &values, const char *section, std::map<std::string, T> &all, Problems &problems)
{
    T first;
    if (const S_Value *defaults = values.Find("defaults"))
        ApplyEntry(first, defaults->Find(section));
    const S_Value *table = values.Find(section);
    if (!table)
        return;
    std::vector<std::string> underWay;
    const std::function<bool(const std::string &)> read = [&](const std::string &name) {
        if (all.count(name))
            return true;
        const S_Value *entry = table->Find(name);
        if (!entry || std::find(underWay.begin(), underWay.end(), name) != underWay.end())
            return false;
        underWay.push_back(name);
        const std::string whole = std::string(section) + "." + name;
        T made = first;
        if (const S_Value *like = entry->Find("like")) {
            if (read(like->text))
                made = all[like->text];
            else
                Say(problems, *like, whole + ".like", table->Find(like->text) ? "goes round in a circle" : "\"" + like->text + "\" is not there");
        }
        ApplyEntry(made, entry);
        Repair(made, S_Rules{*entry, whole, problems});
        all.emplace(name, std::move(made));
        underWay.pop_back();
        return true;
    };
    for (const S_Entry &entry : table->entries)
        read(entry.key);
}

void Make(S_Table &all, const S_Value &values, Problems &problems)
{
    ReadEntries(values, "damage", all.damage, problems);
    ReadEntries(values, "sounds", all.sounds, problems);
    ReadEntries(values, "headlights", all.headlights, problems);
    ReadEntries(values, "types", all.types, problems);
    if (const S_Value *types = values.Find("types")) {
        for (const auto &type : all.types) {
            const S_Body &body = type.second.body;
            const S_Value &entry = *types->Find(type.first);
            if (!all.sounds.count(body.sounds))
                Say(problems, entry, "types." + type.first + ".sounds", "\"" + body.sounds + "\" is not there");
            if (!all.damage.count(body.damage))
                Say(problems, entry, "types." + type.first + ".damage", "\"" + body.damage + "\" is not there");
            if (!all.headlights.count(body.headlights))
                Say(problems, entry, "types." + type.first + ".headlights", "\"" + body.headlights + "\" is not there");
        }
    }
    const auto known = [&](const std::string &type, const S_Value &entry, const std::string &name) {
        if (type.empty() || all.types.count(type))
            return !type.empty();
        Say(problems, entry, name + ".type", "\"" + type + "\" is not there");
        return false;
    };
    if (const S_Value *models = values.Find("models")) {
        for (const S_Entry &entry : models->entries) {
            S_Model model;
            Apply(model, &entry.value, ModelFields());
            if (known(model.type, entry.value, "models." + entry.key))
                all.models[entry.key] = model;
        }
    }
    if (const S_Value *missions = values.Find("missions")) {
        for (const S_Entry &mission : missions->entries) {
            for (const S_Entry &entry : mission.value.entries) {
                S_Placed placed;
                Apply(placed, &entry.value, PlacedFields());
                if (known(placed.type, entry.value, "missions." + mission.key + "." + entry.key))
                    all.missions[mission.key][entry.key] = placed;
            }
        }
    }
}

void Read(S_Table &table, Problems &problems)
{
    Make(table, data_tables::Read(FILE_NAME, &CheckLayer, problems, {{"types", "damage", "sounds", "headlights"}, "like"}), problems);
}
void ReadBuiltIn(S_Table &table, Problems &problems)
{
    S_Value values;
    std::string error;
    if (toml_file::Parse(data_tables::BuiltIn(FILE_NAME), std::string("the built-in ") + FILE_NAME + ".toml", values, error))
        CheckLayer(values, problems);
    Make(table, values, problems);
    problems.clear();                                   // (Read says them)
}

using TypeTable = C_Table<S_Table, &Read>;
using BuiltInTable = C_Table<S_Table, &ReadBuiltIn>;

// --- into the vehicle's block ------------------------------------------------------------------------

// The value of a list for the entry `i`.
template <class V> V At(const std::vector<V> &list, int i)
{
    return list.empty() ? V() : list[std::min(static_cast<size_t>(i), list.size() - 1)];
}

void PutName(char (&to)[VEHICLE_SOUND_NAME], const std::string &name)
{
    std::memset(to, 0, sizeof to);
    std::memcpy(to, name.data(), std::min(name.size(), sizeof to - 1));
}

void PutLayers(const S_Layer (&layers)[VEHICLE_SOUND_LAYERS], char (&names)[VEHICLE_SOUND_LAYERS][VEHICLE_SOUND_NAME],
               float (&values)[8][VEHICLE_SOUND_LAYERS], uint8_t *flags)
{
    for (int i = 0; i < VEHICLE_SOUND_LAYERS; ++i) {
        const S_Layer &layer = layers[i];
        PutName(names[i], layer.sound);
        if (layer.sound.empty())
            continue;
        int row = 0;
        for (const float *pair : {layer.pitch, layer.revs, layer.full, layer.volume}) {
            values[row++][i] = pair[0];
            values[row++][i] = pair[1];
        }
        if (flags)
            flags[i] = layer.notInNeutral;
    }
}

void PutSounds(const S_Sounds &sounds, S_VehicleParams &p)
{
    const S_OneSounds &s = sounds.one;
    PutName(p.sounds2[0], s.start);
    PutName(p.sounds2[1], s.stop);
    PutName(p.sounds2[2], s.fail);
    PutName(p.sounds2[3], s.simple);
    if (!s.simple.empty()) {
        p.unknownFB0[0] = s.simplePitch[0];
        p.unknownFB0[1] = s.simplePitch[1];
        p.unknownFB0[2] = s.simpleFull;
        p.unknownFB0[3] = s.simpleVolume;
    }
    PutLayers(sounds.pull, p.layers2A, p.layers2AValues, p.layers2AFlags);
    PutLayers(sounds.coast, p.layers2B, p.layers2BValues, p.layers2BFlags);
    PutLayers(sounds.reverse, p.layers2C, p.layers2CValues, nullptr);
    PutName(p.sound2_E50, s.idle);
    if (!s.idle.empty()) {
        p.unknown11A0[0] = s.idleUntil;
        p.unknown11A0[1] = s.idleVolume;
    }
    PutName(p.sound2_E60, s.rolling);
    if (!s.rolling.empty()) {
        p.unknown11B8[0] = s.rollingPitch[0];
        p.unknown11B8[1] = s.rollingPitch[1];
        p.unknown11B8[2] = s.rollingFrom;
        p.unknown11B8[3] = s.rollingFull;
    }
    for (int i = 0; i < 2; ++i) {
        p.unknown11A0[2 + i] = s.range[i];
        p.unknown11A0[4 + i] = s.rangeVolume[i];
        p.unknown11B8[5 + i] = s.rollingRange[i];
        p.unknown11B8[7 + i] = s.rollingRangeVolume[i];
        p.unknown7A0[0x32 + i] = s.otherRange[i];
        p.unknown7A0[0x34 + i] = s.otherRangeVolume[i];
        p.unknown7A0[0x36 + i] = s.squealSpin[i];
        p.unknown7A0[0x39 + i] = s.load[i];
    }
    p.unknown7A0[0x38] = s.squealRise;
    p.unknown7A0[0x3B] = s.loadRise;
    p.unknown7A0[0x3C] = s.loadFall;
    PutName(p.sounds2_E80[1], s.handbrake);
    PutName(p.sounds2_E80[2], s.gear);
    PutName(p.sounds2_E80[3], s.gear2);
    PutName(p.sounds2_E80[4], s.squeal);
    PutName(p.sounds2_E80[6], s.bump);
    PutName(p.sounds2_E80[7], s.burst);
    PutName(p.sounds2_E80[8], s.glass);
    PutName(p.sound2_F90, s.doorOpen);
    PutName(p.sound2_FA0, s.doorShut);
    for (int i = 0; i < VEHICLE_CRASH_SOUNDS; ++i) {
        PutName(p.crash2A[i], sounds.crash[i].sound);
        PutName(p.crash2B[i], sounds.crash[i].sound2);
        p.crash2Values[i] = sounds.crash[i].speed;
        p.crash2Flags[i] = sounds.crash[i].onlyInAir;
    }
}

// (C_Vehicle::ApplyParams has the places: the impact with the whole damage before the one that does any.)
void PutPart(const S_PartDamage &part, float *to)
{
    to[0] = part.hit[1];
    to[1] = part.hit[0];
    to[2] = part.health;
    to[3] = part.absorbed;
    std::copy(std::begin(part.dent), std::end(part.dent), to + 4);
}

void PutDamage(const S_Damage &d, S_VehicleParams &p)
{
    PutName(p.glassTexture, d.cracked.texture);
    PutName(p.glassTextureAlpha, d.cracked.textureAlpha);
    float *const u6DC = p.unknown6DC, *const u72C = p.unknown72C, *const u7A0 = p.unknown7A0;
    u6DC[0] = d.engine.hit[1];
    u6DC[1] = d.engine.hit[0];
    u6DC[2] = d.engine.health;
    u6DC[3] = d.engine.absorbed;
    u6DC[4] = d.engine.powerLeft;
    u6DC[5] = d.engine.smokeHealth;
    u6DC[6] = d.engine.heavySmokeHealth;
    u6DC[7] = d.engine.smokeSpeed;
    std::memcpy(&u6DC[8], &d.engine.smokeEffect, sizeof(int));   // (whole numbers in the block)
    std::memcpy(&u6DC[9], &d.engine.heavySmokeEffect, sizeof(int));
    u6DC[10] = d.gearbox.hit[1];
    u6DC[11] = d.gearbox.hit[0];
    u6DC[12] = d.gearbox.health;
    u6DC[13] = d.gearbox.absorbed;
    u6DC[14] = d.wheels.hit[1];
    u6DC[15] = d.wheels.hit[0];
    u6DC[16] = d.wheels.health;
    u6DC[17] = d.wheels.absorbed;
    u6DC[18] = d.wheels.bend;
    u6DC[19] = d.wheels.bendHealth;
    u72C[0] = d.body.hit[1];
    u72C[1] = d.body.hit[0];
    u72C[2] = d.body.absorbed;
    std::copy(std::begin(d.body.dent), std::end(d.body.dent), u72C + 3);
    PutPart(d.bumper, u72C + 6);
    PutPart(d.glass, u72C + 0xD);
    u72C[0x14] = d.glass.crackHealth;
    // (The lamps have it between the health and what is absorbed.)
    u7A0[0] = d.lamps.hit[1];
    u7A0[1] = d.lamps.hit[0];
    u7A0[2] = d.lamps.health;
    u7A0[3] = d.lamps.crackHealth;
    u7A0[4] = d.lamps.absorbed;
    std::copy(std::begin(d.lamps.dent), std::end(d.lamps.dent), u7A0 + 5);
    PutPart(d.plate, u7A0 + 8);
    PutPart(d.mirror, u7A0 + 0xF);
    PutPart(d.wing, u7A0 + 0x16);
    PutPart(d.door, u7A0 + 0x1D);
    PutPart(d.roof, u7A0 + 0x24);
    PutPart(d.spareWheel, u7A0 + 0x2B);
}

void PutAxle(const S_Type &type, int a, S_VehicleParams &p)
{
    const S_Axles &x = type.axles;
    const auto has = [a](const std::vector<int> &axles) { return std::find(axles.begin(), axles.end(), a + 1) != axles.end(); };
    p.axleFlag2[a] = has(x.driven);
    p.axleFlag1[a] = has(x.steered);
    p.axleFlag4[a] = has(x.handbrake);
    p.axleFlag800[a] = has(x.effects);
    p.axleTyreType[a] = At(x.tyre, a);
    p.axleUnknown15C[a] = At(x.spring, a);
    p.axleUnknown18C[a] = At(x.travel, a);
    p.axleUnknown1BC[a] = At(x.bump, a);
    p.axleUnknown1EC[a] = At(x.rebound, a);
    p.axleUnknown21C[a] = At(x.toe, a);
    p.axleUnknown24C[a] = At(x.camber, a);
    p.axleUnknown27C[a] = At(x.caster, a);
    p.axleUnknown2AC[a] = At(x.inclination, a);
    p.axleUnknown54C[a] = At(x.steerShare, a);
    p.axleLeftShare[a] = p.axleRightShare[a] = At(x.brakeShare, a);
    p.axleUnknown5DC[a] = At(x.skidAngle, a);
    p.axleUnknown60C[a] = At(x.squealFrom, a);
    p.axleUnknown63C[a] = At(x.squealTo, a);
    if (p.axleTyreType[a] != 0)                         // (the others take tyres.toml's)
        return;
    const S_OwnTyre &o = type.ownTyre;
    p.axleUnknown30C[a] = At(o.mostGrip, a);
    p.axleUnknown33C[a] = At(o.peakSlip, a);
    p.axleUnknown36C[a] = At(o.fullSlip, a);
    p.axleUnknown39C[a] = At(o.slideGrip, a);
    p.axleUnknown3CC[a] = At(o.tiltGrip, a);
    p.axleUnknown3FC[a] = At(o.gripAlong, a);
    p.axleUnknown42C[a] = At(o.gripAcross, a);
    p.axleUnknown45C[a] = At(o.rolling, a);
    p.axleUnknown48C[a] = At(o.rimMostGrip, a);
    p.axleUnknown4BC[a] = At(o.rimGripAlong, a);
    p.axleUnknown4EC[a] = At(o.rimGripAcross, a);
    p.axleUnknown51C[a] = At(o.rimRolling, a);
}

void PutType(const S_Type &type, int axles, S_VehicleParams &p)
{
    const S_Body &b = type.body;
    p.mass = b.mass;
    std::copy(std::begin(b.inertia), std::end(b.inertia), p.inertia);
    std::copy(std::begin(b.centre), std::end(b.centre), p.centreOfMass);
    p.gravity = b.gravity;
    p.unknown698 = b.roof;
    p.unknown6C4 = b.cameraHeight;
    p.unknown121C = b.ownFriction;
    p.unknown688 = b.friction;
    p.unknown68C = b.bounce;

    const S_Engine &e = type.engine;
    float *const u004 = p.unknown004;
    u004[0] = e.power;
    u004[1] = e.efficiency;
    u004[2] = e.powerRevs;
    u004[3] = e.limitRevs;
    u004[4] = e.idleRevs;
    u004[5] = e.torque;
    u004[6] = e.idleTorque;
    u004[7] = e.limitTorque;
    u004[8] = e.torqueRevs[0];
    u004[9] = e.torqueRevs[1];
    u004[10] = e.braking;
    u004[11] = e.flywheel;
    p.tankSize = e.tank;
    p.unknown158 = e.fuelUse;

    const S_Gears &g = type.gears;
    u004[12] = g.clutchTorque;
    u004[13] = g.clutchTime[0];
    u004[14] = g.clutchTime[1];
    u004[15] = g.clutchRevs[0];
    u004[17] = g.clutchRevs[1];
    u004[16] = std::min(u004[16], u004[17]);            // (nothing uses it, but it is checked)
    u004[18] = static_cast<float>(g.forward.size());
    p.gearRatios[0] = g.reverse;
    for (int i = 0; i < static_cast<int>(g.forward.size()); ++i) {
        p.gearRatios[i + 1] = g.forward[i];
        p.shiftUpPercent[i + 1] = At(g.shiftUp, i);
        p.shiftDownPercent[i + 1] = At(g.shiftDown, i);
    }

    const S_Steering &s = type.steering;
    float *const u110 = p.unknown110;
    u110[6] = s.angle;
    u110[7] = s.fastAngle;
    u110[8] = s.split;
    u110[9] = s.rate[0];
    u110[10] = s.rate[1];
    u110[11] = s.fastRate[0];
    u110[12] = s.fastRate[1];
    p.unknown6B4 = s.wheel;
    p.unknown121F = s.withTracks;
    for (int i = 0; i < 2; ++i) {
        u110[i] = type.air.drag[i];
        u110[2 + i] = type.air.frontDownforce[i];
        u110[4 + i] = type.air.rearDownforce[i];
        p.unknown6C8[1 - i] = type.bumps.smooth[i];     // (the larger one first)
        p.unknown6C8[3 - i] = type.bumps.rough[i];
    }
    p.unknown1220 = type.bumps.own;
    p.unknown6C8[4] = type.bumps.height;

    p.unknown678 = type.brakes.torque;
    p.unknown67C = type.brakes.time;
    p.unknown680 = type.brakes.handbrake;
    p.unknown684 = type.brakes.handbrakeTime;
    p.unknown121D = type.brakes.antilock;
    p.unknown121E = type.brakes.stability;
    p.unknown69C = type.traction.mostAcceleration;
    p.unknown6A0 = type.traction.easing;
    p.unknown690 = type.traction.fromGear;
    p.unknown6A4 = type.exhaust.effect;
    p.unknown6A8 = type.exhaust.speed;
    p.unknown6AC = type.exhaust.blow[0];
    p.unknown6B0 = type.exhaust.blow[1];
    p.unknown694 = type.tracks.scroll;

    axles = std::min(axles, VEHICLE_AXLES);
    bool driven = false;
    for (int a = 0; a < axles; ++a) {
        PutAxle(type, a, p);
        driven = driven || p.axleFlag2[a];
    }
    // (A type for a model with more axles: a vehicle has to have a driven one.)
    if (!driven && axles > 0)
        p.axleFlag2[axles - 1] = 1;
}

}  // namespace

const S_Table &Table() { return TypeTable::Get(); }
const S_Table &BuiltIn() { return BuiltInTable::Get(); }

void Put(const S_Table &table, const S_Type &type, int axles, S_VehicleParams &params)
{
    PutType(type, axles, params);
    const auto damage = table.damage.find(type.body.damage);
    if (damage != table.damage.end())
        PutDamage(damage->second, params);
    const auto sounds = table.sounds.find(type.body.sounds);
    if (sounds != table.sounds.end())
        PutSounds(sounds->second, params);
}

const std::string *TypeOf(const S_VehicleParams &params, int axles)
{
    // (One whose values, written into the block, leave it as it was. The mass alone tells most of them.)
    const S_Table &table = BuiltIn();
    for (const auto &type : table.types) {
        if (type.second.body.mass != params.mass)
            continue;
        S_VehicleParams changed;
        std::memcpy(&changed, &params, sizeof changed);
        Put(table, type.second, axles, changed);
        if (std::memcmp(&changed, &params, sizeof changed) == 0)
            return &type.first;
    }
    return nullptr;
}

std::string Change(S_VehicleParams &params, const S_VehicleParams &standard, int axles, const std::string &mission,
                   const std::string &vehicle, const std::string &model)
{
    const S_Table &table = Table();
    const std::string *const own = TypeOf(params, axles);
    const std::string *wanted = own;
    const auto ofModel = table.models.find(Lower(model));
    if (ofModel != table.models.end() && ofModel->second.everywhere)
        wanted = &ofModel->second.type;
    const auto ofMission = table.missions.find(Lower(mission));
    if (ofMission != table.missions.end()) {
        const auto one = ofMission->second.find(Lower(vehicle));
        if (one != ofMission->second.end())
            wanted = &one->second.type;
    }
    const auto type = wanted ? table.types.find(*wanted) : table.types.end();
    if (type == table.types.end())
        return {};
    // (Nothing says that the rest of an unknown block is right.)
    if (!own)
        std::memcpy(&params, &standard, sizeof params);
    Put(table, type->second, axles, params);
    return type->first;
}

const S_Headlights &HeadlightsOf(const std::string &type)
{
    static const S_Headlights none;
    const S_Table &table = Table();
    const auto of = table.types.find(type);
    auto look = of == table.types.end() ? table.headlights.end() : table.headlights.find(of->second.body.headlights);
    if (look == table.headlights.end())
        look = table.headlights.find(STANDARD_HEADLIGHTS);
    return look == table.headlights.end() ? none : look->second;
}

void AddTo(C_Fnv &sum)
{
    const auto text = [&sum](const std::string &one) { sum.Add(one.c_str(), one.size() + 1); };
    const auto entries = [&](const auto &all) {
        for (const auto &one : all) {
            text(one.first);
            using T = std::decay_t<decltype(one.second)>;
            ForEachPart(const_cast<T &>(one.second), [&sum](const std::string &, const auto &values, const auto &fields) {
                table_fields::AddTo(sum, values, fields);
            });
        }
    };
    const S_Table &table = Table();
    for (const auto &type : table.types)
        text(type.second.body.damage);
    entries(table.types);
    entries(table.damage);
    // (Of the sounds only how far an engine is heard.)
    for (const auto &type : table.types) {
        const auto sounds = table.sounds.find(type.second.body.sounds);
        if (sounds != table.sounds.end())
            table_fields::AddTo(sum, sounds->second.one, OneSoundFields());
    }
    for (const auto &model : table.models) {
        if (model.second.everywhere) {
            text(model.first);
            text(model.second.type);
        }
    }
    for (const auto &mission : table.missions) {
        text(mission.first);
        for (const auto &vehicle : mission.second) {
            text(vehicle.first);
            text(vehicle.second.type);
        }
    }
}

void Forget()
{
    TypeTable::Forget();
    BuiltInTable::Forget();
}

}  // namespace vehicle_types

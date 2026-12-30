// The vehicles' tyres (see tyre_table.h).
#include "game/tyre_table.h"

#include <algorithm>
#include <cstring>

#include "game/table_fields.h"
#include "game/table_records.h"

namespace tyre_table {

namespace {

using namespace table_check;
using namespace table_fields;
using toml_file::S_Value;

const char *const TYRES_FILE = "tables\\tyres.bin";
constexpr int VERSION = 1, MATERIALS = 256, MAX_ID = 100000;
constexpr size_t NAME_SIZE = 0x20;

const Fields<S_Surface> &SurfaceFields()
{
    using T = S_Surface;
    static const Fields<T> fields = {
        Field("most_grip", &T::mostGrip, 0.001f, 1000.0f, USE_RULE),
        Field("peak_slip", &T::peakSlip, 0.1f, 180.0f, USE_RULE),
        Field("full_slip", &T::fullSlip, 0.1f, 180.0f, USE_RULE),
        Field("slide_grip", &T::slideGrip, 0.0f, 1.0f, USE_RULE),
        Field("tilt_grip", &T::tiltGrip, 0.0f, 1.0f, USE_RULE),
        Field("grip_along", &T::gripAlong, 0.001f, 100.0f, USE_RULE),
        Field("grip_across", &T::gripAcross, 0.001f, 100.0f, USE_RULE),
        Field("rolling", &T::rolling, 0.0f, 100.0f, USE_RULE),
        Field("rim_most_grip", &T::rimMostGrip, 0.001f, 1000.0f, USE_RULE),
        Field("rim_grip_along", &T::rimGripAlong, 0.001f, 100.0f, USE_RULE),
        Field("rim_grip_across", &T::rimGripAcross, 0.001f, 100.0f, USE_RULE),
        Field("rim_rolling", &T::rimRolling, 0.0f, 100.0f, USE_RULE),
    };
    return fields;
}

void CheckTypes(S_Value &layer, Problems &problems)
{
    CheckTables(layer, problems, [&](const std::string &section, S_Value &types) {
        if (section != "types")
            return false;
        if (!IsTable(types, section, problems))
            return true;
        Keep(types, [&](const std::string &id, S_Value &type) {
            const std::string name = section + "." + id;
            if (EntryNumber(id, MAX_ID) < 0) {
                Say(problems, type, name, "is not known");
                return false;
            }
            if (!IsTable(type, name, problems))
                return false;
            Keep(type, [&](const std::string &key, S_Value &value) {
                const std::string whole = name + "." + key;
                if (key == "name") {
                    return IsRight(IsName(value, NAME_SIZE - 1) && !value.text.empty(), value, whole,
                                   "a text of 1 to " + std::to_string(NAME_SIZE - 1) + " plain characters", problems);
                }
                if (key == "like")
                    return table_records::IsLike(value, whole, MAX_ID, problems);
                if (key == "every_surface")
                    return Check(value, whole, SurfaceFields(), problems);
                if (key == "surfaces") {
                    CheckNumbered(value, whole, 0, MATERIALS, SurfaceFields(), problems);
                    return value.kind == toml_file::TABLE;
                }
                Say(problems, value, whole, "is not known");
                return false;
            });
            return true;
        });
        return true;
    });
}

// The numbers of the original's file, up to its end.
class C_Reader {
public:
    explicit C_Reader(const std::string &file) : m_file(file) {}
    bool Read(void *to, size_t size)
    {
        if (m_file.size() - m_at < size)
            return false;
        std::memcpy(to, m_file.data() + m_at, size);
        m_at += size;
        return true;
    }
    bool Skip(size_t size)
    {
        if (m_file.size() - m_at < size)
            return false;
        m_at += size;
        return true;
    }

private:
    const std::string &m_file;
    size_t m_at = 0;
};

// 0x004d6900 (its reading). Fix: a file that ends too soon has the types before. (The original goes on with what it read last.)
void ReadOriginal(std::vector<S_Type> &types)
{
    std::string file;
    if (!data_tables::ReadGameFile(TYRES_FILE, file))
        return;
    C_Reader reader(file);
    int version = 0, count = 0;
    if (!reader.Read(&version, 4) || version != VERSION || !reader.Read(&count, 4))
        return;
    while (count-- > 0) {
        // A type: its record's size (not used), name, id, the table's entries.
        S_Type type;
        char name[NAME_SIZE + 1] = {};
        int size = 0, entries = 0;
        if (!reader.Read(&size, 4) || !reader.Read(name, NAME_SIZE) || !reader.Read(&type.id, 4) || !reader.Read(&entries, 4))
            return;
        type.name = std::string(name).substr(0, NAME_SIZE - 1);
        while (entries-- > 0) {
            // An entry: the surface, the size of its values, the values: 12 floats that count (the shipped file's are 13).
            S_Surface surface;
            uint32_t bytes = 0;
            if (!reader.Read(&surface.material, 4) || !reader.Read(&bytes, 4))
                return;
            const size_t used = std::min<size_t>(bytes, 12 * sizeof(float));
            static_assert(sizeof(S_Surface) == 13 * sizeof(float), "the material and the file's 12 floats");
            if (!reader.Read(&surface.mostGrip, used) || !reader.Skip(bytes - used))
                return;
            type.surfaces.push_back(surface);
        }
        types.push_back(std::move(type));
    }
}

// The surface of a material: the last one, which the vehicles take.
S_Surface &SurfaceOf(S_Type &type, int material)
{
    for (size_t i = type.surfaces.size(); i-- > 0;) {
        if (type.surfaces[i].material == material)
            return type.surfaces[i];
    }
    // (A new one: as the first of the type.)
    S_Surface surface = type.surfaces.empty() ? S_Surface{0, 12.0f, 9.0f, 30.0f, 0.9f, 0.5f, 1.2f, 1.2f, 0.02f, 10.0f, 0.9f, 0.9f, 0.1f}
                                              : type.surfaces.front();
    surface.material = material;
    type.surfaces.push_back(surface);
    return type.surfaces.back();
}

void ChangeType(S_Type &type, const S_Value &value, const std::string &name, Problems &problems)
{
    if (const S_Value *called = value.Find("name"))
        type.name = called->text;
    const auto change = [&](S_Surface &surface, const S_Value &values) {
        Apply(surface, &values, SurfaceFields());
        if (surface.fullSlip <= surface.peakSlip) {
            Say(problems, values, name + ", material " + std::to_string(surface.material) + ": full_slip", "has to be larger than peak_slip");
            surface.fullSlip = surface.peakSlip + 1.0f;
        }
    };
    if (const S_Value *every = value.Find("every_surface")) {
        for (S_Surface &surface : type.surfaces)
            change(surface, *every);
    }
    for (const auto &surface : table_records::ByNumber(value.Find("surfaces"), MATERIALS))
        change(SurfaceOf(type, surface.first), *surface.second);
}

}  // namespace

bool Read(std::vector<S_Type> &types, std::vector<std::string> &problems)
{
    types.clear();
    ReadOriginal(types);
    const S_Value values = data_tables::Read("tyres", &CheckTypes, problems, {{"types"}, "name"});
    // (The last one of an id: C_Vehicle::Create looks for it from the end.)
    const auto find = [&](int id) {
        return std::find_if(types.rbegin(), types.rend(), [id](const S_Type &type) { return type.id == id; });
    };
    std::vector<int> original;
    for (const S_Type &type : types)
        original.push_back(type.id);
    table_records::S_Records records;
    records.what = "type of tyre";
    records.has = [&](int id) { return std::find(original.begin(), original.end(), id) != original.end(); };
    records.add = [&](int id) {
        types.emplace_back();
        types.back().id = id;
    };
    records.name = [&](int id) { return find(id)->name; };
    records.used = [](int) { return true; };
    records.clear = [&](int id) { find(id)->surfaces.clear(); };
    records.copy = [&](int from, int to) { find(to)->surfaces = std::vector<S_Surface>(find(from)->surfaces); };
    records.change = [&](int id, const S_Value &value) { ChangeType(*find(id), value, "types." + std::to_string(id), problems); };
    table_records::Change(records, values.Find("types"), "types", MAX_ID, problems);
    return !types.empty();
}

uint32_t Checksum(const std::vector<S_Type> &types)
{
    if (types.empty())
        return 0;
    C_Fnv sum;
    for (const S_Type &type : types) {
        sum.Add(static_cast<uint32_t>(type.id));
        sum.Add(static_cast<uint32_t>(type.surfaces.size()));
        for (const S_Surface &surface : type.surfaces) {
            sum.Add(static_cast<uint32_t>(surface.material));
            AddTo(sum, surface, SurfaceFields());
        }
    }
    return sum.Get();
}

}  // namespace tyre_table

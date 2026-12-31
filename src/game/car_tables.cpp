// The vehicles' tyre and surface tables (original 0x004d6900 LoadTyres, 0x004d6bf0 a tyre surface's
// decoding, 0x004ec980 the tyre types' copy, 0x004eccd0 FreeTyres, 0x004d57a0 InitCarSurfaces,
// 0x004ecd60 FillCarSurfaces, 0x004ecde0 ClearCarSurfaces; 0x004df230, 0x004df520, 0x004dfc40,
// 0x004fb7f0, 0x004fca40, 0x004fca80 and two empty functions are their std::vector code).
#include "game/car_tables.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "game/data_tables.h"
#include "game/host_options.h"
#include "game/shots.h"                                 // g_materials
#include "game/tyre_table.h"

std::vector<S_TyreType> g_tyreTypes;                    // 0x0089c174 (construction, atexit: 0x004e2690 (DS 0x004d2490), 0x004e26b0 (DS 0x004d24c0))
std::vector<S_CarSurface> g_carSurfaces;                // 0x0089c160 (construction, atexit: 0x004e2710 (DS 0x004d2550), 0x004e2730 (DS 0x004d2580))
int g_carSurfaceOfMaterial[256];                        // 0x0089bd60

namespace {

// A tyre surface's values as tables\tyres.bin keeps them.
void DecodeTyreSurface(const tyre_table::S_Surface &v, S_TyreSurface &surface)  // 0x004d6bf0
{
    surface.surface = v.material;
    surface.unknown04 = v.mostGrip * 1000.0f;
    surface.unknown08 = v.peakSlip * 0.017453292f;
    surface.unknown0C = v.fullSlip * 0.017453292f;
    surface.unknown10 = v.slideGrip;
    surface.unknown14 = v.tiltGrip;
    surface.unknown18 = v.gripAlong;
    surface.unknown1C = v.gripAcross;
    surface.unknown20 = v.rolling;
    surface.unknown24 = v.rimMostGrip * 1000.0f;
    surface.unknown28 = v.rimGripAlong;
    surface.unknown2C = v.rimGripAcross;
    surface.unknown30 = v.rimRolling;
}

// Each type's table released, the last first; the list emptied.
void DeleteTables(std::vector<S_TyreType> &types)
{
    for (size_t i = types.size(); i-- > 0;)
        delete types[i].surfaces;
    types.clear();
}

// g_tyreTypes made again: "develop" (id 0, no table), then each of `types` with a copy of its table.
bool SetTyreTypes(const std::vector<S_TyreType> &types)                       // 0x004ec980
{
    FreeTyres();
    S_TyreType develop = {};
    std::strcpy(develop.name, "develop");
    g_tyreTypes.push_back(develop);
    for (const S_TyreType &type : types) {
        g_tyreTypes.push_back(type);
        auto *surfaces = new std::vector<S_TyreSurface>;
        g_tyreTypes.back().surfaces = surfaces;
        // Fix: a type without a table (the original reads through its null pointer).
        if (type.surfaces)
            *surfaces = *type.surfaces;
    }
    return true;
}

// g_carSurfaces from `surfaces`, each material's entry into g_carSurfaceOfMaterial (true).
bool FillCarSurfaces(const std::vector<S_CarSurface> &surfaces)                // 0x004ecd60
{
    ClearCarSurfaces();
    // Quirk kept: the last entry (255) is left as it was. (1.12-improved: cleared too with the simulation fixes on, so
    // it does not keep the previous map's.)
    std::fill(g_carSurfaceOfMaterial, g_carSurfaceOfMaterial + (host_options::SimulationFixes() ? 256 : 255), 0);
    for (size_t i = 0; i < surfaces.size(); ++i) {
        g_carSurfaces.push_back(surfaces[i]);
        // Fix: a material past the table's 256 (the original writes past it).
        if (static_cast<uint32_t>(surfaces[i].material) < 256)
            g_carSurfaceOfMaterial[surfaces[i].material] = static_cast<int>(i);
    }
    return true;
}

}  // namespace

bool ReloadTyres()
{
    // (The wheels have their type by its place in g_tyreTypes. The first is "develop".)
    std::vector<tyre_table::S_Type> table;
    std::vector<std::string> problems;
    const bool read = tyre_table::Read(table, problems);
    data_tables::Report(problems);
    if (!read)
        return false;
    for (size_t i = 1; i < g_tyreTypes.size(); ++i) {
        if (i > table.size() || table[i - 1].id != g_tyreTypes[i].id)
            return false;
    }
    return LoadTyres();
}

bool LoadTyres()                                                                // 0x004d6900
{
    std::vector<S_TyreType> types;
    SetTyreTypes(types);                                // "develop" alone until the file is read
    // (Port) With tyres.toml's changes.
    std::vector<tyre_table::S_Type> table;
    std::vector<std::string> problems;
    const bool read = tyre_table::Read(table, problems);
    data_tables::Report(problems);
    if (!read)
        return false;
    for (const tyre_table::S_Type &source : table) {
        S_TyreType type = {};
        std::memcpy(type.name, source.name.c_str(), std::min(source.name.size(), sizeof type.name - 1));
        type.id = source.id;
        if (!source.surfaces.empty())
            type.surfaces = new std::vector<S_TyreSurface>;
        for (const tyre_table::S_Surface &values : source.surfaces) {
            S_TyreSurface surface = {};
            DecodeTyreSurface(values, surface);
            type.surfaces->push_back(surface);
        }
        types.push_back(type);
    }
    SetTyreTypes(types);
    DeleteTables(types);
    return true;
}

void FreeTyres()                                                                // 0x004eccd0
{
    DeleteTables(g_tyreTypes);
}

bool InitCarSurfaces()                                                          // 0x004d57a0
{
    std::vector<S_CarSurface> surfaces;
    if (g_materialCount == 0) {
        // Without materials one entry of defaults.
        S_CarSurface surface = {};
        surface.unknown04 = surface.unknown08 = surface.unknown0C = surface.unknown10 = 100.0f;
        surface.friction = 0.35f;
        surface.bounce = 1.0f;
        surfaces.push_back(surface);
    } else {
        for (uint32_t i = 0; i < g_materialCount; ++i) {
            const S_MaterialDef &m = g_materials[i];
            S_CarSurface surface = {};
            surface.material = static_cast<int>(i);
            surface.friction = m.carFriction;
            surface.bounce = m.carBounce;
            surface.unknown08 = m.carUnknownE0;
            surface.unknown04 = m.carUnknownE4;
            surface.unknown10 = m.carUnknownE8;
            surface.unknown0C = m.carUnknownEC;
            surface.unknown14 = m.carUnknownF0;
            surface.dustEffect = m.carDustEffect;
            surface.skidEffect = m.carSkidEffect;
            surface.contactEffect = m.carContactEffect;
            if (surface.friction < 0.0f)
                surface.friction = 0.0f;
            else if (surface.friction > 1.0f)
                surface.friction = 1.0f;
            if (surface.bounce < 1.0f)
                surface.bounce = 1.0f;
            else if (surface.bounce > 2.0f)
                surface.bounce = 2.0f;
            if (surface.unknown04 > surface.unknown08)
                surface.unknown04 = surface.unknown08;
            if (surface.unknown0C > surface.unknown10)
                surface.unknown0C = surface.unknown10;
            if (surface.unknown14 < 0.0f)
                surface.unknown14 = 0.0f;
            else if (surface.unknown14 > 0.2f)
                surface.unknown14 = 0.2f;
            // The hard grounds (roads, rock, concrete, paving): squealing, skid marks.
            const S_MaterialRules &rules = GetMaterialRules(static_cast<int>(i));
            surface.tyreSqueal = rules.tyreSqueal;
            surface.skidMarks = rules.skidMarks;
            surfaces.push_back(surface);
        }
    }
    FillCarSurfaces(surfaces);
    return true;
}

void ClearCarSurfaces()                                                         // 0x004ecde0
{
    g_carSurfaces.clear();
}

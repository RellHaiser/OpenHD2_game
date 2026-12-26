// The surfaces' materials: the records of tables\hdmaterials.def and what the port has besides them
// (docs/Data_Tables.md). A material's number is in the flags of the level's collision (GetVolumeMaterial) and in the
// "matid<n>" property of frames.
#pragma once

#include <cstdint>

// Record of tables\hdmaterials.def (0x100 bytes).
struct S_MaterialDef {
    char name[0x20];                                        // Czech, Windows-1250; nothing reads it
    int footstepSound;                                      // +0x20 sound group of footsteps (chapter 0), -1 none
    int dogFootstepSound;                                   // +0x24 the dogs' (C_MeleeTrackerMovement)
    // Power a bullet loses on the surface: with less left it stops (or ricochets); a hit
    // human takes the power above it as damage.
    uint32_t absorption;                                    // +0x28
    // Power a bullet or projectile spends to pass through; MATERIAL_IMPENETRABLE: none
    // do. Grenades pass through materials cheaper than their damage.
    uint32_t penetrationCost;                               // +0x2C
    int hitSound;                                           // +0x30 sound group (chapter 4), -1 none
    int hitSoundAlternate;                                  // +0x34 played instead when asked for
    int unknown38;                                          // (0 in the original's tables)
    int hitEffect;                                          // +0x3C particle effect, 0 none
    int unknown40[3];                                       // (effects too, nearly always hitEffect's; not read)
    int explosionEffect;                                    // +0x4C particle effect of explosions on it
    int decal;                                              // +0x50 bullet hole texture (0..8), -1 none
    // Scorch mark of explosions: 0 = x_expl00, 1..6 = x_blood00..05.
    int explosionDecal;                                     // +0x54
    int unknown58;                                          // (0)
    int unknown5C;                                          // (0 or 1; not read)
    uint8_t unknown60[0x78];                                // (0)
    // The vehicles' values (InitCarSurfaces into S_CarSurface).
    float carFriction;                                      // +0xD8
    float carBounce;                                        // +0xDC
    float carUnknownE0;                                     // +0xE0
    float carUnknownE4;                                     // +0xE4
    float carUnknownE8;                                     // +0xE8
    float carUnknownEC;                                     // +0xEC
    float carUnknownF0;                                     // +0xF0
    int carDustEffect;                                      // +0xF4
    int carSkidEffect;                                      // +0xF8
    int carContactEffect;                                   // +0xFC
};
static_assert(sizeof(S_MaterialDef) == 0x100, "S_MaterialDef layout");

constexpr uint32_t MATERIAL_IMPENETRABLE = 0xFFFFFFFF;

// Material ids the code names itself.
enum : int {
    MATERIAL_NONE = -1,
    MATERIAL_HELMET = 12,                                   // what a bullet in a worn helmet hits
};

// (Port) A volume's flags have 8 bits for the material.
constexpr int MAX_MATERIALS = 256;

// tables\hdmaterials.def with materials.toml's changes, loaded by LoadMaterialTables() (0x0071fd80).
extern S_MaterialDef *g_materials;                          // 0x0097b9b4
extern uint32_t g_materialCount;                            // 0x0097b9b8

// ---- (Port) what the original's code has by the materials' numbers: data/tables/materials.toml -----------------------

enum E_MaterialBorder : int {
    MATERIAL_NO_BORDER,
    MATERIAL_BORDER_STOPS_SHOTS,                            // ends shots silently
    MATERIAL_BORDER_PASSES_SHOTS,                           // ignored by shots
};

enum E_MaterialFootprint : int {
    MATERIAL_FOOTPRINT_NONE,
    MATERIAL_FOOTPRINT_SNOW,
    MATERIAL_FOOTPRINT_SAND,
    MATERIAL_FOOTPRINT_DIRT,
};

enum E_MaterialDamage : int {
    MATERIAL_DAMAGE_ENVIRONMENT,                            // HIT_ENVIRONMENT
    MATERIAL_DAMAGE_COLD_WATER,                             // HIT_COLD_WATER, to who swims in it
    MATERIAL_DAMAGE_SWAMP,                                  // HIT_SWAMP
};

struct S_MaterialRules {
    bool water = false;                                     // cars and loose objects sink into it
    bool minefield = false;                                 // blows up under humans, in single player under wheels
    bool alwaysSolid = false;                               // a loose object always meets it, an actor's too
    bool fragile = false;                                   // a destructible part a grenade's touch destroys
    int border = MATERIAL_NO_BORDER;                        // E_MaterialBorder: an invisible wall of the level
    float groundDamage = 0.0f;                              // to a human on it, for each ms; -1 kills
    float dogGroundDamage = 0.0f;                           // the same to a dog
    int groundDamageKind = MATERIAL_DAMAGE_ENVIRONMENT;     // E_MaterialDamage
    float bodyBounce = 1.0f;                                // how much of its speed into it a falling body keeps
    bool strafeShots = false;                               // an attacking plane's shots land there
    // What is only seen and heard.
    bool strafeDust = false;                                // an attacking plane raises dust
    bool stepDust = false;                                  // other players' and soldiers' steps raise dust
    int footprint = MATERIAL_FOOTPRINT_NONE;                // E_MaterialFootprint
    bool passEffect = false;                                // hit sound and effect of a projectile that passes through
    bool tyreSqueal = false;
    bool skidMarks = false;
    float soundAbsorption[3] = {0.08f, 0.10f, 0.12f};       // low, middle, high: the rooms' reverb (room_acoustics.cpp)
};

// By the material; the last is for any other number. Loaded with g_materials.
extern S_MaterialRules g_materialRules[MAX_MATERIALS + 1];

// Any number: one past the table has its rules as well (the original's code knows some), MATERIAL_NONE has none.
inline const S_MaterialRules &GetMaterialRules(int material)
{
    return g_materialRules[material >= 0 && material < MAX_MATERIALS ? material : MAX_MATERIALS];
}

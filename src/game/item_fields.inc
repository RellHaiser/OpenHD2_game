// (Port) Every value of Tables\items.sav by the name it has in items.toml. The game includes this file (item_table.cpp);
// the converter, tools/tables/convert_items.py, reads it as text: one entry a line, with no expressions but numbers.
//
// ITEM_COMPONENT(part, key, size)
//     A component: items.sav's number for it is its place here, from 1; `size` the bytes of its stream.
// ITEM_FIELD(part, key, type, offset, default, names, use)
//     `part`: HEAD (every item), AMMO, ANIMATED or STATIC (a record type's own), WEAPON (what the components MELEE, MINE,
//     PROJECTILE and FIREARM begin with), or a component. `offset`: in the record's stream for HEAD, else in the part's.
//     `type`: STRING20 and STRING8 (that many bytes; the first with its end), NOTE (20 bytes the game does not load), INT,
//     FLOAT, BOOL. `default`: a new item's or component's. `names`: the ITEM_NAMEs its numbers have, or NONE.
//     `use`: RULE, or LOOK for what only shows or sounds (names, texts, pictures, models, sounds, effects), which the
//     players of a network game may have different (ItemTableChecksum).
// ITEM_NAME(names, name, number)
#ifndef ITEM_COMPONENT
#define ITEM_COMPONENT(part, key, size)
#endif
#ifndef ITEM_FIELD
#define ITEM_FIELD(part, key, type, offset, default_value, names, use)
#endif
#ifndef ITEM_NAME
#define ITEM_NAME(names, name, number)
#endif

ITEM_COMPONENT(MELEE, "melee", 0x24)
ITEM_COMPONENT(MINE, "mine", 0x28)
ITEM_COMPONENT(PROJECTILE, "projectile", 0x88)
ITEM_COMPONENT(FIREARM, "firearm", 0x80)
ITEM_COMPONENT(SCOPE, "scope", 0x10)
ITEM_COMPONENT(UNIFORM, "uniform", 0x0C)
ITEM_COMPONENT(MEDKIT, "medkit", 0x0C)
ITEM_COMPONENT(BACKPACK, "backpack", 0x1C)
ITEM_COMPONENT(HEADGEAR, "headgear", 0x10)
ITEM_COMPONENT(SPECIAL, "special", 0x00)

ITEM_FIELD(HEAD, "name", NOTE, 0x50, 0, NONE, LOOK)
ITEM_FIELD(HEAD, "text", INT, 0x64, 0, NONE, LOOK)
ITEM_FIELD(HEAD, "model", STRING20, 0x28, 0, NONE, LOOK)
ITEM_FIELD(HEAD, "fpv_model", STRING20, 0x00, 0, NONE, LOOK)
ITEM_FIELD(HEAD, "image", STRING20, 0x14, 0, NONE, LOOK)
ITEM_FIELD(HEAD, "weight", FLOAT, 0x68, 0, NONE, RULE)
ITEM_FIELD(HEAD, "size", INT, 0x6C, 0, NONE, RULE)
ITEM_FIELD(HEAD, "team", INT, 0x7C, 2, TEAMS, RULE)
ITEM_FIELD(HEAD, "category", INT, 0x70, 0, NONE, RULE)
ITEM_FIELD(HEAD, "shell_sound", INT, 0x74, -1, NONE, LOOK)
ITEM_FIELD(HEAD, "armed_sound", INT, 0x78, -1, NONE, LOOK)
ITEM_FIELD(HEAD, "pouch", INT, 0x3C, 0, NONE, RULE)

ITEM_FIELD(AMMO, "rounds", FLOAT, 0x00, 1, NONE, RULE)

ITEM_FIELD(ANIMATED, "carry_mode", INT, 0x00, 6, CARRY_MODES, RULE)
ITEM_FIELD(ANIMATED, "behaviour", INT, 0x04, 0, BEHAVIOURS, RULE)
ITEM_FIELD(ANIMATED, "attachment", INT, 0x08, 0, ATTACHMENTS, RULE)
ITEM_FIELD(ANIMATED, "ammo_item", INT, 0x0C, -1, NONE, RULE)

ITEM_FIELD(STATIC, "carry_mode", INT, 0x00, 6, CARRY_MODES, RULE)
ITEM_FIELD(STATIC, "behaviour", INT, 0x04, 20, BEHAVIOURS, RULE)
ITEM_FIELD(STATIC, "unknown_5c", INT, 0x08, 0, NONE, RULE)
ITEM_FIELD(STATIC, "headgear_item", INT, 0x0C, -1, NONE, RULE)
ITEM_FIELD(STATIC, "unknown_64", INT, 0x10, -1, NONE, RULE)

ITEM_FIELD(WEAPON, "unknown_0c", FLOAT, 0x08, 1, NONE, RULE)
ITEM_FIELD(WEAPON, "damage", FLOAT, 0x0C, 0, NONE, RULE)
ITEM_FIELD(WEAPON, "shot_sound", INT, 0x10, -1, NONE, LOOK)
ITEM_FIELD(WEAPON, "attack_delay", FLOAT, 0x14, 0, NONE, RULE)
ITEM_FIELD(WEAPON, "effect", INT, 0x18, 0, NONE, LOOK)
ITEM_FIELD(WEAPON, "can_reload", BOOL, 0x1C, 1, NONE, RULE)

ITEM_FIELD(MELEE, "ideal_range", FLOAT, 0x20, 0, NONE, RULE)

ITEM_FIELD(MINE, "unknown_24", INT, 0x20, -1, NONE, RULE)
ITEM_FIELD(MINE, "explosion_radius", FLOAT, 0x24, 0, NONE, RULE)

ITEM_FIELD(PROJECTILE, "short_name", STRING8, 0x20, 0, NONE, LOOK)
ITEM_FIELD(PROJECTILE, "projectile_type", INT, 0x28, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "reload_sound", INT, 0x2C, -1, NONE, LOOK)
ITEM_FIELD(PROJECTILE, "reload_time", FLOAT, 0x30, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "muzzle_velocity", FLOAT, 0x34, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "ideal_range", FLOAT, 0x38, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "damage_falloff", FLOAT, 0x3C, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "aimed_dispersion", FLOAT, 0x40, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "unknown_48", FLOAT, 0x44, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "fuse_time", INT, 0x48, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "unknown_50", INT, 0x4C, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "explosion_effect", INT, 0x50, 0, NONE, LOOK)
ITEM_FIELD(PROJECTILE, "explosion_sound", INT, 0x54, -1, NONE, LOOK)
ITEM_FIELD(PROJECTILE, "explosion_damage", FLOAT, 0x58, 0, NONE, RULE)
ITEM_FIELD(PROJECTILE, "explosion_radius", FLOAT, 0x5C, 0, NONE, RULE)

ITEM_FIELD(FIREARM, "unknown_24", INT, 0x20, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "projectile_type", INT, 0x24, 2, NONE, RULE)
ITEM_FIELD(FIREARM, "reload_sound", INT, 0x28, -1, NONE, LOOK)
ITEM_FIELD(FIREARM, "reload_time", FLOAT, 0x2C, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "muzzle_velocity", FLOAT, 0x30, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "ideal_range", FLOAT, 0x34, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "damage_falloff", FLOAT, 0x38, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "aimed_dispersion", FLOAT, 0x3C, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "unknown_44", FLOAT, 0x40, 0, NONE, RULE)
ITEM_FIELD(FIREARM, "last_shot_sound", INT, 0x44, -1, NONE, LOOK)
ITEM_FIELD(FIREARM, "bolt_sound", INT, 0x48, -1, NONE, LOOK)
ITEM_FIELD(FIREARM, "short_name", STRING8, 0x4C, 0, NONE, LOOK)
ITEM_FIELD(FIREARM, "unknown_58", FLOAT, 0x54, 1, NONE, RULE)

ITEM_FIELD(SCOPE, "aim_mode", INT, 0x08, 6, AIM_MODES, RULE)
ITEM_FIELD(SCOPE, "fov_factor", FLOAT, 0x0C, 1, NONE, RULE)

ITEM_FIELD(UNIFORM, "disguise_side", INT, 0x08, 2, SIDES, RULE)

ITEM_FIELD(MEDKIT, "healing_capacity", FLOAT, 0x08, 0, NONE, RULE)

ITEM_FIELD(BACKPACK, "kind", INT, 0x08, 0, BACKPACKS, RULE)
ITEM_FIELD(BACKPACK, "max_weight", FLOAT, 0x0C, 0, NONE, RULE)
ITEM_FIELD(BACKPACK, "capacity", FLOAT, 0x10, 0, NONE, RULE)
ITEM_FIELD(BACKPACK, "max_item_size", INT, 0x14, 0, NONE, RULE)
ITEM_FIELD(BACKPACK, "unknown_1c", FLOAT, 0x18, 0, NONE, RULE)

ITEM_FIELD(HEADGEAR, "kind", INT, 0x08, 0, HEADGEAR, RULE)
ITEM_FIELD(HEADGEAR, "protection", FLOAT, 0x0C, 0, NONE, RULE)

ITEM_NAME(TEAMS, "allied", 0)
ITEM_NAME(TEAMS, "axis", 1)
ITEM_NAME(TEAMS, "all", 2)
ITEM_NAME(TEAMS, "none", 3)

ITEM_NAME(CARRY_MODES, "fixed", 0)
ITEM_NAME(CARRY_MODES, "smg", 1)
ITEM_NAME(CARRY_MODES, "sidearm", 2)
ITEM_NAME(CARRY_MODES, "rifle", 3)
ITEM_NAME(CARRY_MODES, "lmg", 4)
ITEM_NAME(CARRY_MODES, "launcher", 5)
ITEM_NAME(CARRY_MODES, "equipment", 6)

ITEM_NAME(BEHAVIOURS, "melee", 0)
ITEM_NAME(BEHAVIOURS, "unknown_1", 1)
ITEM_NAME(BEHAVIOURS, "sidearm", 2)
ITEM_NAME(BEHAVIOURS, "smg", 3)
ITEM_NAME(BEHAVIOURS, "rifle", 4)
ITEM_NAME(BEHAVIOURS, "lmg", 5)
ITEM_NAME(BEHAVIOURS, "launcher", 6)
ITEM_NAME(BEHAVIOURS, "unknown_7", 7)
ITEM_NAME(BEHAVIOURS, "fixed", 8)
ITEM_NAME(BEHAVIOURS, "thrown", 9)
ITEM_NAME(BEHAVIOURS, "mine", 10)
ITEM_NAME(BEHAVIOURS, "sticky_charge", 11)
ITEM_NAME(BEHAVIOURS, "assault", 12)
ITEM_NAME(BEHAVIOURS, "medkit", 13)
ITEM_NAME(BEHAVIOURS, "binoculars", 14)
ITEM_NAME(BEHAVIOURS, "uniform", 15)
ITEM_NAME(BEHAVIOURS, "headgear", 16)
ITEM_NAME(BEHAVIOURS, "backpack", 17)
ITEM_NAME(BEHAVIOURS, "compass_camera", 18)
ITEM_NAME(BEHAVIOURS, "wire_cutter", 19)
ITEM_NAME(BEHAVIOURS, "respawning", 20)
ITEM_NAME(BEHAVIOURS, "mission_explosive", 21)
ITEM_NAME(BEHAVIOURS, "key", 22)

ITEM_NAME(ATTACHMENTS, "none", 0)
ITEM_NAME(ATTACHMENTS, "scope", 1)
ITEM_NAME(ATTACHMENTS, "silencer", 2)

ITEM_NAME(AIM_MODES, "arisaka", 0)
ITEM_NAME(AIM_MODES, "k98", 1)
ITEM_NAME(AIM_MODES, "springfield", 2)
ITEM_NAME(AIM_MODES, "lee_enfield", 3)
ITEM_NAME(AIM_MODES, "binoculars", 4)
ITEM_NAME(AIM_MODES, "iron_sights", 5)
ITEM_NAME(AIM_MODES, "none", 6)

ITEM_NAME(SIDES, "allied", 0)
ITEM_NAME(SIDES, "axis", 1)
ITEM_NAME(SIDES, "neutral", 2)

ITEM_NAME(BACKPACKS, "backpack", 0)
ITEM_NAME(BACKPACKS, "radio", 1)
ITEM_NAME(BACKPACKS, "aqualung", 2)

ITEM_NAME(HEADGEAR, "helmet", 0)
ITEM_NAME(HEADGEAR, "field_cap", 1)
ITEM_NAME(HEADGEAR, "cap", 2)

#undef ITEM_COMPONENT
#undef ITEM_FIELD
#undef ITEM_NAME

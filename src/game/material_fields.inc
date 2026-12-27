// The values of a record of tables\hdmaterials.def: their keys in materials.toml and their places in the record
// (docs/Data_Tables.md). material_table.cpp reads and changes the records by this list, and tools/tables/convert_materials.py
// translates a table by it. That script reads this file as text: an entry is one line, with nothing after it.
//
// MATERIAL_FIELD(key, type, offset, default, use)
//   type: NOTE (32 bytes in the original's Windows code page: only for who reads the file), INT, FLOAT, COST (INT, with -1
//       as "impenetrable")
//   default: a new material's value
//   use: RULE (players of a network game need the same: it is in the checksum), LOOK (sounds, effects, or not used)
//
// 0x60 to 0xD7 are 0 in every known table and nothing reads them: they have no key.

#ifndef MATERIAL_FIELD
#define MATERIAL_FIELD(key, type, offset, start, use)
#endif

MATERIAL_FIELD("name", NOTE, 0x00, 0, LOOK)
MATERIAL_FIELD("footstep_sound", INT, 0x20, -1, LOOK)
MATERIAL_FIELD("dog_footstep_sound", INT, 0x24, -1, LOOK)
MATERIAL_FIELD("absorption", INT, 0x28, 0, RULE)
MATERIAL_FIELD("penetration_cost", COST, 0x2C, -1, RULE)
MATERIAL_FIELD("hit_sound", INT, 0x30, -1, LOOK)
MATERIAL_FIELD("alternate_hit_sound", INT, 0x34, -1, LOOK)
MATERIAL_FIELD("unknown_38", INT, 0x38, 0, LOOK)
MATERIAL_FIELD("hit_effect", INT, 0x3C, 0, LOOK)
MATERIAL_FIELD("unknown_40", INT, 0x40, 0, LOOK)
MATERIAL_FIELD("unknown_44", INT, 0x44, 0, LOOK)
MATERIAL_FIELD("unknown_48", INT, 0x48, 0, LOOK)
MATERIAL_FIELD("explosion_effect", INT, 0x4C, 0, LOOK)
MATERIAL_FIELD("decal", INT, 0x50, -1, LOOK)
MATERIAL_FIELD("explosion_decal", INT, 0x54, 0, LOOK)
MATERIAL_FIELD("unknown_58", INT, 0x58, 0, LOOK)
MATERIAL_FIELD("unknown_5c", INT, 0x5C, 0, LOOK)
MATERIAL_FIELD("car_friction", FLOAT, 0xD8, 0, RULE)
MATERIAL_FIELD("car_bounce", FLOAT, 0xDC, 0, RULE)
MATERIAL_FIELD("car_unknown_e0", FLOAT, 0xE0, 0, RULE)
MATERIAL_FIELD("car_unknown_e4", FLOAT, 0xE4, 0, RULE)
MATERIAL_FIELD("car_unknown_e8", FLOAT, 0xE8, 0, RULE)
MATERIAL_FIELD("car_unknown_ec", FLOAT, 0xEC, 0, RULE)
MATERIAL_FIELD("car_unknown_f0", FLOAT, 0xF0, 0, RULE)
MATERIAL_FIELD("car_dust_effect", INT, 0xF4, 0, LOOK)
MATERIAL_FIELD("car_skid_effect", INT, 0xF8, 0, LOOK)
MATERIAL_FIELD("car_contact_effect", INT, 0xFC, 0, LOOK)

#undef MATERIAL_FIELD

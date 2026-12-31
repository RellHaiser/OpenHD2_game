// The game's archives in the order in which they are searched, with their keys (MountDataArchives 0x006dba30, DS 0x00724b50; hd2mod
// reads them too).
#pragma once

#include <cstdint>

struct S_DataArchive {
    const char *name;
    uint32_t low, high;                                 // the key
};

constexpr int DATA_ARCHIVE_COUNT = 16;
constexpr int DATA_ARCHIVE_LEFT_OUT = 4;                // one left out of the release
constexpr int DATA_ARCHIVE_LANGUAGE = 5;                // Lang<language>.dta; without it the next one, the English
constexpr S_DataArchive DATA_ARCHIVES[DATA_ARCHIVE_COUNT] = {
    {"PatchX03.dta", 0xA0A0A0A4, 0xA0A0A0A0}, {"PatchX02.dta", 0xA0A0A0A3, 0xA0A0A0A0}, {"PatchX01.dta", 0xA0A0A0A2, 0xA0A0A0A0},
    {"SabreSquadron.dta", 0xA0A0A0A1, 0xA0A0A0A0}, {"", 0xA0A0A0F1, 0xA0A0A0A0}, {"", 0xA0A0A0A0, 0xA0A0A0A0},
    {"LangEnglish.dta", 0xA0A0A0A0, 0xA0A0A0A0}, {"Patch.dta", 0x5D805270, 0x10ACB252}, {"Models.dta", 0x5D805259, 0x10ACB252},
    {"Missions.dta", 0x7654A3F0, 0x22BCDA98}, {"Maps.dta", 0xB438D0A5, 0xF26527FA}, {"Sounds.dta", 0x4FE85106, 0x8D2965CA},
    {"Scripts.dta", 0x0AB4E72D, 0xCF761298}, {"Others.dta", 0xEA85902A, 0x65F7AB23}, {"Maps_C.dta", 0xB038D0A0, 0xE26520FA},
    {"Maps_U.dta", 0xB038D1A1, 0xF26520FA},
};

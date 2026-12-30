// The original's tables, translated into the files of Tables\OpenHD2 (docs/Data_Tables.md).
#pragma once

#include <string>
#include <vector>

#include "table_text.h"

// A file of Tables\OpenHD2 and the original's files that it is made of.
struct S_Converter {
    const char *table;                                  // "items"
    std::vector<const char *> files;                    // "Tables\\items.sav" ...
    // `base`: only what is different from these files; null: all of it. `codePage`: of the names.
    S_Converted (*convert)(const Files &files, const Files *base, int codePage);
};
const std::vector<S_Converter> &Converters();

S_Converted ConvertItems(const Files &files, const Files *base, int codePage);
S_Converted ConvertMaterials(const Files &files, const Files *base, int codePage);
S_Converted ConvertCameras(const Files &files, const Files *base, int codePage);
S_Converted ConvertAirSupport(const Files &files, const Files *base, int codePage);
S_Converted ConvertAnimations(const Files &files, const Files *base, int codePage);
S_Converted ConvertFpvAnimations(const Files &files, const Files *base, int codePage);
S_Converted ConvertSounds(const Files &files, const Files *base, int codePage);
S_Converted ConvertMaps(const Files &files, const Files *base, int codePage);
S_Converted ConvertParticles(const Files &files, const Files *base, int codePage);
S_Converted ConvertCarEffects(const Files &files, const Files *base, int codePage);
S_Converted ConvertTyres(const Files &files, const Files *base, int codePage);
S_Converted ConvertRoster(const Files &files, const Files *base, int codePage);
S_Converted ConvertLoadouts(const Files &files, const Files *base, int codePage);
S_Converted ConvertSpeech(const Files &files, const Files *base, int codePage);
S_Converted ConvertMorphs(const Files &files, const Files *base, int codePage);
S_Converted ConvertCampaigns(const Files &files, const Files *base, int codePage);

// A file of the converter's, which has to be there; those of `base` may be missing.
const std::string &TheFile(const Files &files, const char *name);
// How many records the original's tables have, for hd2mod check.
size_t CountSoldiers(const std::string &humanStore);
size_t CountKits(const std::string &presets);

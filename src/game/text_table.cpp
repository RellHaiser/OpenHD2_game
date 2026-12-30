// The mods' texts (see text_table.h).
#include "game/text_table.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "common/toml_file.h"
#include "game/data_tables.h"
#include "game/game_texts.h"
#include "game/port_texts.h"
#include "game/table_check.h"

namespace {

using namespace table_check;
using toml_file::S_Value;

const char *const SECTION = "texts";
const char *const ENGLISH = "english";

// "7012"; -1 for what is no such number.
int TextNumber(const std::string &key)
{
    if (key.empty() || key.size() > 9 || key.find_first_not_of("0123456789") != std::string::npos ||
        (key.size() > 1 && key[0] == '0'))
        return -1;
    const long number = std::strtol(key.c_str(), nullptr, 10);
    return number <= text_table::LAST_TEXT ? static_cast<int>(number) : -1;
}

void CheckTexts(S_Value &layer, Problems &problems)
{
    Keep(layer, [&problems](const std::string &key, S_Value &section) {
        if (key != SECTION) {
            Say(problems, section, key, "is not known");
            return false;
        }
        if (!IsTable(section, key, problems))
            return false;
        Keep(section, [&](const std::string &number, S_Value &text) {
            const std::string name = key + "." + number;
            if (TextNumber(number) < 0) {
                Say(problems, text, name, "is not a text number: 0 to " + std::to_string(text_table::LAST_TEXT));
                return false;
            }
            return IsRight(IsShownText(text), text, name, "a text in one line", problems);
        });
        return true;
    });
}

// What the game puts something in for: "%s" and "%d" of "%s joined team %d".
std::vector<std::string> Formats(const std::string &text)
{
    std::vector<std::string> formats;
    for (size_t at = text.find('%'); at != std::string::npos; at = text.find('%', at)) {
        const size_t end = text.find_first_not_of("-+#.0123456789lh", at + 1);
        if (end != std::string::npos && std::isalpha(static_cast<unsigned char>(text[end])))
            formats.push_back(text.substr(at, end + 1 - at));
        at = end == at + 1 && text[end] == '%' ? end + 1 : at + 1;      // ("%%" is the sign itself)
    }
    return formats;
}

// The texts of one language's files. `missing`: only those of the numbers that have none.
void ApplyFiles(C_GameTexts &texts, const std::string &files, bool missing, const char *language, bool unicodeFont,
                Problems &problems)
{
    data_tables::S_NewEntries newTexts;
    newTexts.sections = {SECTION};
    newTexts.isNew = [&texts](const std::string &key) { return !texts.Has(TextNumber(key)); };
    const S_Value table = data_tables::Read(("texts\\" + files).c_str(), CheckTexts, problems, newTexts);
    const S_Value *section = table.Find(SECTION);
    if (!section)
        return;
    for (const toml_file::S_Entry &entry : section->entries) {
        const int id = TextNumber(entry.key);
        const bool has = texts.Has(id);
        if (has && missing)
            continue;
        const std::string text = port_texts::ToGameText(entry.value.text, language, unicodeFont);
        // (The game would read what is not there.)
        if (has && Formats(text) != Formats(texts.Get(id).c_str())) {
            std::string wanted;
            for (const std::string &format : Formats(texts.Get(id).c_str()))
                wanted += (wanted.empty() ? "" : ", ") + format;
            Say(problems, entry.value, SECTION + ("." + entry.key),
                wanted.empty() ? "cannot have a % before a letter: the text it is for has none"
                               : "has to have " + wanted + " in this order, as the text it is for");
            continue;
        }
        texts.Set(id, text.c_str());
    }
}

}  // namespace

void text_table::Apply(C_GameTexts &texts, const char *language, bool unicodeFont, Problems &problems)
{
    std::string name = language;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    // (The American edition's language is English too: what a mod says in English counts there.)
    if (name == "englishus")
        ApplyFiles(texts, ENGLISH, false, language, unicodeFont, problems);
    ApplyFiles(texts, name, false, language, unicodeFont, problems);
    if (name != ENGLISH && name != "englishus")
        ApplyFiles(texts, ENGLISH, true, language, unicodeFont, problems);
}

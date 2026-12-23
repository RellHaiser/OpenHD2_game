// Custom campaigns from folders of their own (see campaign_pack.h).
#include "game/campaign_pack.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "common/archive_files.h"
#include "common/ci_path.h"
#include "common/crt.h"
#include "common/os_files.h"
#include "game/items_module.h"
#include "game/profile.h"
#include "game/text_box.h"
#include "game/xml_node.h"

namespace {

const char *const PACKS_DIRECTORY = "Campaigns";
const char *const PACK_FILE = "campaign.xml";
const char *const PACKS_LOG = "Campaigns\\campaigns.log";
// Of a folder, an id (a part of saved games' names) and a file with its folder (the engine's buffers have 256).
constexpr size_t MAX_FOLDER = 64, MAX_ID = 40, MAX_PATH_LENGTH = 200;
constexpr int MAX_MISSIONS = 99;                        // (saved games' names: two digits)
constexpr int MAX_ITEM_COUNT = 9999;
constexpr long MAX_NUMBER = 999999;
// The description's task list: its heading ("Mission Objectives:") and at most this many lines.
constexpr int TEXT_OBJECTIVES = 4504, MAX_TASKS = 5;
constexpr int CAMOUFLAGES = 2;
// The equipment screens: with the mission's items, or with what the squad brought back.
constexpr int EQUIPMENT_FULL = C_CampaignScreen::KIND_EQUIPMENT,
              EQUIPMENT_CHANGE = C_CampaignScreen::KIND_EQUIPMENT_CHANGE;

// --- the texts' characters ----------------------------------------------------------------------

// Windows-1250's characters from 0x80 on (0: none).
const uint16_t CODE_PAGE_1250[128] = {
    0x20AC, 0, 0x201A, 0, 0x201E, 0x2026, 0x2020, 0x2021, 0, 0x2030, 0x0160, 0x2039,
    0x015A, 0x0164, 0x017D, 0x0179, 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0, 0x2122, 0x0161, 0x203A, 0x015B, 0x0165, 0x017E, 0x017A, 0x00A0, 0x02C7, 0x02D8, 0x0141,
    0x00A4, 0x0104, 0x00A6, 0x00A7, 0x00A8, 0x00A9, 0x015E, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x017B,
    0x00B0, 0x00B1, 0x02DB, 0x0142, 0x00B4, 0x00B5, 0x00B6, 0x00B7, 0x00B8, 0x0105, 0x015F, 0x00BB,
    0x013D, 0x02DD, 0x013E, 0x017C, 0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E, 0x0110, 0x0143, 0x0147, 0x00D3,
    0x00D4, 0x0150, 0x00D6, 0x00D7, 0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
    0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7, 0x010D, 0x00E9, 0x0119, 0x00EB,
    0x011B, 0x00ED, 0x00EE, 0x010F, 0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
    0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9,
};

// Windows-1252 differs from Unicode's first 256 only in 0x80 .. 0x9F.
struct S_CodePageCharacter {
    uint16_t code;
    char byte;
};
const S_CodePageCharacter CODE_PAGE_1252[] = {
    {0x20AC, '\x80'}, {0x0160, '\x8A'}, {0x0152, '\x8C'}, {0x017D, '\x8E'}, {0x0161, '\x9A'},
    {0x0153, '\x9C'}, {0x017E, '\x9E'}, {0x0178, '\x9F'},
};

// The code point at `text` (a sequence HasUtf8Sequences accepted), `text` moved past it.
uint32_t ReadUtf8(const unsigned char *&text)
{
    const unsigned char lead = *text++;
    int trailing = lead < 0xC0 ? 0 : lead < 0xE0 ? 1 : lead < 0xF0 ? 2 : 3;
    uint32_t code = trailing == 0 ? lead : lead & (0x3F >> trailing);
    for (; trailing > 0; --trailing)
        code = code << 6 | (*text++ & 0x3F);
    return code;
}

// UTF-8 as the game's texts are in the player's language: UTF-8 with the Unicode font, else one byte a character.
// Text that is not UTF-8 stays (saved in the game's code page).
std::string ToGameText(const std::string &text)
{
    if (g_gameProfile.UsesUnicodeFont() || !HasUtf8Sequences(text.c_str()))
        return text;
    const bool eastern = g_gameProfile.IsLanguage("Czech") || g_gameProfile.IsLanguage("Polish") ||
                         g_gameProfile.IsLanguage("Hungarian") || g_gameProfile.IsLanguage("Slovak");
    std::string out;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text.c_str()); *p;) {
        const bool single = *p < 0x80;
        const uint32_t code = ReadUtf8(p);
        // (The fonts have no typographic quotes and dashes.)
        if (code < 0x80)                                // (longer than it need be: no character, nor a NUL)
            out += single ? static_cast<char>(code) : '?';
        else if (code == 0x2018 || code == 0x2019 || code == 0x201A)
            out += '\'';
        else if (code == 0x201C || code == 0x201D || code == 0x201E)
            out += '"';
        else if (code == 0x2013 || code == 0x2014)
            out += '-';
        else if (code == 0x2026)
            out += "...";
        else if (code == 0xA0)
            out += ' ';
        else if (eastern) {
            const uint16_t *end = CODE_PAGE_1250 + 128, *at = std::find(CODE_PAGE_1250, end, code);
            out += at == end ? '?' : static_cast<char>(0x80 + (at - CODE_PAGE_1250));
        } else if (code > 0xA0 && code < 0x100) {
            out += static_cast<char>(code);
        } else {
            char byte = '?';
            for (const S_CodePageCharacter &known : CODE_PAGE_1252)
                if (known.code == code)
                    byte = known.byte;
            out += byte;
        }
    }
    return out;
}

// The XML reader leaves entities; runs of white space (line breaks) become one space.
std::string DecodeText(const char *text)
{
    static const struct {
        const char *name;
        char character;
    } ENTITIES[] = {{"&quot;", '"'}, {"&apos;", '\''}, {"&lt;", '<'}, {"&gt;", '>'}, {"&amp;", '&'}};
    std::string out;
    bool space = false;
    while (*text) {
        if (std::isspace(static_cast<unsigned char>(*text))) {
            space = !out.empty();
            ++text;
            continue;
        }
        if (space)
            out += ' ';
        space = false;
        char character = *text;
        size_t length = 1;
        for (const auto &entity : ENTITIES) {
            const size_t size = std::strlen(entity.name);
            if (character == '&' && std::strncmp(text, entity.name, size) == 0) {
                character = entity.character;
                length = size;
                break;
            }
        }
        out += character;
        text += length;
    }
    return out;
}

std::string Lowercase(const char *text)
{
    std::string out = text;
    for (char &c : out)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// --- the reader ---------------------------------------------------------------------------------

class C_PacksReader {
public:
    void Read(std::vector<std::unique_ptr<S_CampaignPack>> &packs);

private:
    // A line of the log about the pack being read.
    void Note(const std::string &text) { m_log += "  " + m_folder + ": " + text + "\n"; }
    // The same, and false.
    bool Fail(const std::string &text)
    {
        Note(text + " Not loaded.");
        return false;
    }
    bool ReadPack(S_CampaignPack &pack);
    bool ReadOperation(const C_XmlNode *node, S_CampaignPack &pack);
    bool ReadMission(const C_XmlNode *node, S_PackMission &mission);
    bool ReadEquipment(const C_XmlNode *node, S_PackMission &mission);
    // An item and its count (`known`: the element's attributes). False: neither good, noted.
    // A whole number from 0 on, and nothing after it; else `number` stays.
    static bool ReadNumber(const char *text, int &number);
    // An item that the game does not have (it is dropped when the equipment screen is built).
    void NoteItem(int type);
    bool ReadItem(const C_XmlNode *node, const char *known, S_CampaignItem &item);
    void ReadKit(const C_XmlNode *node, S_PackMission &mission);
    void ReadNumberedTexts(const char *language);
    // Attributes that are not among `known` ("a b c "), and elements nobody reads, are only noted: a slip of the pen.
    void CheckAttributes(const C_XmlNode *node, const char *known);
    void NoteElement(const C_XmlNode *node, const C_XmlNode *parent);

    // A text of the file, its entities and characters the game's; "#123": text 123 of the pack's text files.
    std::string Text(const char *raw);
    std::string AttributeText(const C_XmlNode *node, const char *name);
    static bool IsSet(const C_XmlNode *node, const char *name);
    enum E_FileKind { FILE_PICTURE, FILE_VIDEO };
    struct S_Folder {
        std::string name;
        std::string archive;                            // the archive it is in; empty: on the disk
    };
    // The folders of Campaigns, on the disk and in the archives.
    void FindFolders(std::vector<S_Folder> &folders);
    // A picture or video: the pack's own (with its folder) if there is one, else the game's; none there: noted.
    C_str File(const C_XmlNode *node, const char *name, E_FileKind kind);
    // A new text of the game's.
    int AddText(const std::string &text);

    S_CampaignPack *m_pack = nullptr;
    std::string m_folder;
    std::string m_log;
    std::vector<bool> m_itemTypes;                      // (empty: not known)
    int m_nextText = FIRST_PACK_TEXT;
    int m_missions = 0;
};

int C_PacksReader::AddText(const std::string &text)
{
    g_texts.Add(m_nextText, text.c_str(), false);
    return m_nextText++;
}

std::string C_PacksReader::Text(const char *raw)
{
    if (!raw)
        return std::string();
    const std::string text = DecodeText(raw);
    if (text.size() > 1 && text.size() < 10 && text[0] == '#' &&
        text.find_first_not_of("0123456789", 1) == std::string::npos) {
        const int id = std::atoi(text.c_str() + 1);
        if (m_pack->texts.Has(id))
            return m_pack->texts.Get(id).c_str();
        Note("there is no text " + text + ".");
        return text;
    }
    return ToGameText(text);
}

std::string C_PacksReader::AttributeText(const C_XmlNode *node, const char *name)
{
    return Text(node->GetAttribute(name));
}

bool C_PacksReader::IsSet(const C_XmlNode *node, const char *name)
{
    const char *value = node->GetAttribute(name);
    return value && std::atoi(value) != 0;
}

C_str C_PacksReader::File(const C_XmlNode *node, const char *name, [[maybe_unused]] E_FileKind kind)
{
    const char *value = node->GetAttribute(name);
    if (!value || !*value)
        return C_str();
    std::string file = DecodeText(value);
    std::replace(file.begin(), file.end(), '/', '\\');
    const std::string own = std::string(PACKS_DIRECTORY) + "\\" + m_folder + "\\" + file;
    if (file.find("..") != std::string::npos || file.find(':') != std::string::npos || file[0] == '\\' ||
        own.size() > MAX_PATH_LENGTH) {
        Note(std::string(name) + "=\"" + file + "\" is not a file name for a pack.");
        return C_str();
    }
    if (FileInGame(own.c_str()))
        return C_str(own.c_str());
#ifndef HD2_DEDICATED   // (the server shows none, and may not have them)
    // The game's own, where the texture cache and C_VideoState::OpenStream look.
    std::vector<const char *> directories = {"Maps\\", "Maps_C\\", "Maps_U\\", ""};
    if (kind == FILE_VIDEO)
        directories = {file.find('\\') == std::string::npos ? "GameMovie\\" : ""};
    const bool credits = kind == FILE_VIDEO && file.compare(0, 7, "credits") == 0;   // (a text that rolls, no video)
    if (!credits && std::none_of(directories.begin(), directories.end(), [&file](const char *directory) {
            return FileInGame((directory + file).c_str());
        }))
        Note(std::string(name) + "=\"" + file + "\" is neither in the campaign's folder nor among the game's files.");
#endif
    return C_str(file.c_str());
}

void C_PacksReader::CheckAttributes(const C_XmlNode *node, const char *known)
{
    for (const auto &attribute : node->GetAttributes()) {
        const std::string name = std::string(attribute.first.c_str()) + " ";
        const char *at = std::strstr(known, name.c_str());
        if (!at || (at != known && at[-1] != ' '))
            Note(std::string("<") + node->GetName().c_str() + ">: attribute \"" + attribute.first.c_str() +
                 "\" is not known.");
    }
}

void C_PacksReader::NoteElement(const C_XmlNode *node, const C_XmlNode *parent)
{
    Note(std::string("<") + node->GetName().c_str() + "> in <" + parent->GetName().c_str() + "> is not known.");
}

void C_PacksReader::ReadNumberedTexts(const char *language)
{
    const std::string path = std::string(PACKS_DIRECTORY) + "\\" + m_folder + "\\text\\" + language + ".txt";
    if (!FileInGame(path.c_str()))
        return;
    C_GameTexts texts;
    if (!texts.Load(path.c_str()))
        return;
    for (const S_GameText &text : texts.GetTexts()) {
        // (Add leaves out an id already there: a text the first language has.)
        m_pack->texts.Add(text.id, ToGameText(text.text.c_str()).c_str(), false);
        if (g_texts.Has(text.id))
            Note("text " + std::to_string(text.id) + " is one of the game's own, which is shown instead.");
    }
}

bool C_PacksReader::ReadNumber(const char *text, int &number)
{
    if (!text)
        return false;
    char *end = nullptr;
    const long value = std::strtol(text, &end, 10);
    if (end == text || *end || value < 0 || value > MAX_NUMBER)
        return false;
    number = static_cast<int>(value);
    return true;
}

void C_PacksReader::NoteItem(int type)
{
    if (!m_itemTypes.empty() && (static_cast<size_t>(type) >= m_itemTypes.size() || !m_itemTypes[static_cast<size_t>(type)]))
        Note("the game has no item " + std::to_string(type) + ".");
}

bool C_PacksReader::ReadItem(const C_XmlNode *node, const char *known, S_CampaignItem &item)
{
    CheckAttributes(node, known);
    const char *id = node->GetAttribute("item_id"), *count = node->GetAttribute("item_num");
    item.itemId = -1;
    item.count = 1;
    item.ammo = -1;
    item.ammunition = node->IsNamed("AMMO");
    if (ReadNumber(id, item.itemId) && (!count || ReadNumber(count, item.count)) && item.count >= 1 &&
        item.count <= MAX_ITEM_COUNT) {
        NoteItem(item.itemId);
        return true;
    }
    Note(std::string("an ") + node->GetName().c_str() + " without a good item_id and item_num is left out.");
    return false;
}

void C_PacksReader::ReadKit(const C_XmlNode *node, S_PackMission &mission)
{
    CheckAttributes(node, "head uniform hands long_gun backpack ");
    S_PackKit kit;
    const auto place = [this, node](const char *name, int &type) {
        const char *value = node->GetAttribute(name);
        if (!value)
            return;
        if (ReadNumber(value, type))
            NoteItem(type);
        else
            Note(std::string("KIT ") + name + "=\"" + value + "\" is not an item's number.");
    };
    place("head", kit.head);
    place("uniform", kit.uniform);
    place("hands", kit.hands);
    place("long_gun", kit.longGun);
    place("backpack", kit.backpack);
    for (int i = 0; i < node->NumChildren(); ++i) {
        const C_XmlNode *child = node->GetChild(i);
        if (!child->IsNamed("ITEM") && !child->IsNamed("AMMO")) {
            NoteElement(child, node);
            continue;
        }
        S_CampaignItem item = {};
        if (!ReadItem(child, "item_id item_num in ", item))
            continue;
        const char *in = child->GetAttribute("in");
        if (in && std::strcmp(in, "belt") != 0 && std::strcmp(in, "backpack") != 0)
            Note(std::string("in=\"") + in + "\" is neither \"belt\" nor \"backpack\".");
        (in && std::strcmp(in, "backpack") == 0 ? kit.backpackItems : kit.belt).push_back(item);
    }
    mission.kits.push_back(std::move(kit));
}

bool C_PacksReader::ReadEquipment(const C_XmlNode *node, S_PackMission &mission)
{
    CheckAttributes(node, "kind ");
    const char *kind = node->GetAttribute("kind");
    mission.equipment = EQUIPMENT_FULL;
    if (kind && std::strcmp(kind, "change") == 0)
        mission.equipment = EQUIPMENT_CHANGE;
    else if (kind && std::strcmp(kind, "full") != 0)
        return Fail(std::string("EQUIPMENT kind=\"") + kind + "\" is neither \"full\" nor \"change\".");
    for (int i = 0; i < node->NumChildren(); ++i) {
        const C_XmlNode *child = node->GetChild(i);
        if (child->IsNamed("KIT")) {
            ReadKit(child, mission);
            continue;
        }
        const bool required = child->IsNamed("REQUIRED");
        if (!required && !child->IsNamed("ITEM") && !child->IsNamed("AMMO")) {
            NoteElement(child, node);
            continue;
        }
        S_CampaignItem item = {};
        if (!ReadItem(child, "item_id item_num ", item))
            continue;
        if (required)
            mission.required.emplace_back(item.itemId, item.count);
        else
            mission.items.push_back(item);
    }
    return true;
}

bool C_PacksReader::ReadMission(const C_XmlNode *node, S_PackMission &mission)
{
    CheckAttributes(node, "dir name title date image briefing movie squad solo hidden cold camouflage ");
    const char *directory = node->GetAttribute("dir");
    if (!directory || !*directory)
        return Fail("a MISSION has no dir.");
    if (std::strpbrk(directory, "\\/:%") || std::strstr(directory, "..") || std::strlen(directory) > MAX_FOLDER)
        return Fail(std::string("dir=\"") + directory + "\" is not a folder of missions.");
    if (!FileInGame(C_fstr("missions\\%s\\scene2.bin", directory).c_str()))
        return Fail(std::string("there is no mission missions\\") + directory + ".");
    if (++m_missions > MAX_MISSIONS)
        return Fail("more than " + std::to_string(MAX_MISSIONS) + " missions.");
    mission.directory = directory;
    std::string name = AttributeText(node, "name");
    if (name.empty())
        name = directory;
    std::string title = AttributeText(node, "title");
    if (title.empty())
        title = name;
    mission.image = File(node, "image", FILE_PICTURE);
    mission.briefing = File(node, "briefing", FILE_VIDEO);
    mission.movie = File(node, "movie", FILE_VIDEO);
    mission.changeSquad = IsSet(node, "squad");
    mission.solo = IsSet(node, "solo");
    mission.hidden = IsSet(node, "hidden");
    if (node->GetAttribute("cold"))
        mission.cold = IsSet(node, "cold");
    if (const char *camouflage = node->GetAttribute("camouflage")) {
        const int number = std::atoi(camouflage);
        if (std::isdigit(static_cast<unsigned char>(*camouflage)) && number <= CAMOUFLAGES)
            mission.camouflage = number;
        else
            Note(std::string("camouflage=\"") + camouflage + "\" is none of 0, 1 and 2.");
    }

    std::string description, loading;
    std::vector<std::string> tasks;
    for (int i = 0; i < node->NumChildren(); ++i) {
        const C_XmlNode *child = node->GetChild(i);
        if (child->IsNamed("TEXT")) {
            description = Text(child->GetText().c_str());
        } else if (child->IsNamed("LOADING")) {
            loading = Text(child->GetText().c_str());
        } else if (child->IsNamed("OBJECTIVE")) {
            CheckAttributes(child, "text bonus listed ");
            const std::string text = AttributeText(child, "text");
            S_PackObjective objective;
            objective.text = AddText(text);
            objective.bonus = IsSet(child, "bonus");
            mission.objectives.push_back(objective);
            if (child->GetAttribute("listed") ? IsSet(child, "listed") : !objective.bonus)
                tasks.push_back(text);
        } else if (child->IsNamed("EQUIPMENT")) {
            if (!ReadEquipment(child, mission))
                return false;
        } else {
            NoteElement(child, node);
        }
    }
    if (mission.objectives.empty())
        Note(std::string("mission ") + directory + " has no OBJECTIVE: it cannot be won.");
    // (He is picked when leaving the equipment screen.)
    if (mission.solo && !mission.equipment && !m_pack->standalone)
        Note(std::string("mission ") + directory + " is solo without EQUIPMENT: in the campaign the whole squad goes.");

    mission.name = AddText(name);
    mission.loading = AddText(loading.empty() ? description : loading);
    // One after another, up to an empty one (C_MainMenu::OnMissionPick).
    mission.title = AddText(title);
    AddText(AttributeText(node, "date"));
    AddText(description);
    if (!tasks.empty()) {
        AddText(g_texts.Has(TEXT_OBJECTIVES) ? g_texts.Get(TEXT_OBJECTIVES).c_str() : "Mission Objectives:");
        for (size_t i = 0; i < tasks.size() && i < static_cast<size_t>(MAX_TASKS); ++i)
            AddText("\t- " + tasks[i]);
    }
    AddText("");
    return true;
}

bool C_PacksReader::ReadOperation(const C_XmlNode *node, S_CampaignPack &pack)
{
    CheckAttributes(node, "name intro end_image ");
    S_PackOperation operation;
    const std::string name = AttributeText(node, "name");
    operation.name = name.empty() ? pack.name : AddText(name);
    operation.intro = File(node, "intro", FILE_VIDEO);
    operation.endImage = File(node, "end_image", FILE_PICTURE);
    operation.end = !operation.endImage.IsEmpty();
    for (int i = 0; i < node->NumChildren(); ++i) {
        const C_XmlNode *child = node->GetChild(i);
        if (child->IsNamed("END_TEXT")) {
            operation.end = true;
            operation.endText = AddText(Text(child->GetText().c_str()));
            continue;
        }
        if (!child->IsNamed("MISSION")) {
            NoteElement(child, node);
            continue;
        }
        operation.missions.emplace_back();
        if (!ReadMission(child, operation.missions.back()))
            return false;
    }
    if (operation.missions.empty())
        return Fail("an OPERATION has no MISSION.");
    pack.operations.push_back(std::move(operation));
    return true;
}

bool C_PacksReader::ReadPack(S_CampaignPack &pack)
{
    const std::string path = std::string(PACKS_DIRECTORY) + "\\" + m_folder + "\\" + PACK_FILE;
    if (!FileInGame(path.c_str()))
        return Fail(std::string("there is no ") + PACK_FILE + ".");
    C_XmlNode root;
    if (!root.Load(path.c_str())) {
        if (root.GetErrorLine() == 0)
            return Fail(std::string(PACK_FILE) + " cannot be read, or is larger than 1 MB.");
        return Fail("line " + std::to_string(root.GetErrorLine()) +
                    " or the one before it: not XML in UTF-8, or a tag longer than 255 characters.");
    }
    if (!root.IsNamed("CAMPAIGN"))
        return Fail("the file's first element is not CAMPAIGN.");
    CheckAttributes(&root, "id name type modes image outro ");

    const char *id = root.GetAttribute("id");
    if (!id || !*id)
        return Fail("CAMPAIGN has no id.");
    const std::string key = Lowercase(id);
    // (Quick saves are told from the others by "quick" in their names.)
    if (key.size() > MAX_ID || key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-_") != std::string::npos ||
        key.find("quick") != std::string::npos)
        return Fail("id=\"" + std::string(id) + "\": at most " + std::to_string(MAX_ID) +
                    " letters, digits, '.', '-' and '_', without \"quick\".");
    pack.key = key.c_str();

    const char *type = root.GetAttribute("type");
    if (type && std::strcmp(type, "campaign") != 0 && std::strcmp(type, "missions") != 0)
        return Fail(std::string("type=\"") + type + "\" is neither \"campaign\" nor \"missions\".");
    pack.standalone = type && std::strcmp(type, "missions") == 0;

    pack.modes = 1u << PLAY_MODE_CAMPAIGN;
    if (const char *modes = root.GetAttribute("modes")) {
        pack.modes = 0;
        std::string list = Lowercase(modes);
        std::replace(list.begin(), list.end(), ' ', ',');
        for (size_t at = 0; at < list.size();) {
            const size_t end = std::min(list.find(',', at), list.size());
            const std::string mode = list.substr(at, end - at);
            at = end + 1;
            if (mode == "campaign")
                pack.modes |= 1u << PLAY_MODE_CAMPAIGN;
            else if (mode == "lonewolf")
                pack.modes |= 1u << PLAY_MODE_LONE_WOLF;
            else if (mode == "carnage")
                pack.modes |= 1u << PLAY_MODE_CARNAGE;
            else if (!mode.empty())
                Note("mode \"" + mode + "\" is not known.");
        }
        if (!pack.modes)
            return Fail("modes names none of \"campaign\", \"lonewolf\" and \"carnage\".");
    }

    ReadNumberedTexts(g_gameProfile.GetLanguage().c_str());
    if (!g_gameProfile.IsLanguage("english"))
        ReadNumberedTexts("english");
    const std::string name = AttributeText(&root, "name");
    if (name.empty())
        return Fail("CAMPAIGN has no name.");
    pack.name = AddText(name);
    pack.image = File(&root, "image", FILE_PICTURE);
    pack.outro = File(&root, "outro", FILE_VIDEO);
    for (int i = 0; i < root.NumChildren(); ++i) {
        const C_XmlNode *child = root.GetChild(i);
        if (child->IsNamed("TEXT")) {
            pack.description = AddText(Text(child->GetText().c_str()));
        } else if (child->IsNamed(pack.standalone ? "MISSION" : "OPERATION")) {
            if (!pack.standalone) {
                if (!ReadOperation(child, pack))
                    return false;
                continue;
            }
            // (A single mission is also given the equipment of its operation's earlier missions: each its own.)
            S_PackOperation operation;
            operation.missions.emplace_back();
            if (!ReadMission(child, operation.missions.back()))
                return false;
            operation.name = operation.missions.back().name;
            pack.operations.push_back(std::move(operation));
        } else {
            NoteElement(child, &root);
        }
    }
    if (pack.operations.empty())
        return Fail(pack.standalone ? "there is no MISSION in it." : "there is no OPERATION in it.");
    return true;
}

void C_PacksReader::FindFolders(std::vector<S_Folder> &folders)
{
    _finddata_t data;
    const intptr_t handle = FileFindFirst(C_fstr("%s\\*", PACKS_DIRECTORY).c_str(), &data);
    if (handle != -1) {
        do {
            if ((data.attrib & _A_SUBDIR) && data.name[0] != '.')
                folders.push_back({data.name, std::string()});
        } while (FileFindNext(handle, &data) != -1);
        FileFindClose(handle);
    }
    // Those in archives: a folder on the disk too is the same one, each file the disk's if it is there.
    for (const S_ArchiveFile &file : FindArchiveFiles("", PACK_FILE)) {
        const std::string &name = file.name;
        const size_t first = name.find('\\'), last = name.rfind('\\');
        if (_stricmp(name.c_str() + (last == std::string::npos ? 0 : last + 1), PACK_FILE) != 0)
            continue;                                   // (my_campaign.xml)
        if (first == last || first + 1 == name.find('\\', first + 1) || name.find('\\', first + 1) != last ||
            _stricmp(name.substr(0, first).c_str(), PACKS_DIRECTORY) != 0) {
            m_log += "  " + file.archive + ": " + name + " is not in " + PACKS_DIRECTORY + "\\<folder>. Not loaded.\n";
            continue;
        }
        const std::string folder = name.substr(first + 1, last - first - 1);
        const bool known = std::any_of(folders.begin(), folders.end(), [&folder](const S_Folder &other) {
            return _stricmp(other.name.c_str(), folder.c_str()) == 0;
        });
        if (!known && folder[0] != '.')
            folders.push_back({folder, file.archive});
    }
    // The same order everywhere, whatever the file system's.
    std::sort(folders.begin(), folders.end(), [](const S_Folder &a, const S_Folder &b) {
        const std::string first = Lowercase(a.name.c_str()), second = Lowercase(b.name.c_str());
        return first != second ? first < second : a.name < b.name;
    });
}

void C_PacksReader::Read(std::vector<std::unique_ptr<S_CampaignPack>> &packs)
{
    std::vector<S_Folder> folders;
    FindFolders(folders);
    if (folders.empty() && m_log.empty()) {
        DeleteFileAt(PACKS_LOG);                        // (of an earlier start)
        return;
    }
    m_itemTypes = ReadItemTypes();
    for (const auto &[folder, archive] : folders) {
        m_folder = folder;
        m_missions = 0;
        if (folder.size() > MAX_FOLDER || folder.find('%') != std::string::npos) {
            Fail("the folder's name is too long or has a '%'.");
            continue;
        }
        auto pack = std::make_unique<S_CampaignPack>();
        m_pack = pack.get();
        pack->folder = folder.c_str();
        if (!ReadPack(*pack))
            continue;
        const auto same = std::find_if(packs.begin(), packs.end(),
                                       [&pack](const auto &other) { return other->key == pack->key; });
        if (same != packs.end()) {
            Fail(std::string("its id is that of ") + (*same)->folder.c_str() + ".");
            continue;
        }
        Note(std::string("loaded, id ") + pack->key.c_str() + ", " + std::to_string(m_missions) + " mission(s)" +
             (archive.empty() ? "." : ", from " + archive + "."));
        packs.push_back(std::move(pack));
    }
    m_pack = nullptr;
    MakeDirectory(PACKS_DIRECTORY);                     // (not there when all are in archives)
    if (FILE *file = std::fopen(ci_path::Resolve(PACKS_LOG).c_str(), "w")) {
        std::fprintf(file, "Custom campaigns (%s\\<folder>\\%s):\n%s", PACKS_DIRECTORY, PACK_FILE, m_log.c_str());
        std::fclose(file);
    }
}

} // namespace

const std::vector<std::unique_ptr<S_CampaignPack>> &GetCampaignPacks()
{
    static std::vector<std::unique_ptr<S_CampaignPack>> packs;
    static bool read = false;
    if (!read) {
        read = true;
        C_PacksReader().Read(packs);
    }
    return packs;
}

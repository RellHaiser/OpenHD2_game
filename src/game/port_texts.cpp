// The port's own texts (see port_texts.h).
#include "game/port_texts.h"

#include <algorithm>
#include <cctype>
#include <cstdint>

#include "common/crt.h"
#include "game/game_texts.h"

namespace {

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

// The code point at `text`, `text` moved past it. (In a text that is not UTF-8 any, but never past its end.)
uint32_t ReadUtf8(const unsigned char *&text)
{
    const unsigned char lead = *text++;
    int trailing = lead < 0xC0 ? 0 : lead < 0xE0 ? 1 : lead < 0xF0 ? 2 : 3;
    uint32_t code = trailing == 0 ? lead : lead & (0x3F >> trailing);
    for (; trailing > 0 && (*text & 0xC0) == 0x80; --trailing)
        code = code << 6 | (*text++ & 0x3F);
    return code;
}

}  // namespace

std::string port_texts::ToGameText(const std::string &text, const char *language, bool unicodeFont)
{
    if (unicodeFont)
        return text;
    bool eastern = false;
    for (const char *name : {"Czech", "Polish", "Hungarian", "Slovak"})
        eastern |= _stricmp(language, name) == 0;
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

void port_texts::AddTo(C_GameTexts &texts, const char *language, bool unicodeFont)
{
    std::string name = language;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const std::string &file : {BuiltIn(name), BuiltIn("english")}) {
        C_GameTexts own;
        own.AddLines(file);
        for (const S_GameText &text : own.GetTexts())
            texts.Add(text.id, ToGameText(text.text.c_str(), language, unicodeFont).c_str(), false);
    }
}

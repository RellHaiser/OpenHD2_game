#include "game/text_style.h"

#include <vector>

#include "game/menu_tables.h"

namespace {

// The list (0x008ae3f8): the game's styles added on its first use, then the new ones in the first
// free places.
struct S_TextStyles {                                   // 0x14 bytes
    bool loaded = false;                                // +0x00
    std::vector<S_TextStyleDesc *> styles;              // +0x04

    S_TextStyles() = default;                           // 0x00643b30 (static: 0x00643b20)
    S_TextStyles(const S_TextStyles &) = delete;
    S_TextStyles &operator=(const S_TextStyles &) = delete;
    ~S_TextStyles()                                     // 0x00643b80 (at exit: 0x00643b60 / 0x00643b70)
    {
        loaded = false;
        for (size_t i = styles.size(); i-- > 0;)
            delete styles[i];
        styles.clear();
    }

    void AddDefaults()                                  // 0x00642150
    {
        loaded = true;
        for (const S_TextStyleDesc &desc : menu_tables::TextStyles().menu)   // (text_styles.toml)
            Create(desc);
    }
    int Create(const S_TextStyleDesc &desc)             // 0x006420b0
    {
        if (!loaded)
            AddDefaults();
        auto *style = new S_TextStyleDesc(desc);
        for (size_t i = 0; i < styles.size(); ++i) {
            if (!styles[i]) {
                styles[i] = style;
                return static_cast<int>(i);
            }
        }
        styles.push_back(style);
        return static_cast<int>(styles.size()) - 1;
    }
    bool Release(int style)                             // 0x00641fe0
    {
        if (!loaded)
            AddDefaults();
        if (style < 0 || style > static_cast<int>(styles.size()) - 1)
            return false;
        delete styles[style];
        styles[style] = nullptr;
        // The free places at the end given back (not the first one).
        for (size_t last = styles.size() - 1; !styles[last] && last != 0; --last)
            styles.pop_back();
        return true;
    }
};

S_TextStyles g_textStyles;                              // 0x008ae3f8

} // namespace

int CreateTextStyle(const S_TextStyleDesc &desc)
{
    return g_textStyles.Create(desc);
}

void ReleaseTextStyle(int style)
{
    g_textStyles.Release(style);
}

void LoadTextStyles()
{
    if (!g_textStyles.loaded)
        g_textStyles.AddDefaults();
}

int NumTextStyles()
{
    return static_cast<int>(g_textStyles.styles.size());
}

const S_TextStyleDesc *GetTextStyle(int style)
{
    return style >= 0 && static_cast<size_t>(style) < g_textStyles.styles.size() ? g_textStyles.styles[style] : nullptr;
}

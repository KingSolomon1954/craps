//----------------------------------------------------------------
//
// File: HandItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/HandItems.h>
#include <algorithm>
#include <array>

using namespace Gui;

namespace {

struct StyleItem { ThrowStyle style; char key; };
constexpr std::array<StyleItem, 6> styleItems
{{
    { ThrowStyle::WallSmacker, 'w' },
    { ThrowStyle::FistShaker,  'f' },
    { ThrowStyle::HandSpread,  'h' },
    { ThrowStyle::TwoFinger,   't' },
    { ThrowStyle::Lob,         'l' },
    { ThrowStyle::Backhand,    'b' }
}};

struct SkinItem { SkinTone skin; char key; };
constexpr std::array<SkinItem, 3> skinItems
{{
    { SkinTone::Light,  '1' },
    { SkinTone::Medium, '2' },
    { SkinTone::Dark,   '3' }
}};

} // namespace

//----------------------------------------------------------------

Menu
Gui::handMenu(HandLook now)
{
    Menu menu;
    menu.title = "Your Throwing Hand";
    for (const auto& [style, key] : styleItems)
    {
        menu.items.push_back({key, wordsFor(style), "", style == now.style});
    }
    menu.items.push_back({0, "Skin Tone"});
    for (const auto& [skin, key] : skinItems)
    {
        menu.items.push_back({key, wordsFor(skin), "", skin == now.skin});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

HandChange
Gui::handChangeFor(char key)
{
    if (const auto it = std::ranges::find(styleItems, key, &StyleItem::key);
        it != styleItems.end()) return {.style = it->style};
    if (const auto it = std::ranges::find(skinItems, key, &SkinItem::key);
        it != skinItems.end()) return {.skin = it->skin};
    return {};
}

//----------------------------------------------------------------

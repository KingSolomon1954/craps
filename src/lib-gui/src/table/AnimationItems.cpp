//----------------------------------------------------------------
//
// File: AnimationItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/AnimationItems.h>
#include <algorithm>
#include <array>
#include <string>

using namespace Gui;
using Ctrl::AnimationSpeed;

namespace {

struct Item { AnimationSpeed speed; char key; const char* words; };
constexpr std::array<Item, 4> items
{{
    { AnimationSpeed::Slow,   's', "Slow" },
    { AnimationSpeed::Normal, 'n', "Normal" },
    { AnimationSpeed::Fast,   'f', "Fast" },
    { AnimationSpeed::Off,    'o', "Off, no dice window" }
}};

} // namespace

//----------------------------------------------------------------

Menu
Gui::animationMenu(AnimationSpeed now)
{
    Menu menu;
    menu.title = "Animation Speed";
    for (const Item& item : items)
    {
        menu.items.push_back({item.key, item.words, "", item.speed == now});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

std::optional<AnimationSpeed>
Gui::animationFor(char key)
{
    const auto it = std::ranges::find(items, key, &Item::key);
    if (it == items.end()) return std::nullopt;
    return it->speed;
}

//----------------------------------------------------------------

Menu
Gui::diceStayMenu(float now)
{
    Menu menu;
    menu.title = "Dice Window Stays";
    for (char key = '1'; key <= '5'; ++key)
    {
        menu.items.push_back({key, key == '1' ? "1 second" : std::string(1, key) + " seconds", "",
                              diceStayFor(key) == now});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

std::optional<float>
Gui::diceStayFor(char key)
{
    if (key < '1' || key > '5') return std::nullopt;
    return static_cast<float>(key - '0');
}

//----------------------------------------------------------------

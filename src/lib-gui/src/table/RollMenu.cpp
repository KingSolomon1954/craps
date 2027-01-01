//----------------------------------------------------------------
//
// File: RollMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/RollMenu.h>
#include <gui/table/FormatItems.h>
#include <algorithm>

using namespace Gui;

namespace {

constexpr char formatKey = 'f';
constexpr char deepKey   = 'd';
constexpr char handsKey  = 'h';
constexpr char statsKey  = 's';

} // namespace

//----------------------------------------------------------------

Menu
RollMenu::menu(const ShownTable& table, const std::vector<Window>& open) const
{
    Menu menu;
    if (formats_) return formatMenu(table.rollFormat);
    const auto isOpen = [&](Window window) { return std::ranges::contains(open, window); };
    menu.title = "Roll History";
    menu.items =
    {
        { formatKey, "Format Roll History..." },
        { deepKey,   "Deep Roll History", "", isOpen(Window::DeepRolls) },
        { handsKey,  "Shooter Hands", "", isOpen(Window::ShooterHands) },
        { statsKey,  "Dice Stats", "", isOpen(Window::DiceStats) },
        { MenuItem::escape, "Close" }
    };
    return menu;
}

//----------------------------------------------------------------

RollMenu::Choice
RollMenu::press(const ShownTable& table, sf::Vector2f point)
{
    if (!corner_) return {};
    const Menu now = menu(table);
    if (!now.area(*corner_).contains(point))
    {
        close();
        return {};
    }
    const auto item = now.itemAt(*corner_, point);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

RollMenu::Choice
RollMenu::key(const ShownTable& table, char key)
{
    if (!corner_) return {};
    const Menu now  = menu(table);
    const auto item = now.itemFor(key);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

RollMenu::Choice
RollMenu::choose(const MenuItem& item)
{
    if (!formats_ && item.key == formatKey)
    {
        formats_ = true;
        return {};
    }
    if (formats_ && item.key == MenuItem::escape)
    {
        formats_ = false;
        return {};
    }
    close();
    if (!formats_)
    {
        if (item.key == deepKey)  return {.window = Window::DeepRolls};
        if (item.key == handsKey) return {.window = Window::ShooterHands};
        if (item.key == statsKey) return {.window = Window::DiceStats};
        return {};
    }

    const auto format = formatFor(item.key);
    if (!format) return {};
    return {.action = {.what = TableAction::What::SetRollFormat, .rollFormat = *format}};
}

//----------------------------------------------------------------

void
RollMenu::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
               const std::vector<Window>& open, std::optional<sf::Vector2f> mouse) const
{
    if (corner_) menu(table, open).draw(canvas, style, *corner_, mouse);
}

//----------------------------------------------------------------

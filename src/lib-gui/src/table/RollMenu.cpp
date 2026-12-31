//----------------------------------------------------------------
//
// File: RollMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/RollMenu.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <string>

using namespace Gui;
using Ctrl::RollHistoryFormat;

namespace {

constexpr char formatKey = 'f';
constexpr char deepKey   = 'd';
constexpr char handsKey  = 'h';
constexpr char statsKey  = 's';

//----------------------------------------------------------------
//
// The console uses the same numbers.
//
char
keyOf(RollHistoryFormat format)
{
    return Ctrl::toString(format).front();
}

//----------------------------------------------------------------

std::string
example(RollHistoryFormat format)
{
    constexpr std::array<ShownRoll, 4> rolls{{{3, 4}, {4, 4}, {5, 1}, {6, 4}}};
    std::string words;
    for (const ShownRoll& roll : rolls)
    {
        if (!words.empty() && words.back() != ',') words += ' ';
        words += rollWords(roll, format);
    }
    if (words.back() == ',') words.pop_back();
    return words;
}

} // namespace

//----------------------------------------------------------------

Menu
RollMenu::menu(const ShownTable& table, const std::vector<Window>& open) const
{
    Menu menu;
    if (formats_)
    {
        menu.title = "Format Roll History";
        for (RollHistoryFormat format : Ctrl::AllRollHistoryFormats)
        {
            menu.items.push_back({keyOf(format), example(format), "",
                                  format == table.rollFormat});
        }
        menu.items.push_back({MenuItem::escape, "Back"});
        return menu;
    }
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

    const auto format = Ctrl::parseRollHistoryFormat(std::string(1, item.key));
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

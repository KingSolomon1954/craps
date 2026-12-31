//----------------------------------------------------------------
//
// File: FlagItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/FlagItems.h>
#include <algorithm>
#include <array>

using namespace Gui;
using Ctrl::BetFlags::Change;

namespace {

struct FlagItem { char key; Change change; };
constexpr std::array<FlagItem, 5> flagItems
{{
    { '1', Change::NotWorking },
    { '2', Change::NotWorkingNextRoll },
    { '3', Change::Working },
    { '4', Change::WorkingNextRoll },
    { '5', Change::TableDefault }
}};

} // namespace

//----------------------------------------------------------------

void
Gui::addFlagItems(Menu& menu, const std::string& whyNot, const std::vector<Change>& now)
{
    for (const FlagItem& item : flagItems)
    {
        const bool toDefault = item.change == Change::TableDefault;
        menu.items.push_back({item.key,
                              (toDefault ? "Set to " : "Set ") + changeText(item.change),
                              whyNot, std::ranges::contains(now, item.change)});
    }
}

//----------------------------------------------------------------

std::optional<Change>
Gui::flagFor(char key)
{
    const auto it = std::ranges::find(flagItems, key, &FlagItem::key);
    if (it == flagItems.end()) return std::nullopt;
    return it->change;
}

//----------------------------------------------------------------

std::string
Gui::whyNoFlagsForAll(const ShownTable& table)
{
    const bool any = std::ranges::any_of(table.offers, &ShownOffer::takesFlags);
    return any ? "" : "You have no bets that can be turned off.";
}

//----------------------------------------------------------------

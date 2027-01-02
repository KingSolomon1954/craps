//----------------------------------------------------------------
//
// File: QuickBetItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/QuickBetItems.h>
#include <controller/automation/QuickBets.h>
#include <gen/StringUtils.h>
#include <algorithm>
#include <string_view>

using namespace Gui;

namespace {

/// One for each entry there can be
constexpr std::string_view entryKeys = "123456789abcdefghijk";
static_assert(entryKeys.size() == Ctrl::QuickBets::MaxEntries);

} // namespace

//----------------------------------------------------------------

void
Gui::addQuickBetItems(Menu& menu, const ShownTable& table)
{
    for (std::size_t i = 0; i < std::min(table.quickBets.size(), entryKeys.size()); ++i)
    {
        const ShownQuickBet& entry = table.quickBets[i];
        menu.items.push_back({.key = entryKeys[i], .words = entry.name,
                              .detail = entry.bets});
    }
}

//----------------------------------------------------------------

std::string
Gui::whyNoQuickBetName(const ShownTable& table, const std::string& name,
                       const std::string& own)
{
    for (const ShownQuickBet& entry : table.quickBets)
    {
        if (entry.name != own && Gen::StringUtils::insensitiveEquals(entry.name, name))
        {
            return "There already is a QuickBet named " + entry.name + ".";
        }
    }
    return Ctrl::QuickBets::checkName(name);
}

//----------------------------------------------------------------

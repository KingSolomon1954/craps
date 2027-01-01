//----------------------------------------------------------------
//
// File: QuickBetItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/QuickBetItems.h>
#include <controller/automation/QuickBets.h>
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

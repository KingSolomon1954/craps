//----------------------------------------------------------------
//
// File: QuickBetItems.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <string>

namespace Gui {

/// Adds an item for each QuickBet of the user, with the bets in it. The words
/// of an item are the name. The keys are 1 to 9 and a to k.
void addQuickBetItems(Menu& menu, const ShownTable& table);

/// Empty when a QuickBet can have the name. Its own name is no reason against it.
std::string whyNoQuickBetName(const ShownTable& table, const std::string& name,
                              const std::string& own = "");

} // namespace Gui

//----------------------------------------------------------------

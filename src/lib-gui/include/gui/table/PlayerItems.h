//----------------------------------------------------------------
//
// File: PlayerItems.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <string>
#include <vector>

namespace Gui {

/// For menus with a sentence, or with what a player is like
constexpr float playerMenuWide = 620.0f;

/// Adds an item for each, with a key from 1 on and then from a on
void addPlayerItems(Menu& menu, const std::vector<ShownCandidate>& players);

/// The one with that key, or nullptr
const ShownCandidate* playerFor(const std::vector<ShownCandidate>& players, char key);

/// What becomes of the player's bets: "2 bets, $30, come down. The money ..."
std::string betsComeDown(const ShownPlayer& player);

} // namespace Gui

//----------------------------------------------------------------

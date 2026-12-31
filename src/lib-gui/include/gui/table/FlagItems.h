//----------------------------------------------------------------
//
// File: FlagItems.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/BetFlags.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// Adds the five ways to turn bets off or on, with the keys 1 to 5. A dot marks
/// those in now. They are grey with a whyNot.
void addFlagItems(Menu& menu, const std::string& whyNot,
                  const std::vector<Ctrl::BetFlags::Change>& now);

/// The one with that key, or nothing
std::optional<Ctrl::BetFlags::Change> flagFor(char key);

/// Why the flags of all the user's bets cannot be set, empty when they can
std::string whyNoFlagsForAll(const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

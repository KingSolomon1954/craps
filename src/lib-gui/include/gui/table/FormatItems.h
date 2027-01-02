//----------------------------------------------------------------
//
// File: FormatItems.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/RollHistoryFormat.h>
#include <gui/menus/Menu.h>
#include <optional>

namespace Gui {

/// The formats of the roll history, each shown as what it makes of the same
/// rolls. A dot marks the one in effect.
Menu formatMenu(Ctrl::RollHistoryFormat now);

/// The one with that key, or nothing
std::optional<Ctrl::RollHistoryFormat> formatFor(char key);

} // namespace Gui

//----------------------------------------------------------------

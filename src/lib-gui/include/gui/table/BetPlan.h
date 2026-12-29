//----------------------------------------------------------------
//
// File: BetPlan.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownTable.h>
#include <string>

namespace Gui {

/// What a click on a location does.
struct BetPlan
{
    bool        ok    = false;  ///< Nothing happens when false
    Gen::Money  total = 0;      ///< What the bet, or its odds, becomes
    std::string words;          ///< What happens, or why nothing does
};

/// Chips are added to what is there. Without chips the amount becomes the
/// last fill. The limits are the engine's, which has the last word.
BetPlan planBet(const ShownOffer& offer, Gen::Money chips, Gen::Money balance);

} // namespace Gui

//----------------------------------------------------------------

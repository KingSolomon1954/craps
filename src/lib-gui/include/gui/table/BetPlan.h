//----------------------------------------------------------------
//
// File: BetPlan.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <string>

namespace Gui {

/// What a click on a location does.
struct BetPlan
{
    enum class Click
    {
        Bets,
        NeedsChips,   ///< A bet is allowed, but no chips are picked
        WrongAmount,  ///< A bet is allowed, but not of this amount
        NotAllowed    ///< No bet can be made here now
    };

    Click       click = Click::NotAllowed;
    Gen::Money  total = 0;      ///< What the bet, or its odds, becomes
    std::string words;          ///< What happens, or why nothing does
};

/// Chips are added to what is there. Without chips, an empty location takes
/// the last fill, and a bet that is there stays as it is. The limits are the engine's, which has the last word.
BetPlan planBet(const ShownOffer& offer, Gen::Money chips, Gen::Money balance);

/// Why the bet, or its odds, cannot become this much. Empty when it can. The
/// name is what to call the amount.
std::string whyNotTotal(const ShownOffer& offer, Gen::Money total,
                        Gen::Money balance, const std::string& name);

bool canHaveOdds(BetName name);

/// For the bet, or the odds, that a click at the offer's place changes
BetOrder orderFor(const ShownOffer& offer, Gen::Money total);

/// Counts an order as done until the next copy of the table arrives, so a
/// second click right after the first adds to it.
void countOrder(ShownTable& table, const BetOrder& order);

} // namespace Gui

//----------------------------------------------------------------

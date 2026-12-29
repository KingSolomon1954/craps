//----------------------------------------------------------------
//
// File: BetPlan.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetPlan.h>

using namespace Gui;
using Gen::MoneyUtils::toString;

//----------------------------------------------------------------

BetPlan
Gui::planBet(const ShownOffer& offer, Gen::Money chips, Gen::Money balance)
{
    auto no = [](const std::string& why) { return BetPlan{false, 0, why}; };

    if (!offer.whyNot.empty()) return no(offer.whyNot);
    if (chips == 0 && offer.lastFill == 0) return no("Pick chips below first.");

    const bool       fill  = chips == 0;
    const Gen::Money total = fill ? offer.lastFill : offer.current + chips;
    const std::string name = (fill ? "Last fill " : "") + toString(total);
    if (total == offer.current) return no("Last fill " + toString(total) +
                                          " is already there.");
    if (total > offer.maximum)  return no(name + " is over the maximum.");
    if (total < offer.minimum)  return no(name + " is under the minimum.");
    if (total % offer.multiple != 0)
    {
        return no(name + " is not a multiple of " + toString(offer.multiple) + ".");
    }
    if (total > offer.current && total - offer.current > balance)
    {
        return no("Your balance is only " + toString(balance) + ".");
    }

    const std::string from = fill ? " (last fill)" : " (chip bar)";
    const std::string what = offer.odds ? "the odds " : "the bet ";
    if (offer.current == 0)
    {
        return {true, total, "Click to bet " + toString(total) +
                             (offer.odds ? " odds" : "") + from};
    }
    if (fill)
    {
        return {true, total, "Click to change " + what + "to " + toString(total) + from};
    }
    return {true, total, "Click to add " + toString(chips) + from + ", making " +
                         what + toString(total)};
}

//----------------------------------------------------------------

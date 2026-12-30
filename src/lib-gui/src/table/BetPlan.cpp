//----------------------------------------------------------------
//
// File: BetPlan.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetPlan.h>
#include <algorithm>

using namespace Gui;
using Gen::MoneyUtils::toString;

//----------------------------------------------------------------

BetPlan
Gui::planBet(const ShownOffer& offer, Gen::Money chips, Gen::Money balance)
{
    using Click = BetPlan::Click;
    auto wrong = [](const std::string& why)
    {
        return BetPlan{Click::WrongAmount, 0, why};
    };

    if (!offer.whyNot.empty()) return {Click::NotAllowed, 0, offer.whyNot};

    const bool fill = chips == 0;
    if (fill && offer.current != 0)
    {
        return {Click::NeedsChips, 0, "Pick chips below to change"};
    }
    if (fill && offer.lastFill == 0)
    {
        return {Click::NeedsChips, 0, "Pick chips below to bet"};
    }

    const Gen::Money  total = fill ? offer.lastFill : offer.current + chips;
    const std::string name  = (fill ? "Last fill " : "") + toString(total);
    if (total > offer.maximum)  return wrong(name + " is over the maximum.");
    if (total < offer.minimum)  return wrong(name + " is under the minimum.");
    if (total % offer.multiple != 0)
    {
        return wrong(name + " is not a multiple of " + toString(offer.multiple) + ".");
    }
    if (total - offer.current > balance)
    {
        return wrong("Your balance is only " + toString(balance) + ".");
    }

    const std::string from = fill ? " (last fill)" : " (chip bar)";
    if (offer.current == 0)
    {
        return {Click::Bets, total, "Click to bet " + toString(total) +
                                    (offer.odds ? " odds" : "") + from};
    }
    return {Click::Bets, total, "Click to add " + toString(chips) + from +
                                ", making the " + (offer.odds ? "odds " : "bet ") +
                                toString(total)};
}

//----------------------------------------------------------------

void
Gui::countOrder(ShownTable& table, const BetOrder& order)
{
    const auto offer = std::ranges::find_if(table.offers, [&](const ShownOffer& o)
    {
        return o.name == order.name && o.number == order.number;
    });
    auto& user = table.seats[ShownTable::userSeat];
    if (offer == table.offers.end() || !user) return;
    user->balance  = user->balance + offer->current - order.total;
    offer->current = order.total;
}

//----------------------------------------------------------------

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

bool
Gui::canHaveOdds(BetName name)
{
    return name == BetName::PassLine || name == BetName::DontPass ||
           name == BetName::Come     || name == BetName::DontCome;
}

//----------------------------------------------------------------

BetOrder
Gui::orderFor(const ShownOffer& offer, Gen::Money total)
{
    return {offer.name, offer.number, offer.odds, offer.betId, total, offer.progressive};
}

//----------------------------------------------------------------

std::string
Gui::whyNotTotal(const ShownOffer& offer, Gen::Money total, Gen::Money balance,
                 const std::string& name)
{
    if (total > offer.maximum) return name + " is over the maximum.";
    if (total < offer.minimum) return name + " is under the minimum.";
    if (offer.place().isProgressive())  // Counted from the minimum
    {
        if ((total - offer.minimum) % offer.multiple != 0)
        {
            return name + " is not " + toString(offer.minimum) + " plus a multiple of " +
                   toString(offer.multiple) + ".";
        }
    }
    else if (total % offer.multiple != 0)
    {
        return name + " is not a multiple of " + toString(offer.multiple) + ".";
    }
    if (total > offer.current && total - offer.current > balance)
    {
        return "Your balance is only " + toString(balance) + ".";
    }
    return "";
}

//----------------------------------------------------------------

BetPlan
Gui::planBet(const ShownOffer& offer, Gen::Money chips, Gen::Money balance)
{
    using Click = BetPlan::Click;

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
    const std::string why   = whyNotTotal(offer, total, balance,
                                          (fill ? "Last fill " : "") + toString(total));
    if (!why.empty()) return {Click::WrongAmount, 0, why};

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
        return o.place() == order.place();
    });
    auto& user = table.seats[ShownTable::userSeat];
    if (offer == table.offers.end() || !user) return;
    user->balance  = user->balance + offer->current - order.total;
    offer->current = order.total;
}

//----------------------------------------------------------------

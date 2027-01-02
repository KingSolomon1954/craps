//----------------------------------------------------------------
//
// File: TakeDownItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/TakeDownItems.h>
#include <gui/table/BetPlan.h>
#include <gui/table/Words.h>
#include <controller/core/TakeDownAll.h>
#include <algorithm>
#include <string_view>
#include <vector>

using namespace Gui;
using Gen::MoneyUtils::toString;

namespace {

/// As many as fit on the screen
constexpr std::string_view betKeys = "123456789abcdefghijklmnop";

//----------------------------------------------------------------

std::vector<const ShownOffer*>
betsOf(const ShownTable& table)
{
    std::vector<const ShownOffer*> bets;
    for (const ShownOffer& offer : table.offers)
    {
        if (offer.betId != 0) bets.push_back(&offer);
    }
    return bets;
}

//----------------------------------------------------------------
//
// The bet has to stay, but its odds can come down.
//
bool
onlyOdds(const ShownOffer& bet)
{
    return !bet.removable && bet.oddsNow > 0;
}

} // namespace

//----------------------------------------------------------------

std::string
Gui::whyNoTakeDown(const ShownOffer& offer)
{
    if (offer.betId == 0) return "You have no bet here.";
    if (!offer.removable && offer.place().isProgressive())
    {
        return "This bet has to stay while a point is on, until it reaches a count that pays.";
    }
    return offer.removable ? "" : "This bet has to stay until it wins or loses.";
}

//----------------------------------------------------------------

void
Gui::addTakeDownItems(Menu& menu, const ShownTable& table)
{
    const std::vector<const ShownOffer*> bets = betsOf(table);
    const std::size_t count = std::min(bets.size(), betKeys.size());
    for (std::size_t i = 0; i < count; ++i)
    {
        const ShownOffer& bet = *bets[i];
        const ShownOffer  name{.name = bet.name, .number = bet.number,
                               .progressive = bet.progressive};
        menu.items.push_back({.key = betKeys[i],
            .words  = offerName(name) + " " + toString(bet.betNow) +
                      (bet.oddsNow ? ", odds " + toString(bet.oddsNow) : ""),
            .whyNot = onlyOdds(bet) ? "" : whyNoTakeDown(bet),
            .detail = onlyOdds(bet) ? "only the odds, " + toString(bet.oddsNow) + " back" :
                      bet.removable ? toString(bet.returns) + " back" : "has to stay"});
    }
    if (count < bets.size())
    {
        menu.items.push_back({0, std::to_string(bets.size() - count) +
                                 " more. Right click a bet to take it down."});
    }
}

//----------------------------------------------------------------

std::string
Gui::whyNoTakeDownAll(const ShownTable& table)
{
    const std::vector<const ShownOffer*> bets = betsOf(table);
    if (bets.empty()) return "You have no bets on the table.";
    return std::ranges::any_of(bets, [](const ShownOffer* bet)
    {
        return bet->removable || onlyOdds(*bet);
    })
        ? "" : "All of your bets have to stay for now.";
}

//----------------------------------------------------------------

void
Gui::addTakeDownAllLines(Menu& menu, const ShownTable& table)
{
    Ctrl::TakenDown all;
    unsigned final = 0;
    for (const ShownOffer* bet : betsOf(table))
    {
        if (bet->removable)
        {
            ++all.down;
            all.returned += bet->returns;
            if (!bet->undoable) ++final;
            continue;
        }
        ++all.stay;
        if (bet->oddsNow == 0) continue;
        ++all.odds;
        all.returned += bet->oddsNow;
    }
    std::string what = all.what();
    if (all.down == 0) what.front() = 'T';                  // "The odds on ..."
    menu.items.push_back({0, what});
    if (all.stay > 0) menu.items.push_back({0, all.stays()});
    if (final > 0)
    {
        menu.items.push_back({0, "Undo can't put back " + std::to_string(final) +
                                 " progressive " + (final == 1 ? "bet." : "bets.")});
    }
}

//----------------------------------------------------------------

std::optional<TableAction>
Gui::takeDownFor(const ShownTable& table, char key)
{
    const std::vector<const ShownOffer*> bets = betsOf(table);
    const std::size_t which = betKeys.find(key);
    if (which >= bets.size()) return std::nullopt;
    const ShownOffer& bet = *bets[which];
    BetOrder order = orderFor(bet, 0);
    if (onlyOdds(bet))
    {
        order.odds = true;
        return TableAction{.what = TableAction::What::Bet, .bet = order};
    }
    if (!bet.removable) return std::nullopt;
    return TableAction{.what = TableAction::What::RemoveBet, .bet = order};
}

//----------------------------------------------------------------

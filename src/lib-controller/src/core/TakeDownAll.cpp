//----------------------------------------------------------------
//
// File: TakeDownAll.cpp
//
//----------------------------------------------------------------

#include <controller/core/TakeDownAll.h>
#include <controller/core/UndoBet.h>
#include <controller/core/UndoManager.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <memory>
#include <utility>

using namespace Ctrl;

//----------------------------------------------------------------

std::string
TakenDown::what() const
{
    auto bets = [](unsigned count)
    {
        return std::to_string(count) + (count == 1 ? " bet" : " bets");
    };
    std::string words;
    if (down > 0)              words = bets(down);
    if (down > 0 && odds > 0)  words += " and the odds on " + std::to_string(odds) + " more";
    if (down == 0 && odds > 0) words = "the odds on " + bets(odds);
    return words + ", " + Gen::MoneyUtils::toString(returned) + " back.";
}

//----------------------------------------------------------------

std::string
TakenDown::stays() const
{
    if (stay == 0) return "";
    return std::to_string(stay) + (stay == 1 ? " bet has" : " bets have") + " to stay.";
}

//----------------------------------------------------------------

std::string
TakenDown::message() const
{
    if (nothing())
    {
        return stay == 0 ? "You have no bets on the table."
                         : "None of your bets can be taken down now.";
    }
    return "Took down " + what() + (stay > 0 ? " " + stays() : "");
}

//----------------------------------------------------------------
//
// The balance tells what came back, with any commission and winnings.
//
TakenDown
Ctrl::takeDownAll(Craps::Player& player, const Craps::CrapsTable& table)
{
    TakenDown result;
    const Gen::Money before = player.getBalance();
    bool joins = false;
    auto record = [&](std::unique_ptr<UndoBet> change)
    {
        UndoManager::instance().push(player.getPlayerId(), std::move(change), joins);
        joins = true;
    };

    const auto bets = player.getBets();                     // A copy
    for (const auto& bet : bets)
    {
        if (table.isBetRemovable(bet) && player.removeBet(bet->betId()))
        {
            ++result.down;
            record(std::make_unique<UndoBetRemoved>(bet));
            continue;
        }
        ++result.stay;
        if (bet->oddsAmount() == 0) continue;
        auto change = std::make_unique<UndoBetModifiedAmount>(bet);   // As it is now
        if (!player.setOddsAmount(bet, 0)) continue;
        ++result.odds;
        record(std::move(change));
    }

    const auto entries = player.getProgressiveBets().entries();   // A copy
    for (const auto& entry : entries)
    {
        const auto removed = player.removeProgressiveBet(entry.id);
        if (!removed)
        {
            ++result.stay;
            continue;
        }
        ++result.down;
        if (!entry.rolled)
        {
            record(std::make_unique<UndoProgressiveRemoved>(
                player, removed->kind, removed->number, removed->wager));
        }
    }
    result.returned = player.getBalance() - before;
    return result;
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: ShownTable.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownTable.h>
#include <craps/CrapsBet.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/PlayerStats.h>
#include <algorithm>

using namespace Gui;

namespace {

//----------------------------------------------------------------
//
// A Pass Line or Don't Pass bet has the point as its pivot, but stays on
// its line. All others with a pivot are on that number.
//
std::vector<ShownBet>
copyBets(const Craps::Player& player, unsigned point)
{
    std::vector<ShownBet> bets;
    for (const Craps::BetPtr& bet : player.getBets())
    {
        const BetName name   = bet->betName();
        const bool    onLine = name == BetName::PassLine || name == BetName::DontPass;
        const bool    flags  = bet->canTakeFlag();
        bets.push_back({name, onLine ? 0 : bet->pivot(),
                        bet->contractAmount(), bet->oddsAmount(),
                        flags && !bet->isLiveNextRoll(point),
                        flags && !bet->flagsAreDefault()
                            ? Ctrl::BetFlags::flagText(*bet) : ""});
    }
    return bets;
}

} // namespace

//----------------------------------------------------------------

ShownTable
Gui::copyTable(const Craps::CrapsTable& table, const std::string& userId)
{
    ShownTable shown;
    shown.name    = table.getTableName();
    shown.minBet  = table.getMinLineBet();
    shown.maxBet  = table.getMaxLineBet();
    shown.maxOdds = table.getMaxOdds();
    shown.point   = table.getPoint();
    shown.rolls   = table.getNumRolls();

    const Craps::Dice dice = table.getCurrentRoll();
    shown.die1 = dice.d1();
    shown.die2 = dice.d2();

    const Craps::TableRules& rules = table.getTableRules();
    for (unsigned total : {2u, 3u, 4u, 9u, 10u, 11u, 12u})
    {
        shown.field[total] = {rules.fieldPayouts[total].numerator,
                              rules.fieldPayouts[total].denominator};
    }

    const Craps::Player* shooter = table.getCurrentShooter();
    const auto players = table.getPlayers();
    const auto isUser  = [&](const Craps::Player* player)
    {
        return player->getPlayerId() == userId;
    };
    const auto        user  = std::ranges::find_if(players, isUser);
    const std::size_t first = user == players.end() ? 0 :
        static_cast<std::size_t>(user - players.begin());

    const std::size_t count = std::min(players.size(), ShownTable::numSeats);
    for (std::size_t i = 0; i < count; ++i)
    {
        const Craps::Player* player = players[(first + i) % players.size()];
        shown.seats[(ShownTable::userSeat + i) % ShownTable::numSeats] = ShownPlayer
        {
            .name      = player->getName(),
            .balance   = player->getBalance(),
            .net       = player->getSessionNet(),
            .numBets   = player->getNumBetsOnTable(),
            .onTable   = player->getAmountOnTable(),
            .numProgressive = player->getNumProgressiveBets(),
            .progressive    = player->getProgressiveAmountOnTable(),
            .won       = player->getCurrentStats().betStats.totNumWinsAllBets,
            .lost      = player->getCurrentStats().betStats.totNumLoseAllBets,
            .lastWon   = player->getLastRollStats().amountWin,
            .lastLost  = player->getLastRollStats().amountLose,
            .isUser    = isUser(player),
            .isShooter = player == shooter,
            .bets      = copyBets(*player, shown.point)
        };
    }

    const Craps::LastRollStats& last  = table.getLastRollStats();
    const Craps::BetStats&      stats = table.getCurrentStats().betStats;
    shown.house =
    {
        .net     = table.getBank().getSessionNet(),
        .numBets = table.getNumBetsOnTable(),
        .onTable = table.getAmountOnTable(),
        .lastIn  = last.amountWin,
        .lastOut = last.amountLose,
        .won     = stats.totNumLoseAllBets,
        .lost    = stats.totNumWinsAllBets
    };

    for (const Craps::RollRecord& roll : table.getRollRecorder().records())
    {
        using What = ShownRoll::What;
        shown.history.push_back({roll.d1, roll.d2,
                                 roll.sevenOut       ? What::SevenOut :
                                 roll.passLineWinner ? What::Winner   :
                                 roll.point          ? What::Point    : What::Plain});
    }
    return shown;
}

//----------------------------------------------------------------

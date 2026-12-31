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
#include <craps/RollStats.h>
#include <algorithm>
#include <utility>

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

//----------------------------------------------------------------

std::vector<ShownProgressive>
copyProgressives(const Craps::Player& player)
{
    std::vector<ShownProgressive> bets;
    for (const Craps::ProgressiveEntry& entry : player.getProgressiveBets().entries())
    {
        const Craps::ProgressiveBet&    bet    = entry.bet;
        const Craps::ProgressiveLadder& ladder = bet.ladder();
        const unsigned now  = bet.centiNow().value_or(0);
        // The royal bonus, once earned, can be more than the next tiers
        const auto more = std::ranges::find_if(ladder.tiers(), [&](const auto& tier)
        {
            return tier.count > bet.count() && tier.centi > now;
        });
        const auto next = more == ladder.tiers().end() ? Craps::ProgressiveTier{} : *more;
        bets.push_back({.kind      = bet.kind(),
                        .number    = bet.number(),
                        .wager     = entry.wager,
                        .count     = bet.count(),
                        .hits      = {bet.hits().begin(), bet.hits().end()},
                        .paysNow   = now,
                        .winsNow   = Craps::ProgressiveRules::winFor(entry.wager, now),
                        .nextCount = next.count,
                        .nextPays  = next.centi,
                        .bonus     = bet.royalAlive() && !bet.royalEarned() ? ladder.royalCenti() : 0});
    }
    return bets;
}

//----------------------------------------------------------------

std::vector<ShownLadder>
copyLadders(const Craps::ProgressiveRules& rules)
{
    namespace Kinds = Craps::EnumProgressiveKind;
    std::vector<ShownLadder> ladders;
    for (Craps::ProgressiveKind kind : Kinds::enumerators)
    {
        for (unsigned number : {0u, 4u, 5u, 6u, 8u, 9u, 10u})
        {
            if (!Kinds::validNumber(kind, number)) continue;
            const Craps::ProgressiveLadder ladder = rules.ladderFor(kind, number);
            ShownLadder shown{.kind = kind, .number = number, .tiers = {},
                              .bonus = ladder.royalCenti(),
                              .offComeOut = Kinds::needsNumber(kind) &&
                                            !rules.worksOnComeOut(kind),
                              .standard = ladder ==
                                          Craps::ProgressiveLadder::standard(kind, number)};
            for (const Craps::ProgressiveTier& tier : ladder.tiers())
            {
                shown.tiers.push_back({tier.count, tier.centi});
            }
            ladders.push_back(std::move(shown));
        }
    }
    return ladders;
}

} // namespace

//----------------------------------------------------------------

const ShownOffer*
Gui::findOffer(const ShownTable& table, const BetPlace& place)
{
    const auto it = std::ranges::find(table.offers, place, &ShownOffer::place);
    return it == table.offers.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

const ShownLadder*
Gui::findLadder(const ShownTable& table, const BetPlace& place)
{
    const auto it = std::ranges::find_if(table.ladders, [&](const ShownLadder& ladder)
    {
        return ladder.kind == place.progressive && ladder.number == place.number;
    });
    return it == table.ladders.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

bool
ShownTable::shows(std::size_t seat, const BetPlace& place) const
{
    return !focus || *focus == seat ||
           (seat == userSeat && std::ranges::contains(fresh, place));
}

//----------------------------------------------------------------

std::optional<std::size_t>
Gui::seatOf(const ShownTable& table, const std::string& playerId)
{
    for (std::size_t seat = 0; seat < table.seats.size(); ++seat)
    {
        if (table.seats[seat] && table.seats[seat]->id == playerId) return seat;
    }
    return std::nullopt;
}

//----------------------------------------------------------------
//
// Adds them, because the engine keeps all time without the session that is on.
//
static void
addDice(ShownDice& dice, const Craps::RollStats& stats)
{
    dice.rolls += stats.numRolls;
    dice.hands += stats.sevenOuts.count();
    for (unsigned number : {4u, 5u, 6u, 8u, 9u, 10u})
    {
        dice.made += stats.passPntCnts[number].wins.count();
    }
    for (unsigned total = 2; total <= 12; ++total)
    {
        dice.all[total]     += stats.numberCounts[total].count();
        dice.pointOn[total] += stats.pointNumberCounts[total].count();
        dice.since[total]    = stats.droughts[total].run();
    }
    for (unsigned number : {4u, 6u, 8u, 10u})
    {
        dice.hardways[number].made   += stats.hardwayCounts[number].wins.count();
        dice.hardways[number].easy   += stats.hardwayEasy[number].count();
        dice.hardways[number].sevens += stats.hardwaySeven[number].count();
    }
}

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

    shown.ladders = copyLadders(rules.progressive);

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
            .id        = player->getPlayerId(),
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
            .bets      = copyBets(*player, shown.point),
            .progressives = copyProgressives(*player)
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

    addDice(shown.dice,        table.getCurrentStats().rollStats);
    addDice(shown.diceAllTime, table.getAlltimeStats().rollStats);
    addDice(shown.diceAllTime, table.getCurrentStats().rollStats);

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

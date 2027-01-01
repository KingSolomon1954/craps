//----------------------------------------------------------------
//
// File: ShownStats.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownStats.h>
#include <craps/BetOdds.h>
#include <craps/BetStats.h>
#include <craps/TableRules.h>
#include <algorithm>
#include <cstddef>
#include <numeric>
#include <utility>

using namespace Gui;

namespace {

constexpr std::array<unsigned, 6> points{4, 5, 6, 8, 9, 10};

//----------------------------------------------------------------

bool
isLine(BetName name)
{
    return name == BetName::PassLine || name == BetName::Come ||
           name == BetName::DontPass || name == BetName::DontCome;
}

//----------------------------------------------------------------

BetResult
resultOf(BetName name, unsigned number, const Craps::BetOutcomeStats& stats)
{
    const auto net = [](Gen::Money won, Gen::Money lost)
    {
        return static_cast<int>(won) - static_cast<int>(lost);
    };
    return {.name    = name,
            .number  = number,
            .won     = stats.wins.count,
            .lost    = stats.losses.count,
            .bet     = stats.wins.amountBet + stats.losses.amountBet,
            .odds    = stats.wins.oddsBet + stats.losses.oddsBet,
            .net     = net(stats.wins.amount, stats.losses.amount),
            .oddsNet = net(stats.wins.oddsAmount, stats.losses.oddsAmount)};
}

//----------------------------------------------------------------
//
// Of the line bets that are decided on the come out roll. 7 and 11 win for the
// Pass Line, and 2, 3 and 12 lose. For Don't Pass the 12 decides nothing.
//
double
comeOutWinRate(BetName name)
{
    const bool dont = name == BetName::DontPass || name == BetName::DontCome;
    return dont ? 3.0 / 11.0 : 8.0 / 12.0;
}

//----------------------------------------------------------------
//
// The odds of a bet are fair, so they are not expected to win or lose.
//
void
addExpected(BetResult& result, unsigned number, const Craps::TableRules* rules)
{
    static const Craps::TableRules any;     // The dice do not depend on them
    const auto   odds  = Craps::BetOdds::of(result.name, number, rules ? *rules : any);
    const double plain = static_cast<double>(static_cast<int>(result.bet) -
                                             static_cast<int>(result.odds));
    result.expectedWon = odds.winRate * result.decided();
    if (rules) result.expectedNet = odds.profit * plain;
}

//----------------------------------------------------------------

/// The other side of every bet
void
turnAround(BetResult& result)
{
    std::swap(result.won, result.lost);
    result.net     = -result.net;
    result.oddsNet = -result.oddsNet;
    if (result.expectedWon) result.expectedWon = result.decided() - *result.expectedWon;
    if (result.expectedNet) result.expectedNet = -*result.expectedNet;
}

} // namespace

//----------------------------------------------------------------

BetResults
Gui::betResults(const Craps::BetStats& stats, const Craps::TableRules* rules, bool house)
{
    BetResults results;
    for (BetName name : numberBets)
    {
        if (isLine(name))
        {
            BetResult first = resultOf(name, 0, stats.tally(name, Craps::BetScope::ComeOut));
            first.expectedWon = comeOutWinRate(name) * first.decided();
            if (first.decided() > 0) results.numbers.push_back(first);
        }
        for (unsigned number : points)
        {
            BetResult result = resultOf(name, number, stats.tallyPoint(name, number));
            if (result.decided() == 0) continue;
            addExpected(result, number, rules);
            // The house edge of a line bet is that of the whole bet, not of a point
            if (isLine(name)) result.expectedNet.reset();
            results.numbers.push_back(result);
        }
    }
    for (BetName name : EnumBetName::enumerators)
    {
        BetResult result = resultOf(name, 0, stats.tally(name));
        if (result.decided() == 0) continue;
        if (std::ranges::contains(numberBets, name) && !isLine(name))
        {
            // Every number has its own odds
            result.expectedWon = 0.0;
            if (rules) result.expectedNet = 0.0;
            for (const BetResult& part : results.numbers)
            {
                if (part.name != name) continue;
                *result.expectedWon += part.expectedWon.value_or(0.0);
                if (rules) *result.expectedNet += part.expectedNet.value_or(0.0);
            }
        }
        else addExpected(result, 0, rules);
        results.bets.push_back(result);
    }
    const BetResult progressive =
        resultOf(BetName::Invalid, 0, stats.tallyAllProgressive());
    if (progressive.decided() > 0) results.bets.push_back(progressive);

    if (house)
    {
        std::ranges::for_each(results.bets,    turnAround);
        std::ranges::for_each(results.numbers, turnAround);
    }
    std::ranges::stable_sort(results.bets, std::ranges::greater{}, &BetResult::net);
    return results;
}

//----------------------------------------------------------------

MoneyStory
Gui::storyOf(const Ctrl::MoneyTrail& trail, const StatsSubject& subject)
{
    MoneyStory story;
    for (const Ctrl::MoneyTrail::Roll& roll : trail.rolls)
    {
        story.moments.push_back({.roll = roll.number, .total = roll.total,
                                 .point = roll.point, .sevenOut = roll.sevenOut});
    }
    if (subject.kind == StatsSubject::Kind::Table)
    {
        story.lines.push_back({.subject = true, .net = trail.house});
    }
    for (const auto& [id, net] : trail.players)
    {
        const bool mine = subject.kind == StatsSubject::Kind::Player && id == subject.id;
        story.lines.insert(mine ? story.lines.begin() : story.lines.end(),
                           {.id = id, .subject = mine, .net = net});
    }
    return story;
}

//----------------------------------------------------------------
//
// Each session has only its own net, and the oldest ones are not kept. So it
// starts from what there was before those that are.
//
MoneyStory
Gui::storyOf(const Craps::SessionHistory::Sessions& sessions, int net,
             std::optional<int> session)
{
    constexpr std::size_t most = 50;
    MoneyStory story{.byRoll = false, .net = net};
    std::vector<int> nets;
    for (const Craps::SessionHistory::Summary& one : sessions)
    {
        story.moments.push_back({.day = one.date.toString().substr(0, 10)});
        nets.push_back(static_cast<int>(one.amtIntake) - static_cast<int>(one.amtPayout));
    }
    if (session)
    {
        story.moments.push_back({.day = "today"});
        nets.push_back(*session);
    }
    if (nets.size() > most)
    {
        const auto extra = static_cast<std::ptrdiff_t>(nets.size() - most);
        nets.erase(nets.begin(), nets.begin() + extra);
        story.moments.erase(story.moments.begin(), story.moments.begin() + extra);
    }
    story.before = net - std::accumulate(nets.begin(), nets.end(), 0);
    MoneyStory::Line line{.subject = true};
    int              sum = story.before;
    for (int one : nets) line.net.push_back(sum += one);
    story.lines.push_back(std::move(line));
    return story;
}

//----------------------------------------------------------------

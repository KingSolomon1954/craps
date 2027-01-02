//----------------------------------------------------------------
//
// File: ShownRepeats.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownRepeats.h>
#include <gui/model/ShownDice.h>
#include <craps/PlayerStats.h>
#include <craps/RollStats.h>
#include <algorithm>
#include <cmath>

using namespace Gui;

namespace {

ShownRepeats
copyRuns(const Craps::Repeaters& from, const Craps::Repeaters* session,
         const std::string& words, const std::string& title, const std::string& about)
{
    ShownRepeats repeats{.words = words, .title = title, .about = about};
    for (unsigned number : {4u, 5u, 6u, 8u, 9u, 10u})
    {
        ShownRepeats::Number& one = repeats.numbers[number];
        for (const auto& [hits, runs] : from.buckets(number))
        {
            if (runs == 0) continue;
            if (hits == 0)
            {
                one.none += runs;
                continue;
            }
            one.runs[std::min(hits, ShownRepeats::columns)] += runs;
            one.total += runs;
            one.most   = std::max(one.most, hits);
        }
        if (session) one.now = session->running(number);
    }
    return repeats;
}

} // namespace

//----------------------------------------------------------------

std::vector<ShownRepeats>
Gui::repeatsOf(const Craps::RollStats& stats, const Craps::RollStats* session)
{
    return {copyRuns(stats.pointRepeaters, session ? &session->pointRepeaters : nullptr,
                     "Before Any 7", "How Many Times Did a Number Come Before a 7?",
                     "Every roll counts, those of the come out too."),
            copyRuns(stats.placeRepeaters, session ? &session->placeRepeaters : nullptr,
                     "Seven Out", "How Many Times Did a Number Come Before the Seven Out?",
                     "Only rolls with the point on count, as for Place bets.")};
}

//----------------------------------------------------------------

std::vector<ShownRepeats>
Gui::repeatsOf(const Craps::PlayerStats& stats, const Craps::PlayerStats* session)
{
    return {copyRuns(stats.pointRepeaters, session ? &session->pointRepeaters : nullptr,
                     "Pass, Come", "How Many Times Did a Pass or Come Number Hit Before a 7?",
                     "The roll that sets the number is the first time."),
            copyRuns(stats.placeRepeaters, session ? &session->placeRepeaters : nullptr,
                     "Place", "How Many Times Did a Place Bet Win Before the Seven Out?",
                     "The tip of a number has the bets that lost before they won."),
            copyRuns(stats.buyRepeaters, session ? &session->buyRepeaters : nullptr,
                     "Buy", "How Many Times Did a Buy Bet Win Before the Seven Out?",
                     "The tip of a number has the bets that lost before they won.")};
}

//----------------------------------------------------------------
//
// After each time it is the number again or a seven.
//
double
Gui::fairRepeats(unsigned number, unsigned times)
{
    const double ways  = waysToRoll(number);
    const double again = ways / (ways + 6.0);
    const double least = std::pow(again, times - 1.0);
    return times >= ShownRepeats::columns ? least : least * (1.0 - again);
}

//----------------------------------------------------------------

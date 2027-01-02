//----------------------------------------------------------------
//
// File: ShownDice.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownDice.h>
#include <craps/RollStats.h>
#include <algorithm>
#include <cmath>

using namespace Gui;

namespace {

constexpr std::array<unsigned, 6> points{4, 5, 6, 8, 9, 10};
constexpr double passWins   = 244.0 / 495.0;
constexpr double pointsMade = 201.0 / 495.0;
constexpr double fieldWins  = 16.0 / 36.0;

double
chanceOf(unsigned total)
{
    return waysToRoll(total) / 36.0;
}

//----------------------------------------------------------------
//
// For hands of 0, 1, 2 rolls and so on, the chance to have that many or more. From
// one roll to the next a hand is on the come out, on one of the points, or over.
//
const std::vector<double>&
handLengths()
{
    static const std::vector<double> chances = []
    {
        std::vector<double>   all{1.0};
        double                comeOut = 1.0;
        std::array<double, 6> on{};
        while (all.back() > 1e-12)
        {
            double going = comeOut;
            for (double one : on) going += one;
            all.push_back(going);          // Another roll for all that are not over
            double next = comeOut * 12.0 / 36.0;
            for (std::size_t i = 0; i < points.size(); ++i)
            {
                const double hit = chanceOf(points[i]);
                next += on[i] * hit;
                on[i] = on[i] * (1.0 - hit - chanceOf(7)) + comeOut * hit;
            }
            comeOut = next;
        }
        return all;
    }();
    return chances;
}

//----------------------------------------------------------------

/// The same for the rolls that one point is on
double
pointOnFor(unsigned rolls)
{
    double sum = 0.0;
    for (unsigned point : points)
    {
        sum += waysToRoll(point) / 24.0 *
               std::pow(1.0 - chanceOf(point) - chanceOf(7), rolls - 1.0);
    }
    return sum;
}

} // namespace

//----------------------------------------------------------------

unsigned
Gui::waysToRoll(unsigned total)
{
    if (total < 2 || total > 12) return 0;
    return total <= 7 ? total - 1 : 13 - total;
}

//----------------------------------------------------------------
//
// The average of the longest is the sum of the chances that it is at least 1, at
// least 2 and so on.
//
double
Gui::usualLongest(double count, const std::function<double(unsigned)>& atLeast)
{
    constexpr unsigned most = 5000;
    if (count <= 0.0) return 0.0;
    double sum = 0.0;
    for (unsigned length = 1; length <= most; ++length)
    {
        const double one  = std::clamp(atLeast(length), 0.0, 1.0);
        const double some = one >= 1.0 ? 1.0 : -std::expm1(count * std::log1p(-one));
        sum += some;
        if (some < 1e-6) break;
    }
    return sum;
}

//----------------------------------------------------------------
//
// A run can start at the first try and after each miss.
//
double
Gui::usualRun(unsigned tries, double chance)
{
    if (tries == 0) return 0.0;
    return usualLongest(tries * (1.0 - chance) + chance, [&](unsigned length)
    {
        return length > tries ? 0.0 : std::pow(chance, length);
    });
}

//----------------------------------------------------------------

ShownDice
Gui::diceOf(const Craps::RollStats& stats, const Craps::RollStats* session)
{
    ShownDice dice;
    dice.rolls    = stats.numRolls;
    dice.hands    = stats.sevenOuts.count();
    dice.comeOuts = stats.comeOutRolls.count();
    dice.naturals = stats.passWinsComeOut.count();
    dice.craps    = stats.passLoseComeOut.count();

    // pick gives the same counter of both statistics
    const auto streak = [&](const auto& pick, double usual)
    {
        Streak result{.longest = pick(stats).longest(), .usual = usual};
        if (session) result.now = pick(*session).run();
        return result;
    };
    for (unsigned number : points)
    {
        const Craps::PointCounts& point = stats.passPntCnts[number];
        dice.points[number] = {stats.anyEstPntCnts[number].count(), point.wins.count(),
                               point.lose.count()};
        dice.made += point.wins.count();
    }
    for (unsigned total = 2; total <= 12; ++total)
    {
        dice.all[total]     = stats.numberCounts[total].count();
        dice.pointOn[total] = stats.pointNumberCounts[total].count();
        dice.waits[total]   = streak([&](const auto& from) { return from.droughts[total]; },
                                     usualRun(dice.rolls, 1.0 - chanceOf(total)));
        dice.inRow[total]   = streak([&](const auto& from) { return from.numberCounts[total]; },
                                     usualRun(dice.rolls, chanceOf(total)));
    }

    const double hands = dice.hands + (dice.rolls > 0 ? 1.0 : 0.0);  // And the one going on
    dice.handRolls = streak([](const auto& from) { return from.shooterCounts; },
        usualLongest(hands, [](unsigned rolls)
        {
            return rolls < handLengths().size() ? handLengths()[rolls] : 0.0;
        }));
    dice.pointRolls = streak([](const auto& from) { return from.pointRolls; },
                             usualLongest(stats.numPointsEstablished, pointOnFor));
    dice.handPoints = streak([](const auto& from) { return from.pointsMadeInHand; },
        usualLongest(hands, [](unsigned made) { return std::pow(pointsMade, made); }));

    const auto addBet = [&](BetName name, unsigned number, bool won, double chance,
                            unsigned tries, const auto& pick)
    {
        dice.bets.push_back({name, number, won, streak(pick, usualRun(tries, chance))});
    };
    const unsigned passes = stats.passLineWins.count() + stats.passLineLose.count();
    addBet(BetName::PassLine, 0, true, passWins, passes,
           [](const auto& from) { return from.passLineWins; });
    addBet(BetName::PassLine, 0, false, 1.0 - passWins, passes,
           [](const auto& from) { return from.passLineLose; });
    addBet(BetName::Field, 0, true, fieldWins, dice.rolls,
           [](const auto& from) { return from.fieldBetWins; });
    addBet(BetName::Field, 0, false, 1.0 - fieldWins, dice.rolls,
           [](const auto& from) { return from.fieldBetLose; });
    for (unsigned number : {4u, 6u, 8u, 10u})
    {
        ShownDice::Hardway& hard = dice.hardways[number];
        hard = {stats.hardwayCounts[number].wins.count(), stats.hardwayEasy[number].count(),
                stats.hardwaySeven[number].count()};
        addBet(BetName::Hardway, number, true, 1.0 / (waysToRoll(number) + 6.0),
               hard.made + hard.easy + hard.sevens,
               [number](const auto& from) { return from.hardwayCounts[number].wins; });
    }
    return dice;
}

//----------------------------------------------------------------

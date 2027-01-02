//----------------------------------------------------------------
//
// File: ShownDice.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/EnumBetName.h>
#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace Craps { class RollStats; }  // fwd

namespace Gui {

/// How long something went on at most
struct Streak
{
    unsigned                longest = 0;
    std::optional<unsigned> now{};       ///< In progress. Only known for the table in play.
    double                  usual   = 0.0;  ///< The longest to expect from fair dice
};

/// What the dice did, in one session or in all of them
struct ShownDice
{
    struct Hardway
    {
        unsigned made   = 0;
        unsigned easy   = 0;      ///< Lost to the number made the easy way
        unsigned sevens = 0;      ///< Lost to a seven
    };
    struct Point
    {
        unsigned set  = 0;
        unsigned made = 0;
        unsigned lost = 0;        ///< To a seven out
    };
    /// Of a bet, had it been made every time
    struct BetStreak
    {
        BetName  name   = BetName::PassLine;
        unsigned number = 0;
        bool     won    = true;
        Streak   streak{};
    };

    unsigned rolls    = 0;
    unsigned hands    = 0;        ///< Ended by a seven out
    unsigned made     = 0;        ///< Points
    unsigned comeOuts = 0;        ///< Come out rolls, those that set a point too
    unsigned naturals = 0;        ///< Of them
    unsigned craps    = 0;
    std::array<unsigned, 13> all{};      ///< By the total of the dice
    std::array<unsigned, 13> pointOn{};  ///< Only rolls with the point on
    std::array<Hardway, 11>  hardways{}; ///< At 4, 6, 8 and 10
    std::array<Point, 11>    points{};   ///< At the points
    std::array<Streak, 13>   waits{};    ///< Rolls without the total
    std::array<Streak, 13>   inRow{};    ///< The total again and again
    Streak                   handRolls;  ///< Of one shooter
    Streak                   pointRolls; ///< With the same point on
    Streak                   handPoints; ///< Made by one shooter
    std::vector<BetStreak>   bets;
};

/// Copies them. What goes on now is in the statistics of the session, if there is one.
ShownDice diceOf(const Craps::RollStats& stats, const Craps::RollStats* session);

/// The ways two dice can make a total, of 36
unsigned waysToRoll(unsigned total);

/// The longest to expect of this many, when atLeast(n) is the chance that one of them
/// is n or longer
double usualLongest(double count, const std::function<double(unsigned)>& atLeast);

/// The same for something with this chance at each try, again and again
double usualRun(unsigned tries, double chance);

} // namespace Gui

//----------------------------------------------------------------

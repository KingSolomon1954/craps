//----------------------------------------------------------------
//
// File: ShownRepeats.h
//
//----------------------------------------------------------------

#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class PlayerStats; class Repeaters; class RollStats; }  // fwd

namespace Gui {

/// How many times a number came before a seven ended it, for one way to count
struct ShownRepeats
{
    /// The last column has all runs of that many and more.
    static constexpr unsigned columns = 8;

    struct Number
    {
        std::array<unsigned, columns + 1> runs{};  ///< By how many times, from 1
        unsigned                total = 0;         ///< Runs, those at 0 not counted
        unsigned                none  = 0;         ///< Bets that lost before they won
        unsigned                most  = 0;         ///< Times in one run
        std::optional<unsigned> now{};             ///< In the run that goes on
    };
    std::string               words;     ///< For the button
    std::string               title;
    std::string               about;
    std::array<Number, 11>    numbers{}; ///< At the points
};

/// The ways to count that a table has, and those of a player. What goes on now is in the
/// statistics of the session, if there is one.
std::vector<ShownRepeats> repeatsOf(const Craps::RollStats& stats,
                                    const Craps::RollStats* session);
std::vector<ShownRepeats> repeatsOf(const Craps::PlayerStats& stats,
                                    const Craps::PlayerStats* session);

/// The share of the runs of a number that fair dice give this many times, or this many
/// and more for the last column
double fairRepeats(unsigned number, unsigned times);

} // namespace Gui

//----------------------------------------------------------------

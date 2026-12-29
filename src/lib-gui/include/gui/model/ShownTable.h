//----------------------------------------------------------------
//
// File: ShownTable.h
//
//----------------------------------------------------------------

#pragma once

#include <gen/MoneyUtils.h>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

namespace Craps { class CrapsTable; }  // fwd

namespace Gui {

struct ShownPlayer
{
    std::string name;
    Gen::Money  balance = 0;
    int         net     = 0;      ///< Since the session started
    unsigned    numBets = 0;      ///< On the table, progressive bets too
    Gen::Money  onTable = 0;
    bool        isUser    = false;
    bool        isShooter = false;
};

struct ShownTable
{
    static constexpr std::size_t numSeats = 6;
    static constexpr std::size_t userSeat = 1;  ///< Lower left

    /// What a bet pays. Nothing when to is 0.
    struct Pays
    {
        unsigned pays = 0;
        unsigned to   = 0;
    };

    std::string name;
    unsigned    minBet  = 0;
    unsigned    maxBet  = 0;
    unsigned    maxOdds = 0;
    unsigned    point   = 0;      ///< 0 on a come out roll
    unsigned    rolls   = 0;      ///< This session. The dice say nothing at 0.
    unsigned    die1    = 0;
    unsigned    die2    = 0;
    std::array<Pays, 13>     field{};   ///< By the total of the dice
    std::array<std::optional<ShownPlayer>, numSeats> seats;
};

/// Copies a table. Only for the event thread, where nothing else changes it.
ShownTable copyTable(const Craps::CrapsTable& table, const std::string& userId);

/*-----------------------------------------------------------*//**

@struct ShownTable

@brief The copy of the table that everything on the screen is drawn from.

Nothing that draws reads the engine, so nothing can show the result of
a roll early. The user always has the same seat, and the others follow in
the order they shoot, from the last seat on to the first. See "Keeping the Result Secret" in the GUI part of the
design document.

*/

} // namespace Gui

//----------------------------------------------------------------

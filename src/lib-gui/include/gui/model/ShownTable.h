//----------------------------------------------------------------
//
// File: ShownTable.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/RollHistoryFormat.h>
#include <craps/EnumBetName.h>
#include <gen/MoneyUtils.h>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class CrapsTable; }  // fwd

namespace Gui {

/// One bet on the felt. Progressive bets are not among them.
struct ShownBet
{
    BetName    name   = BetName::Invalid;
    unsigned   number = 0;        ///< The number it is on, 0 if on none
    Gen::Money amount = 0;        ///< Without the odds
    Gen::Money odds   = 0;
};

struct ShownPlayer
{
    std::string name;
    Gen::Money  balance = 0;
    int         net     = 0;      ///< Since the session started
    unsigned    numBets = 0;      ///< On the table, progressive bets too
    Gen::Money  onTable = 0;
    unsigned    numProgressive = 0;  ///< Those of numBets that are progressive
    Gen::Money  progressive    = 0;  ///< Their part of onTable
    bool        isUser    = false;
    bool        isShooter = false;
    std::vector<ShownBet> bets;
};

struct ShownRoll
{
    enum class What { Plain, Point, Winner, SevenOut };

    unsigned die1 = 0;
    unsigned die2 = 0;
    What     what = What::Plain;
};

/// Seen from the house's side: it wins what the players lose.
struct ShownHouse
{
    int        net     = 0;       ///< Since the session started
    unsigned   numBets = 0;       ///< On the table now
    Gen::Money onTable = 0;
    Gen::Money lastIn  = 0;       ///< Won on the last roll
    Gen::Money lastOut = 0;       ///< Paid on the last roll
    unsigned   won     = 0;       ///< Bets, this session
    unsigned   lost    = 0;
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
    ShownHouse               house;
    std::vector<ShownRoll>   history;   ///< Newest first
    Ctrl::RollHistoryFormat  rollFormat = Ctrl::RollHistoryFormat::Spaced;
};

/// Copies a table. Only for the event thread, where nothing else changes it.
/// rollFormat is a setting of the player, and is left to the caller.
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

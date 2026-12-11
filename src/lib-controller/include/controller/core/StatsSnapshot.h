//----------------------------------------------------------------
//
// File: StatsSnapshot.h
//
//----------------------------------------------------------------
#pragma once

#include <craps/BankStats.h>
#include <craps/PlayerStats.h>
#include <craps/TableStats.h>

namespace Ctrl {

/// @brief Everything a View needs to show the statistics of one player.
///
///  A copy, so the View can keep it while the game goes on.
struct PlayerStatsSnapshot
{
    /// True when the player is not part of this run of the game and was
    /// read from the player's file. The session statistics are then empty.
    bool fromFile = false;

    Craps::PlayerStats session;       ///< This session so far
    Craps::PlayerStats alltime;       ///< Saved, without the session
    Craps::BankStats   bankSession;
    Craps::BankStats   bankAlltime;

    /// Bank balances. The original is 0 when it was not kept.
    Gen::Money originalStartBalance = 0;   ///< When first created
    Gen::Money sessionStartBalance  = 0;   ///< When this session began
    Gen::Money balance              = 0;   ///< Now
};

/// The same for a table.
struct TableStatsSnapshot
{
    /// True when the table is not the one in play and was read from the
    /// table's file. The session statistics are then empty.
    bool fromFile = false;

    Craps::TableStats  session;
    Craps::TableStats  alltime;
    Craps::BankStats   bankSession;
    Craps::BankStats   bankAlltime;

    /// Bank balances. The original is 0 when it was not kept.
    Gen::Money originalStartBalance = 0;   ///< When first created
    Gen::Money sessionStartBalance  = 0;   ///< When this session began
    Gen::Money balance              = 0;   ///< Now
};

/*-----------------------------------------------------------*//**
@struct PlayerStatsSnapshot
@struct TableStatsSnapshot
@brief Copies of the statistics of a player or a table.

A player or table that is in play is copied from memory. Any other is read
from its file without being loaded into the game, so looking at its
statistics changes nothing. See CrapsReaders::readPlayerStatsSnapshot()
and readTableStatsSnapshot().
*/
} // namespace Ctrl
//----------------------------------------------------------------

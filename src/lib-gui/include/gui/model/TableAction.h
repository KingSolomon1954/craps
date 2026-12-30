//----------------------------------------------------------------
//
// File: TableAction.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/BetFlags.h>
#include <craps/EnumBetName.h>
#include <gen/MoneyUtils.h>

namespace Gui {

/// What a bet, or its odds, is to become
struct BetOrder
{
    BetName    name   = BetName::Invalid;
    unsigned   number = 0;      ///< Of the location, 0 if it has none
    bool       odds   = false;
    unsigned   betId  = 0;      ///< The bet the odds are for
    Gen::Money total  = 0;
};

/// Turning bets off or on
struct FlagOrder
{
    bool allBets = false;       ///< Or only the one of the BetOrder
    Ctrl::BetFlags::Change change = Ctrl::BetFlags::Change::TableDefault;
};

/// What the user asked for on the table
struct TableAction
{
    enum class What { Nothing, Bet, RemoveBet, SetFlags, Undo, Roll };

    What      what = What::Nothing;
    BetOrder  bet{};            ///< For Bet, RemoveBet and SetFlags
    FlagOrder flags{};          ///< For SetFlags
};

} // namespace Gui

//----------------------------------------------------------------

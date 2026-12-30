//----------------------------------------------------------------
//
// File: TableAction.h
//
//----------------------------------------------------------------

#pragma once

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

/// What the user asked for with a click on the table
struct TableAction
{
    enum class What { Nothing, Bet, Undo, Roll };

    What     what = What::Nothing;
    BetOrder bet{};             ///< Only for Bet
};

} // namespace Gui

//----------------------------------------------------------------

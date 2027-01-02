//----------------------------------------------------------------
//
// File: TableAction.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/AnimationSpeed.h>
#include <controller/core/BetFlags.h>
#include <craps/EnumBetName.h>
#include <gui/model/ShownTable.h>
#include <gen/MoneyUtils.h>
#include <string>

namespace Gui {

/// What a bet, or its odds, is to become
struct BetOrder
{
    BetName    name   = BetName::Invalid;
    unsigned   number = 0;      ///< Of the location, 0 if it has none
    bool       odds   = false;
    unsigned   betId  = 0;      ///< The bet the odds are for
    Gen::Money total  = 0;
    Craps::ProgressiveKind progressive = Craps::ProgressiveKind::Invalid;

    BetPlace place() const { return {name, number, progressive}; }
};

/// Turning bets off or on
struct FlagOrder
{
    bool allBets = false;       ///< Or only the one of the BetOrder
    Ctrl::BetFlags::Change change = Ctrl::BetFlags::Change::TableDefault;
};

/// The odds to put on by themselves. All nothing takes the setting away.
struct AutoOddsOrder
{
    unsigned   point    = 0;    ///< 0 for all of them
    unsigned   multiple = 0;    ///< Times the bet,
    Gen::Money amount   = 0;    ///< or in dollars,
    bool       most     = false;  ///< or what the table allows
    bool       on       = false;  ///< For SwitchAutoOdds
};

/// Where to save the bet of the BetOrder, or what to change in a QuickBet
struct QuickBetOrder
{
    std::string entry;          ///< Also the one to apply or change
    bool        isNew = false;
    Gen::Money  odds  = 0;      ///< Saved with the bet when not 0
    std::string newName{};      ///< For RenameQuickBet
    std::size_t index   = 0;    ///< Which bet of the entry to change or remove
    Gen::Money  amount  = 0;    ///< For SetQuickBetAmount
};

/// Whom to switch to, rename, or have join or leave
struct PlayerOrder
{
    std::string id;
    std::string name{};         ///< The new one, for RenamePlayer and CreatePlayer
    std::string about{};        ///< For CreatePlayer
};

/// For SwitchTable and SetBuddyFollow
struct TableOrder
{
    std::string id{};
    bool        buddiesFollow = true;
    Ctrl::BuddyFollow follow  = Ctrl::BuddyFollow::Follow;
};

/// What the user asked for on the table
struct TableAction
{
    enum class What
    {
        Nothing, Bet, RemoveBet, TakeDownAll, SetFlags, SetAutoOdds, SwitchAutoOdds,
        PresetAutoOdds, ClearAutoOdds, SaveQuickBet, ApplyQuickBet,
        RenameQuickBet, DeleteQuickBet, SetQuickBetAmount, RemoveFromQuickBet, SetRollFormat,
        SetAnimationSpeed,
        SwitchPlayer, RenamePlayer, CreatePlayer, DeletePlayer, BuddyJoins, BuddyLeaves,
        BuddyPlays, BuddyWatches, SwitchTable, SetBuddyFollow, SetBuddyRolls, PauseBuddyRolls,
        Undo, Roll,
        Quit
    };

    What      what = What::Nothing;
    BetOrder  bet{};            ///< For what is about a bet
    FlagOrder flags{};          ///< For SetFlags
    AutoOddsOrder autoOdds{};   ///< For SetAutoOdds
    QuickBetOrder quickBet{};   ///< For what is about a QuickBet
    Ctrl::RollHistoryFormat rollFormat = Ctrl::RollHistoryFormat::Spaced;
    Ctrl::AnimationSpeed animationSpeed = Ctrl::AnimationSpeed::Normal;
    Ctrl::BuddyRollSettings buddyRolls{};   ///< For SetBuddyRolls
    bool        pause = false;  ///< For PauseBuddyRolls, or else go on
    PlayerOrder player{};       ///< For what is about a player
    TableOrder  table{};        ///< For what is about going to another table
};

} // namespace Gui

//----------------------------------------------------------------

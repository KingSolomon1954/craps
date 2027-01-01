//----------------------------------------------------------------
//
// File: GameEvents.h
//
//----------------------------------------------------------------

#pragma once
#include <controller/automation/AutoRollClock.h>
#include <controller/configuration/AnimationSpeed.h>
#include <controller/core/BetFlags.h>
#include <controller/automation/BetSpec.h>
#include <controller/configuration/BuddyFollow.h>
#include <controller/core/GameMessage.h>
#include <controller/configuration/RollHistoryFormat.h>
#include <craps/CrapsTypes.h>
#include <craps/EnumBetName.h>
#include <craps/LastRollStats.h>
#include <craps/ProgressiveKind.h>
#include <craps/RecordWatch.h>
#include <gen/MoneyUtils.h>
#include <gen/ErrorPass.h>
#include <string>

namespace Ctrl {

enum class EventSource
{
    Unset,
    Model,                    ///< Craps engine originated event
    View,                     ///< View ( Cui / Gui ) originated event
    Controller                ///< Controller ( Ctrl ) originated event
};

enum class EventType
{
    Unset,                     ///< uninitialized, treat as illegal

    // Requests
    ReqRollDice,
    ReqMakeBet,
    ReqOddsBet,
    ReqRemoveBet,
    ReqMakeProgressiveBet,
    ReqRemoveProgressiveBet,
    ReqTakeDownAllBets,
    ReqUndoBet,
    ReqApplyQuickBets,
    ReqEditQuickBets,
    ReqEditAutoOdds,
    ReqSetBetFlags,
    ReqSetAnimationSpeed,
    ReqSetRollHistoryFormat,
    ReqSwitchPlayer,
    ReqSwitchTable,
    ReqSetBuddyFollow,
    ReqManagePlayer,
    ReqTerminate,
    ReqReadyForRoll,
    ReqSetPaused,
    ReqUserActive,
    ReqAutoRollDue,
    ReqSetBuddyRollSettings,

    // Responses
    RspMakeBet,
    RspOddsBet,
    RspRemoveBet,
    RspMakeProgressiveBet,
    RspRemoveProgressiveBet,
    RspTakeDownAllBets,
    RspUndoBet,
    RspApplyQuickBets,
    RspEditQuickBets,
    RspEditAutoOdds,
    RspSetBetFlags,
    RspChangeBet,              // not yet implemented
    RspSwitchPlayer,
    RspSwitchTable,
    RspManagePlayer,

    // Unsolicited
    UslBettingClosed,
    UslDiceThrowStart,
    UslDiceNewValue,
    UslResolveBetsStart,
    UslResolveBetsEnd,
    UslPointEstablished,
    UslSevenOut,
    UslPassLineWinner,
    UslNewShooter,
    UslBettingOpened,
    UslAutoOddsApplied,
    UslAutoRollTimer,

    UslBetMade,
    UslBetResolved,
    UslBetRemoved,
    UslBetChanged,
    UslUserPlayerSwitched,
    UslTableSwitched,
    UslPlayerRenamed,
    UslRollHistoryFormatChanged,
    UslGameMessage,
    UslRecordBroken,

    UslTableBetsChanged,
    UslTableSessionStatsChanged,
    UslTableLastRollStatsChanged,
    UslTableBalanceChanged,

    UslPlayerBetsChanged,
    UslPlayerSessionStatsChanged,
    UslPlayerLastRollStatsChanged,
    UslPlayerBalanceChanged,
    UslPlayerJoinedTable,
    UslPlayerLeftTable
};

//----------------------------------------------------------------

using EventId       = std::uint64_t;
using CorrelationId = std::uint64_t;

EventId       getNextEventId();
CorrelationId getNextCorrelationId();

/*-----------------------------------------------------------*//**

@brief Base class for all Events

There are three categories of Events:

@li Request Events (prefix Req) - requesting some action be taken
@li Response Events (prefix Rsp) - response to a request
@li Unsolicited Events (prefix Usl) - something of interest happened

There are three Sources of Events, aligned with the
Model/View/Controller design (See Ctrl::EventSource):

@li Model - The Craps engine
@li View - The CUI or GUI
@li Controller - The Controller

Unique ID (See Ctrl::EventId):

Every event gets a globally unique value for unique ID.

Correlation ID (See Ctrl::CorrelationId):

Every event also carries a correlationId allowing users to match up
Requests with Responses.  By default, for convenience, the correlationId
is set to the uniqueId. In the case of Response Events, the caller is
responsible for overwriting the correlationId with the source event's
correlationId.

*/
struct GameEvent
{
    EventSource   source        = EventSource::Unset;  ///< Came from where
    EventType     type          = EventType::Unset;    ///< Name of the Event
    EventId       id            = 0;                   ///< Unique ID
    CorrelationId correlationId = 0;                   ///< Correlation ID

    GameEvent(EventSource source, EventType type)
        : source(source),
          type(type),
          id(getNextEventId()),
          correlationId(getNextCorrelationId())
    {
    }
};

//----------------------------------------------------------------
//
// Unsolicited
//
//----------------------------------------------------------------

/// The Table is now open for betting
struct UslBettingOpened : public GameEvent
{
    UslBettingOpened()
        : GameEvent{EventSource::Model, EventType::UslBettingOpened}
    {}
};

//----------------------------------------------------------------

/// @brief Countdown timer for buddy rolls
///
/// The countdown for a buddy shooter's roll. The View counts down on
/// its own from remainingMs, so only changes are announced.
struct UslAutoRollTimer : public GameEvent
{
    enum class What
    {
        Started,    ///< Counting, remainingMs to go
        Paused,     ///< Held, remainingMs shown still
        Resumed,    ///< Counting again, remainingMs to go
        Cancelled   ///< No countdown: rolled, or no longer needed
    };

    What  what        = What::Cancelled;
    int   remainingMs = 0;

    UslAutoRollTimer()
        : GameEvent{EventSource::Controller, EventType::UslAutoRollTimer}
    {}
};

//----------------------------------------------------------------

/// The Table is now closed for betting
struct UslBettingClosed : public GameEvent
{
    UslBettingClosed()
        : GameEvent{EventSource::Model, EventType::UslBettingClosed}
    {}
};

//----------------------------------------------------------------

/// Dice have started rolling
struct UslDiceThrowStart : public GameEvent
{
    unsigned rollCount = 0;
    UslDiceThrowStart()
        : GameEvent{EventSource::Model, EventType::UslDiceThrowStart}
    {}
};

//----------------------------------------------------------------

/// There is a new dice value
struct UslDiceNewValue : public GameEvent
{
    unsigned rollCount = 0;
    unsigned val = 0;
    unsigned d1 = 0;
    unsigned d2 = 0;

    UslDiceNewValue()
        : GameEvent{EventSource::Model, EventType::UslDiceNewValue}
    {}
};

//----------------------------------------------------------------

/// The Table has started adjudicating bets
struct UslResolveBetsStart : public GameEvent
{
    UslResolveBetsStart()
        : GameEvent{EventSource::Model, EventType::UslResolveBetsStart}
    {}
};

//----------------------------------------------------------------

/// The Table has finished adjudicating bets
struct UslResolveBetsEnd : public GameEvent
{
    UslResolveBetsEnd()
        : GameEvent{EventSource::Model, EventType::UslResolveBetsEnd}
    {}
};

//----------------------------------------------------------------

/// A point has been established
struct UslPointEstablished : public GameEvent
{
    unsigned point = 0;
    UslPointEstablished()
        : GameEvent{EventSource::Model, EventType::UslPointEstablished}
    {}
};

//----------------------------------------------------------------

/// Seven out
struct UslSevenOut : public GameEvent
{
    UslSevenOut()
        : GameEvent{EventSource::Model, EventType::UslSevenOut}
    {}
};

//----------------------------------------------------------------

/// Pass line winner
struct UslPassLineWinner : public GameEvent
{
    UslPassLineWinner()
        : GameEvent{EventSource::Model, EventType::UslPassLineWinner}
    {}
};

//----------------------------------------------------------------

/// Dice have moved to the next shooter
struct UslNewShooter : public GameEvent
{
    Craps::PlayerId playerId;

    UslNewShooter()
        : GameEvent{EventSource::Model, EventType::UslNewShooter}
    {}
};

//----------------------------------------------------------------

/// A bet has been accepted on the Table
struct UslBetMade : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::BetId    betId;
    BetName         betName;
    Gen::Money      contractAmount = 0;
    Gen::Money      oddsAmount     = 0;
    unsigned        pivot          = 0;

    UslBetMade()
        : GameEvent{EventSource::Model, EventType::UslBetMade}
    {}
};

//----------------------------------------------------------------

/// A bet has been removed from the Table
struct UslBetRemoved : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::BetId    betId;
    BetName         betName = BetName::Invalid;

    UslBetRemoved()
        : GameEvent{EventSource::Model, EventType::UslBetRemoved}
    {}
};

//----------------------------------------------------------------

/// A bet has changed on the Table
struct UslBetChanged : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::BetId    betId;
    BetName         betName;
    Gen::Money      contractAmount = 0;
    Gen::Money      oddsAmount     = 0;
    unsigned        pivot          = 0;

    UslBetChanged()
        : GameEvent{EventSource::Model, EventType::UslBetChanged}
    {}
};

//----------------------------------------------------------------

/// A single bet has been resolved
struct UslBetResolved : public GameEvent
{
    Craps::PlayerId playerId;                          ///< Player ID
    BetName         betName        = BetName::Invalid; ///< Bet Name
    Craps::BetId    betId          = 0;                ///< Bet ID
    Gen::Money      amountWin      = 0;                ///< Amount won
    Gen::Money      amountLose     = 0;                ///< Amount lost
    Gen::Money      returnToPlayer = 0;                ///< Due to "Off"
    Gen::Money      commission     = 0;                ///< Deducted Buy/Lay
    bool            progressive    = false;            ///< A progressive bet; betId is not a BetId

    UslBetResolved()
        : GameEvent{EventSource::Model, EventType::UslBetResolved}
    {}
};

//----------------------------------------------------------------

/// Number of bets on the Table have changed
struct UslTableBetsChanged : public GameEvent
{
    unsigned   numBetsOnTable;
    Gen::Money amountOnTable;

    UslTableBetsChanged()
        : GameEvent{EventSource::Model, EventType::UslTableBetsChanged}
    {}
};

//----------------------------------------------------------------

/// Table stats have changed
struct UslTableSessionStatsChanged : public GameEvent
{
    unsigned numBetsWon;
    unsigned numBetsLost;

    UslTableSessionStatsChanged()
        : GameEvent{EventSource::Model, EventType::UslTableSessionStatsChanged}
    {}
};

//----------------------------------------------------------------

/// Table stats for Last Roll have changed
struct UslTableLastRollStatsChanged : public GameEvent
{
    Craps::LastRollStats stats;

    UslTableLastRollStatsChanged()
        : GameEvent{EventSource::Model, EventType::UslTableLastRollStatsChanged}
    {}
};

//----------------------------------------------------------------

/// Amount of money on the Table has changed
struct UslTableBalanceChanged : public GameEvent
{
    Gen::Money balance;          // how much left in bank
    int        netBalance;       // profit/loss this session

    UslTableBalanceChanged()
        : GameEvent{EventSource::Model, EventType::UslTableBalanceChanged}
    {}
};

//----------------------------------------------------------------

/// Bets for Player has changed
struct UslPlayerBetsChanged : public GameEvent
{
    Craps::PlayerId playerId;
    unsigned        numBetsOnTable;
    Gen::Money      amountOnTable;

    UslPlayerBetsChanged()
        : GameEvent{EventSource::Model, EventType::UslPlayerBetsChanged}
    {}
};

//----------------------------------------------------------------

/// Player stats have changed for this session
struct UslPlayerSessionStatsChanged : public GameEvent
{
    Craps::PlayerId playerId;
    unsigned numBetsWon;
    unsigned numBetsLost;

    UslPlayerSessionStatsChanged()
        : GameEvent{EventSource::Model, EventType::UslPlayerSessionStatsChanged}
    {}
};

//----------------------------------------------------------------

/// Last roll stats for Player have changed
struct UslPlayerLastRollStatsChanged : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::LastRollStats stats;

    UslPlayerLastRollStatsChanged()
        : GameEvent{EventSource::Model, EventType::UslPlayerLastRollStatsChanged}
    {}
};

//----------------------------------------------------------------

/// Balance for Player has changed
struct UslPlayerBalanceChanged : public GameEvent
{
    Craps::PlayerId playerId;
    Gen::Money      balance;     // how much left in bank
    int             netBalance;  // profit/loss this session

    UslPlayerBalanceChanged()
        : GameEvent{EventSource::Model, EventType::UslPlayerBalanceChanged}
    {}
};

//----------------------------------------------------------------

/// New Player has joined the table
struct UslPlayerJoinedTable : public GameEvent
{
    Craps::PlayerId playerId;

    UslPlayerJoinedTable()
        : GameEvent{EventSource::Model, EventType::UslPlayerJoinedTable}
    {}
};

//----------------------------------------------------------------

/// Player has left the table
struct UslPlayerLeftTable : public GameEvent
{
    Craps::PlayerId playerId;

    UslPlayerLeftTable()
        : GameEvent{EventSource::Model, EventType::UslPlayerLeftTable}
    {}
};

//----------------------------------------------------------------
//
// Requests
//
//----------------------------------------------------------------

/// Player wants to make a bet
struct ReqMakeBet : public GameEvent
{
    Craps::PlayerId playerId;
    BetName         betName = BetName::Invalid;
    unsigned        pivot = 0;
    Gen::Money      contractAmount = 0;

    ReqMakeBet()
        : GameEvent{EventSource::View, EventType::ReqMakeBet}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqMakeBet
///
/// A player has one bet per spot, so asking for a
/// bet the player already has changes that bet's amount instead of
/// making a second one. Then changed is true, previousAmount is what it
/// was, and betId is the existing bet.
struct RspMakeBet : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    Craps::BetId    betId = 0;
    bool            changed = false;
    Gen::Money      previousAmount = 0;
    Gen::ErrorPass  error;

    RspMakeBet()
        : GameEvent{EventSource::Controller, EventType::RspMakeBet}
    {}
};

//----------------------------------------------------------------

/// The person wants to play as a different player
struct ReqSwitchPlayer : public GameEvent
{
    Craps::PlayerId playerId;   ///< The player to become the user player

    ReqSwitchPlayer()
        : GameEvent{EventSource::View, EventType::ReqSwitchPlayer}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqSwitchPlayer
///
/// If not switched, the user player is
/// unchanged and still at the table, and error says why.
struct RspSwitchPlayer : public GameEvent
{
    bool            switched = false;
    Craps::PlayerId fromPlayerId;   ///< The user player when asked
    Craps::PlayerId toPlayerId;     ///< The player asked for
    Gen::ErrorPass  error;

    RspSwitchPlayer()
        : GameEvent{EventSource::Controller, EventType::RspSwitchPlayer}
    {}
};

//----------------------------------------------------------------

/// @brief Move the user player to another table
///
/// Ask to move the user player, and the buddies who follow, to another
/// table. Betting must be open. Bets on the table come down and the money
/// is returned. The answer is RspSwitchTable.
struct ReqSwitchTable : public GameEvent
{
    Craps::TableId tableId;          ///< The table to go to
    bool           buddiesFollow = true;   ///< Buddies at the table go along

    ReqSwitchTable()
        : GameEvent{EventSource::View, EventType::ReqSwitchTable}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqSwitchTable.
///
/// If not switched, the table, the players and
/// their bets are as they were, and error says why.
struct RspSwitchTable : public GameEvent
{
    bool           switched = false;
    Craps::TableId fromTableId;      ///< The table when asked
    Craps::TableId toTableId;        ///< The table asked for
    std::string    toTableName;      ///< Its name, for the message
    unsigned       numBuddiesFollowed = 0;   ///< Buddies now at the new table
    unsigned       numBuddiesLeft     = 0;   ///< Buddies who left the game
    unsigned       numBetsReturned    = 0;   ///< Bets that came down
    Gen::ErrorPass error;

    RspSwitchTable()
        : GameEvent{EventSource::Controller, EventType::RspSwitchTable}
    {}
};

//----------------------------------------------------------------

/// @brief The table changed
///
/// Sent after RspSwitchTable, only when the switch
/// happened. Everything the View shows about the table, its players and
/// the bets is stale.
struct UslTableSwitched : public GameEvent
{
    Craps::TableId fromTableId;
    Craps::TableId toTableId;

    UslTableSwitched()
        : GameEvent{EventSource::Controller, EventType::UslTableSwitched}
    {}
};

//----------------------------------------------------------------

/// @brief Set buddies to follow during switch table
///
/// Change what the buddies do when the user player changes tables. 
/// It is kept with the user player. No response.
struct ReqSetBuddyFollow : public GameEvent
{
    BuddyFollow value = BuddyFollow::Follow;

    ReqSetBuddyFollow()
        : GameEvent{EventSource::View, EventType::ReqSetBuddyFollow}
    {}
};

//----------------------------------------------------------------

/// @brief The user player changed
///
/// Sent after RspSwitchPlayer, only when the
/// switch happened. Everything the View shows about the user is stale.
struct UslUserPlayerSwitched : public GameEvent
{
    Craps::PlayerId fromPlayerId;
    Craps::PlayerId toPlayerId;

    UslUserPlayerSwitched()
        : GameEvent{EventSource::Controller, EventType::UslUserPlayerSwitched}
    {}
};

//----------------------------------------------------------------

/// What ReqManagePlayer asks for.
enum class PlayerAction
{
    Rename,        ///< playerId gets the name
    Create,        ///< a new user player with the name
    Delete,        ///< playerId, a user player, is deleted
    BuddyJoins,    ///< buddy playerId sits at the table
    BuddyLeaves,   ///< buddy playerId leaves the table
    BuddyPlays,    ///< buddy playerId bets by its habits
    BuddyWatches   ///< buddy playerId stops betting, stays at the table
};

/// @brief Manager Players at the a table
///
/// The person wants to change the roster of players or who is at the
/// table. Answered by RspManagePlayer.
struct ReqManagePlayer : public GameEvent
{
    PlayerAction    action = PlayerAction::Rename;
    Craps::PlayerId playerId;   ///< Not used by Create
    std::string     name;       ///< Used by Rename and Create
    std::string     description;///< Used by Create; may be empty

    ReqManagePlayer()
        : GameEvent{EventSource::View, EventType::ReqManagePlayer}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqManagePlayer
///
/// If not ok, nothing changed and error says
/// why. For Create, playerId is the new player.
struct RspManagePlayer : public GameEvent
{
    PlayerAction    action = PlayerAction::Rename;
    bool            ok = false;
    Craps::PlayerId playerId;
    std::string     name;       ///< The player's name after the change
    Gen::ErrorPass  error;

    RspManagePlayer()
        : GameEvent{EventSource::Controller, EventType::RspManagePlayer}
    {}
};

//----------------------------------------------------------------

/// @brief Player's name has changed
///
/// Names already used by the View are stale.
struct UslPlayerRenamed : public GameEvent
{
    Craps::PlayerId playerId;
    std::string     newName;

    UslPlayerRenamed()
        : GameEvent{EventSource::Controller, EventType::UslPlayerRenamed}
    {}
};

//----------------------------------------------------------------

/// Make an Odds Bet
struct ReqOddsBet : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::BetId    betId = 0;
    Gen::Money      oddsAmount = 0;
    /// Count this change as part of the previous undo step, not a new one
    bool            undoJoinsPrevious = false;

    ReqOddsBet()
        : GameEvent{EventSource::View, EventType::ReqOddsBet}
    {}
};

//----------------------------------------------------------------

/// Answer to Make an Odds Bet
struct RspOddsBet : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    Craps::BetId    betId = 0;
    Gen::ErrorPass  error;

    RspOddsBet()
        : GameEvent{EventSource::Controller, EventType::RspOddsBet}
    {}
};

//----------------------------------------------------------------

/// @brief Change speed of dice roll animation
///
/// This affects the rest of this game.
/// The choice is remembered at quit. No response.
struct ReqSetAnimationSpeed : public GameEvent
{
    AnimationSpeed speed = AnimationSpeed::Normal;

    ReqSetAnimationSpeed()
        : GameEvent{EventSource::View, EventType::ReqSetAnimationSpeed}
    {}
};

//----------------------------------------------------------------

/// @brief Change how the roll history is shown
///
/// This affects the rest of this game.
/// The choice is remembered at quit. The answer is
/// UslRollHistoryFormatChanged.
struct ReqSetRollHistoryFormat : public GameEvent
{
    RollHistoryFormat format = RollHistoryFormat::Spaced;

    ReqSetRollHistoryFormat()
        : GameEvent{EventSource::View, EventType::ReqSetRollHistoryFormat}
    {}
};

//----------------------------------------------------------------

/// @brief The roll history format has changed
///
/// The roll history format has changed is now as given.
/// The View redraws.
struct UslRollHistoryFormatChanged : public GameEvent
{
    RollHistoryFormat format = RollHistoryFormat::Spaced;

    UslRollHistoryFormatChanged()
        : GameEvent{EventSource::Controller, EventType::UslRollHistoryFormatChanged}
    {}
};

//----------------------------------------------------------------

/// @brief A streak beat the session or all-time record
///
/// That or it ended after doing so.  See Craps::RecordWatch.
struct UslRecordBroken : public GameEvent
{
    Craps::RecordKind  kind   = Craps::RecordKind::NumberRun;
    unsigned           number = 0;      ///< The dice number, if the kind has one
    unsigned           length = 0;
    Craps::RecordScope scope  = Craps::RecordScope::Session;
    bool               ended  = false;  ///< length is final
    Craps::PlayerId    shooterId;       ///< Who was shooting when the roll began

    UslRecordBroken()
        : GameEvent{EventSource::Model, EventType::UslRecordBroken}
    {}
};

//----------------------------------------------------------------

/// @brief Something worth telling the player
///
/// Shown in the View's Message Area.
/// Sent for things only the Controller knows (buddy activity,
/// records). Not for errors or logging.
struct UslGameMessage : public GameEvent
{
    GameMessage message;

    UslGameMessage()
        : GameEvent{EventSource::Controller, EventType::UslGameMessage}
    {}
};

//----------------------------------------------------------------

/// @brief Take a bet off the table
///
/// Funds (contract and odds) return to the player.
struct ReqRemoveBet : public GameEvent
{
    Craps::PlayerId playerId;
    Craps::BetId    betId = 0;
    /// Count this removal as part of the previous undo step, not a new
    /// one. Set for every removal after the first in a batch.
    bool            undoJoinsPrevious = false;

    ReqRemoveBet()
        : GameEvent{EventSource::View, EventType::ReqRemoveBet}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqRemoveBet
///
/// When accepted, betName/pivot say what was
/// removed and returned is the money that went back to the player.
struct RspRemoveBet : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    Craps::BetId    betId = 0;
    BetName         betName = BetName::Invalid;
    unsigned        pivot = 0;
    Gen::Money      returned = 0;
    Gen::ErrorPass  error;

    RspRemoveBet()
        : GameEvent{EventSource::Controller, EventType::RspRemoveBet}
    {}
};

//----------------------------------------------------------------

/// @brief Player wants to place a progressive bet
///
/// Progressive bets are not ordinary bets: no BetName, no undo. A player
/// has at most one of each kind and number.
struct ReqMakeProgressiveBet : public GameEvent
{
    Craps::PlayerId             playerId;
    Craps::ProgressiveKind      kind   = Craps::ProgressiveKind::Invalid;
    unsigned                    number = 0;   ///< 0 for kinds that take none
    Gen::Money                  wager  = 0;

    ReqMakeProgressiveBet()
        : GameEvent{EventSource::View, EventType::ReqMakeProgressiveBet}
    {}
};

//----------------------------------------------------------------

/// Answer to ReqMakeProgressiveBet
struct RspMakeProgressiveBet : public GameEvent
{
    bool                   accepted = false;
    Craps::PlayerId        playerId;
    unsigned               progressiveId = 0;
    Gen::ErrorPass         error;

    RspMakeProgressiveBet()
        : GameEvent{EventSource::Controller, EventType::RspMakeProgressiveBet}
    {}
};

//----------------------------------------------------------------

/// @brief Player takes a progressive bet off the table
///
/// The wager comes back, with the winnings so far if the bet has reached
/// its lowest tier. A bet that is locked until the next come-out is refused.
struct ReqRemoveProgressiveBet : public GameEvent
{
    Craps::PlayerId playerId;
    unsigned        progressiveId = 0;

    ReqRemoveProgressiveBet()
        : GameEvent{EventSource::View, EventType::ReqRemoveProgressiveBet}
    {}
};

//----------------------------------------------------------------

/// Answer to ReqRemoveProgressiveBet
struct RspRemoveProgressiveBet : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    unsigned        progressiveId = 0;
    Gen::Money      returned = 0;     ///< Wager and winnings back to the player
    Gen::ErrorPass  error;

    RspRemoveProgressiveBet()
        : GameEvent{EventSource::Controller, EventType::RspRemoveProgressiveBet}
    {}
};

//----------------------------------------------------------------

/// @brief Player takes down every bet that can come down
///
/// Progressive bets too. Bets that have to stay are left alone, but their
/// odds come down. It is one undo step. The answer is RspTakeDownAllBets.
struct ReqTakeDownAllBets : public GameEvent
{
    Craps::PlayerId playerId;

    ReqTakeDownAllBets()
        : GameEvent{EventSource::View, EventType::ReqTakeDownAllBets}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqTakeDownAllBets
///
/// When accepted, message says how many came down, what came back and how
/// many had to stay. Otherwise error says why none did.
struct RspTakeDownAllBets : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     message;
    Gen::ErrorPass  error;

    RspTakeDownAllBets()
        : GameEvent{EventSource::Controller, EventType::RspTakeDownAllBets}
    {}
};

//----------------------------------------------------------------

/// @brief Undo the last bet
///
/// Take back the player's most recent bet change since the last roll.
struct ReqUndoBet : public GameEvent
{
    Craps::PlayerId playerId;

    ReqUndoBet()
        : GameEvent{EventSource::View, EventType::ReqUndoBet}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqUndoBet
///
/// When accepted, description says what was done,
/// e.g. "Took down your $10 Place 6 bet". Otherwise error says why, 
/// such as nothing to undo or betting being closed.
struct RspUndoBet : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     description;
    Gen::ErrorPass  error;

    RspUndoBet()
        : GameEvent{EventSource::Controller, EventType::RspUndoBet}
    {}
};

//----------------------------------------------------------------

/// @brief Apply a QuickBet
///
/// Apply the named QuickBets entry for a player. Always answers with
/// RspApplyQuickBets. The bet and balance events follow as for any bet.
struct ReqApplyQuickBets : public GameEvent
{
    Craps::PlayerId playerId;
    std::string     name;           ///< Name of the entry to apply

    ReqApplyQuickBets()
        : GameEvent{EventSource::View, EventType::ReqApplyQuickBets}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqApplyQuickBets
///
/// Accepted means the entry was applied, even
/// if some of its bets were skipped; see the counts. Otherwise error says
/// why nothing was tried, such as betting being closed or no such entry.
struct RspApplyQuickBets : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     name;
    unsigned        placed         = 0;
    unsigned        changed        = 0;
    unsigned        alreadyInPlace = 0;
    unsigned        skipped        = 0;
    std::string     headline;       ///< e.g. "3 placed, 1 skipped"
    std::string     skippedDetail;  ///< One line per skipped bet
    Gen::ErrorPass  error;

    RspApplyQuickBets()
        : GameEvent{EventSource::Controller, EventType::RspApplyQuickBets}
    {}
};

//----------------------------------------------------------------

/// @brief Change the player's QuickBets
///
/// Always answers with RspEditQuickBets.
///
/// | Action    | Uses                                                    |
/// | --------- | ------------------------------------------------------- |
/// | Create    | name (the new entry), spec                              |
/// | AddBet    | name (existing entry), spec                             |
/// | Rename    | name (existing entry), newName                          |
/// | SetAmount | name, index (of the bet in the entry), amount           |
/// | RemoveBet | name, index                                             |
/// | Delete    | name                                                    |
struct ReqEditQuickBets : public GameEvent
{
    enum class Action { Create, AddBet, Rename, SetAmount, RemoveBet, Delete };

    Craps::PlayerId playerId;
    Action          action = Action::Create;
    std::string     name;           ///< New entry's name, or the entry to change
    BetSpec         spec;           ///< The bet to save (Create, AddBet)
    std::string     newName;        ///< Rename
    std::size_t     index  = 0;     ///< SetAmount, RemoveBet: which bet
    Gen::Money      amount = 0;     ///< SetAmount

    ReqEditQuickBets()
        : GameEvent{EventSource::View, EventType::ReqEditQuickBets}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqEditQuickBets
///
/// When accepted, message says what was done, e.g. Added Place 6 $24 to
/// "Place Hi". Otherwise error says why not.  Changes are kept in the
/// player's prefs and saved with the players.
struct RspEditQuickBets : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     name;
    std::string     message;
    Gen::ErrorPass  error;

    RspEditQuickBets()
        : GameEvent{EventSource::Controller, EventType::RspEditQuickBets}
    {}
};

//----------------------------------------------------------------

/// @brief Change the player's AutoOdds
///
/// Always answers with RspEditAutoOdds. Nothing here touches the table.
///
/// | Action     | Uses                                                   |
/// | ---------- | ------------------------------------------------------ |
/// | SetEnabled | enabled                                                |
/// | Set        | betName, point (0 = all points), and one of multiple,  |
/// |            | amount or maxOdds. An amount is exact dollars, a       |
/// |            | multiple is times the contract. None of them unsets.   |
/// | Preset345  | nothing; 3x on 4 and 10, 4x on 5 and 9, 5x on 6 and 8  |
/// | Clear      | nothing; clears every setting                          |
struct ReqEditAutoOdds : public GameEvent
{
    enum class Action { SetEnabled, Set, Preset345, Clear };

    Craps::PlayerId playerId;
    Action          action   = Action::SetEnabled;
    bool            enabled  = false;
    BetName         betName  = BetName::Invalid;
    unsigned        point    = 0;
    unsigned        multiple = 0;
    Gen::Money      amount   = 0;
    bool            maxOdds  = false;   ///< The most the table allows

    ReqEditAutoOdds()
        : GameEvent{EventSource::View, EventType::ReqEditAutoOdds}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqEditAutoOdds
///
/// When accepted, message says what was done,
/// e.g. "AutoOdds for PassLine 6: set to 5x". Otherwise error says why not.
/// Changes are kept in the player's prefs and saved with the players.
struct RspEditAutoOdds : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     message;
    Gen::ErrorPass  error;

    RspEditAutoOdds()
        : GameEvent{EventSource::Controller, EventType::RspEditAutoOdds}
    {}
};

//----------------------------------------------------------------

/// @brief Auto Odds have been applied
///
/// Sent after betting reopens when AutoOdds put odds on, or wanted to and
/// could not. The odds bets themselves are announced by the usual bet
/// events. headline is e.g. "AutoOdds: 2 placed", skippedDetail has one
/// line per odds not placed.
struct UslAutoOddsApplied : public GameEvent
{
    Craps::PlayerId playerId;
    unsigned        placed  = 0;
    unsigned        skipped = 0;
    std::string     headline;
    std::string     skippedDetail;

    UslAutoOddsApplied()
        : GameEvent{EventSource::Controller, EventType::UslAutoOddsApplied}
    {}
};

//----------------------------------------------------------------

/// @brief Turn bets off or on
///
/// Always answers with RspSetBetFlags. Betting must
/// be open.
///
/// scope says which bets: Bet is the one named by betId, the others are
/// every bet of the player that can take a flag in that category. change
/// says what to do; see BetFlags::newState().
struct ReqSetBetFlags : public GameEvent
{
    Craps::PlayerId     playerId;
    BetFlags::Scope     scope  = BetFlags::Scope::Bet;
    Craps::BetId        betId  = 0;
    BetFlags::Change    change = BetFlags::Change::NotWorking;

    ReqSetBetFlags()
        : GameEvent{EventSource::View, EventType::ReqSetBetFlags}
    {}
};

//----------------------------------------------------------------

/// @brief Answer to ReqSetBetFlags
///
/// When accepted, message says what was done, e.g. "Odds bets set to
/// Not-Working: 2 changed"; changed and unchanged count the bets,
/// unchanged being those that already had that state.  Otherwise error
/// says why not. A change is one undo step.
struct RspSetBetFlags : public GameEvent
{
    bool            accepted = false;
    Craps::PlayerId playerId;
    std::string     message;
    unsigned        changed   = 0;
    unsigned        unchanged = 0;
    Gen::ErrorPass  error;

    RspSetBetFlags()
        : GameEvent{EventSource::Controller, EventType::RspSetBetFlags}
    {}
};

//----------------------------------------------------------------

/// Roll dice
struct ReqRollDice : public GameEvent
{
    ReqRollDice()
        : GameEvent{EventSource::View, EventType::ReqRollDice}
    {}
};

//----------------------------------------------------------------

/// @brief The View is at rest (animation has finished)
///
/// The View shows the table at rest: the dice have landed and the results
/// are on the screen, or the game has just started. A buddy shooter's
/// countdown starts here.
struct ReqReadyForRoll : public GameEvent
{
    ReqReadyForRoll()
        : GameEvent{EventSource::View, EventType::ReqReadyForRoll}
    {}
};

//----------------------------------------------------------------

enum class PauseKind
{
    Surface,    ///< A menu, dialog or screen other than betting is open
    User        ///< The person chose Pause on the Control menu
};

/// @brief Change Buddy roll settings
///
/// The person changed the buddy roll settings for the rest of this game.
/// No response.
struct ReqSetBuddyRollSettings : public GameEvent
{
    BuddyRollSettings settings;

    ReqSetBuddyRollSettings()
        : GameEvent{EventSource::View, EventType::ReqSetBuddyRollSettings}
    {}
};

//----------------------------------------------------------------

/// @brief Holds or releases a buddy shooter's countdown timer
///
/// The two kinds are independent: automatic rolling goes on only when
/// neither is set.
struct ReqSetPaused : public GameEvent
{
    PauseKind kind   = PauseKind::Surface;
    bool      paused = false;

    ReqSetPaused()
        : GameEvent{EventSource::View, EventType::ReqSetPaused}
    {}
};

//----------------------------------------------------------------

/// @brief The person did something at the UI
///
/// This means the person is still around.
/// For example: pressed a key. Use to reset the idle clock.
struct ReqUserActive : public GameEvent
{
    ReqUserActive()
        : GameEvent{EventSource::View, EventType::ReqUserActive}
    {}
};

//----------------------------------------------------------------

/// @brief The Buddy's roll timer expired
///
/// The countdown for a buddy's roll has run out. Sent by the timer so
/// that the roll itself is performed on the event thread.
struct ReqAutoRollDue : public GameEvent
{
    ReqAutoRollDue()
        : GameEvent{EventSource::Controller, EventType::ReqAutoRollDue}
    {}
};

//----------------------------------------------------------------

/// Terminate the program
struct ReqTerminate : public GameEvent
{
    ReqTerminate()
        : GameEvent{EventSource::View, EventType::ReqTerminate}
    {}
};

/*-----------------------------------------------------------*//**

@enum EventSource

@brief The source of an Event

The source aligns with the Model/View/Controller (MVC) design
where:

@li Model = the event came from the Craps Engine (lib-craps)
@li View = the event came from the CUI (lib-cui) or GUI (lib-gui)
@li Controller = the event came from the Controlloer (lib-controller)
*/

/*-----------------------------------------------------------*//**

@enum EventType

@brief The name of the Event

A unique name that describes the purpose of the Event.

*/

/*-----------------------------------------------------------*//**

@typedef EventId

@brief A unique ID

Every event gets a unique value for unique ID.

*/

/*-----------------------------------------------------------*//**

@typedef CorrelationId

@brief An ID to match Response Events to Request Events

Every event carries a correlationId allowing users to match up Requests
with Responses.  By default, and for convenience, a correlationId is set
to the uniqueId. In the case of Response Events, the caller is
responsible for overwriting the correlationId with the source event's
correlationId.

*/

} // namespace Ctrl

//----------------------------------------------------------------

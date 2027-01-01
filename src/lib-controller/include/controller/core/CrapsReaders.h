//----------------------------------------------------------------
//
// File: CrapsReaders.h
//
// The UI uses this API to interact with the game.
// It retries read-only information directly from the model 
// without enqueueing GameEvents.
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/AnimationSpeed.h>
#include <controller/automation/AutoRollClock.h>
#include <controller/automation/AutoOdds.h>
#include <controller/core/BetFlags.h>
#include <controller/configuration/BuddyFollow.h>
#include <controller/configuration/RollHistoryFormat.h>
#include <controller/core/MoneyRecorder.h>
#include <controller/core/PlayerManager.h>
#include <controller/core/PlayerManifest.h>
#include <controller/core/TableManifest.h>
#include <controller/core/StatsSnapshot.h>
#include <controller/automation/BetSpec.h>
#include <controller/automation/LastFill.h>
#include <craps/EnumBetName.h>
#include <craps/PointRecorder.h>
#include <craps/ProgressiveBets.h>
#include <craps/RollRecorder.h>
#include <craps/CrapsTypes.h>
#include <craps/TableRules.h>
#include <craps/SessionHistory.h>
#include <gen/ErrorPass.h>
#include <gen/MoneyUtils.h>
#include <gen/ReturnCode.h>
#include <deque>

namespace Craps {
    class BankStats;       // fwd
    class Dice;            // fwd
    class LastRollStats;   // fwd
    class PlayerStats;     // fwd
    class TableStats;      // fwd
}

namespace Ctrl {

class CrapsReaders
{
public:
    CrapsReaders() = delete;  // Pure static class, no instantiation

    // The active table's recent rolls and point cycles. Each table keeps
    // its own. A viewer still showing an earlier roll (the dice are in the
    // air) passes the number of the last roll it has shown, and gets only
    // what was known by then. Newest first.
    static std::deque<Craps::RollRecord>  readRollRecords (unsigned upToRoll);
    static std::deque<Craps::PointRecord> readPointRecords(unsigned upToRoll);
    /// Number of the newest roll on the active table, 0 if none
    static unsigned readNewestRoll();

    // Progressive bets
    struct ProgressiveBetInfo
    {
        unsigned                id        = 0;
        Craps::ProgressiveKind  kind      = Craps::ProgressiveKind::Invalid;
        unsigned                number    = 0;
        Gen::Money              wager     = 0;
        unsigned                count     = 0;      ///< Hits or clicks so far
        std::vector<unsigned>   hits;               ///< The numbers that counted, in order
        bool                    removable = false;  ///< Allowed now
        bool                    paying    = false;  ///< Has reached a tier
        unsigned                centiNow  = 0;      ///< Hundredths paid now
        bool                    hasNext   = false;  ///< A higher tier exists
        unsigned                nextCount = 0;
        unsigned                nextCenti = 0;
        bool                    royalAlive = false; ///< Royal still possible
        unsigned                royalCenti = 0;     ///< 0 if the bet has none
    };
    /// The player's progressive bets, oldest first
    static Gen::ReturnCode readProgressiveBets(
        const Craps::PlayerId& playerId,
        std::vector<ProgressiveBetInfo>& bets,
        Gen::ErrorPass& ep);
    /// The point on the active table, 0 on a come-out roll
    static unsigned readProgressivePoint();
    /// Where the wager prompt starts: the bet's own wager if it can still be
    /// changed, else the last fill, else 0
    static Gen::Money readProgressivePrefill(
        const Craps::PlayerId& playerId,
        Craps::ProgressiveKind kind,
        unsigned number);
    /// Why the bet cannot be placed now, or empty if it can. The wager is
    /// not checked, because it is not known yet.
    static std::string readProgressiveCheck(
        const Craps::PlayerId& playerId,
        Craps::ProgressiveKind kind,
        unsigned number);

    // Player related
    static Gen::ReturnCode readPlayerHaveBet(
        const Craps::PlayerId& playerId,
        const Craps::BetId& betId,
        bool& haveBet,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerGetBets(
        const Craps::PlayerId& playerId,
        Craps::BetIds& betIds,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerGetOddsBets(
        const Craps::PlayerId& playerId,
        Craps::BetIds& betIds,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerHaveAnyOddsCapableBet(
        const Craps::PlayerId& playerId,
        bool& haveOddsBets,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerName(
        const Craps::PlayerId& playerId,
        std::string& playerName,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerAmountOnTable(
        const Craps::PlayerId& playerId,
        Gen::Money& amount,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerNumBetsOnTable(
        const Craps::PlayerId& playerId,
        unsigned& numBets,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerBalance(
        const Craps::PlayerId& playerId,
        Gen::Money& balance,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerSessionNet(
        const Craps::PlayerId& playerId,
        int& netBalance,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerLastRollStats(
        const Craps::PlayerId& playerId,
        Craps::LastRollStats& lastRollStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerCurrentStats(
        const Craps::PlayerId& playerId,
        Craps::PlayerStats& playerCurrentStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerAlltimeStats(
        const Craps::PlayerId& playerId,
        Craps::PlayerStats& playerAlltimeStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerCurrentStatsBank(
        const Craps::PlayerId& playerId,
        Craps::BankStats& playerCurrentStatsBank,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerSessionHistory(
        const Craps::PlayerId& playerId,
        Craps::SessionHistory::Sessions& playerSessionHistory,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readPlayerStatsSnapshot(
        const Craps::PlayerId& playerId,
        PlayerStatsSnapshot& snapshot,
        Gen::ErrorPass& ep);
    static const PlayerManifest::PlayerList& readPlayerList();
    static std::vector<PlayerManager::PlayerInfo> readPlayerRoster();
    
    // Bet related
    static Gen::ReturnCode readBetIsAllowed(
        const BetName& betName,
        bool& isBetAllowed,
        std::string& str);
    static Gen::ReturnCode readBetIsRemovable(
        const Craps::BetId& betid,
        bool& isRemovable,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetPivot(
        const Craps::BetId& betId,
        unsigned& pivot,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetPlayerId(
        const Craps::BetId& betId,
        Craps::PlayerId& playerId,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetName(
        const Craps::BetId& betId,
        BetName& betName,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetContractAmount(
        const Craps::BetId& betId,
        Gen::Money& contractAmount,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetOddsAmount(
        const Craps::BetId& betId,
        Gen::Money& oddsAmount,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetAmountLimits(
        const Craps::PlayerId& playerId,
        BetName betName,
        unsigned pivot,
        bool oddsBet,
        Gen::Money contractAmount,
        Craps::BetAmountLimits& limits,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetOffComeOutRoll(
        const Craps::BetId& betId,
        bool& offComeOutRoll,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetHardwayWorking(
        const Craps::BetId& betId,
        bool& hardwayWorking,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetDistance(
        const Craps::BetId& betId,
        unsigned& distance,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetWhenCreated(
        const Craps::BetId& betId,
        Gen::Timepoint& whenCreated,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readBetWhenDecided(
        const Craps::BetId& betId,
        Gen::Timepoint& whenDecided,
        Gen::ErrorPass& ep);
    
    // Table related
    static std::string readTableName();
    static BuddyFollow readBuddyFollow();

    struct TableMinMaxRules
    {
        unsigned minLineBet = 0;
        unsigned maxLineBet = 0;
        unsigned maxOdds    = 0;
    };
    
    static TableMinMaxRules readTableMinMaxRules();
    static Craps::TableRules readTableRules();
    static Gen::Money readHouseBalance();
    static Gen::ReturnCode readTableNumPlayers(
        const Craps::TableId& tableId,
        unsigned& numPlayers,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTablePoint(
        const Craps::TableId& tableId,
        unsigned& point,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableCurrentRoll(
        const Craps::TableId& tableId,
        Craps::Dice& dice,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableNumRolls(
        const Craps::TableId& tableId,
        unsigned& numRolls,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableAmountOnTable(
        const Craps::TableId& tableId,
        Gen::Money& amount,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableNumBetsOnTable(
        const Craps::TableId& tableId,
        unsigned& numBets,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTablePlayers(
        const Craps::TableId& tableId,
        Craps::PlayerIds& playerIds,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableCurrentShooter(
        const Craps::TableId& tableId,
        Craps::PlayerId& playerId,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableRecentRolls(
        const Craps::TableId& tableId,
        Craps::RecentRolls& recentRolls,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode  readTableCurrentStats(
        const Craps::TableId& tableId,
        Craps::TableStats& currentTableStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode  readTableAlltimeStats(
        const Craps::TableId& tableId,
        Craps::TableStats& alltimeTableStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode  readTableCurrentStatsBank(
        const Craps::TableId& tableId,
        Craps::BankStats& currentStatsBank,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode  readTableAlltimeStatsBank(
        const Craps::TableId& tableId,
        Craps::BankStats& alltimeStatsBank,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableLastRollStats(
        const Craps::TableId& tableId,
        Craps::LastRollStats& lastRollStats,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableStatsSnapshot(
        const Craps::TableId& tableId,
        TableStatsSnapshot& snapshot,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode  readTableSessionHistory(
        const Craps::TableId& tableId,
        Craps::SessionHistory::Sessions& tableSessionHistory,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableIsComeOutRoll(
        const Craps::TableId& tableId,
        bool& isComeOutRoll,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableIsBettingOpen(
        const Craps::TableId& tableId,
        bool& isBettingOpen,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableHaveBet(
        const Craps::TableId& tableId,
        const Craps::BetId& betId,
        bool& haveBet,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode readTableHavePlayer(
        const Craps::TableId& tableId,
        const Craps::PlayerId& playerId,
        bool& havePlayer,
        Gen::ErrorPass& ep);
    static const TableManifest::TableList& readTableList();

    // Program control
    static Gen::ReturnCode getActiveCrapsTable(
        Craps::TableId& tableId,
        Gen::ErrorPass& ep);
    static Gen::ReturnCode getUserPlayer(
        Craps::PlayerId& playerId,
        Gen::ErrorPass& ep);
    static std::string getUserPlayerName();
    static const Craps::PlayerId& getUserPlayerId();

    // Settings
    static AnimationSpeed readAnimationSpeed();
    static BuddyRollSettings readBuddyRollSettings();
    static RollHistoryFormat readRollHistoryFormat();

    // What everybody had won or lost after each roll. For the event thread.
    static const MoneyTrail& readMoneyTrail();
    
    // QuickBets of the user player, in order. A copy.
    static std::vector<BetPlan> readQuickBets();

    // AutoOdds settings of the user player. A copy.
    static AutoOdds readAutoOdds();

    // The user player's bets that can take a flag now, in table order,
    // with the words the menus show. Empty if there are none.
    struct FlagBet
    {
        Craps::BetId         betId = 0;
        BetFlags::Category   category = BetFlags::Category::None;
        std::string          label;      // "Pass Line 6 odds $30"
        std::string          flags;      // "Working, Not-Working Next Roll"
    };
    static std::vector<FlagBet> readFlagBets();

    // How a bet is to be drawn: can it take a flag at all, will it be
    // live on the next roll, and does it have any flag or override set.
    // Returns false if the bet is not on the table.
    struct FlagLook
    {
        bool flaggable    = false;
        bool liveNextRoll = true;
        bool nonDefault   = false;
    };
    static bool readBetFlagLook(const Craps::BetId& betId, FlagLook& look);

    // Last Fill
    static Gen::ReturnCode getLastFill(
        LastFill::LastFillEntry& entry,
        Gen::ErrorPass& ep);


private:
    // Private helpers
    static std::string diagPrefix(
        const std::string& funcName,
        const std::string& unableToWhat);
};

/*-----------------------------------------------------------*//**

@class CrapsReaders

@brief Retrieves read-only information directly from the model

A collection of functions that retrieves information from the model
directly, without incurring the overhead of Req/Rsp events.  These are
read-only retrievals that do not change the game state.

Used mainly by the CUI and GUI to populate dynamic menus as needed.

*/    

} // namespace Ctrl

//----------------------------------------------------------------

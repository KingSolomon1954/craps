//----------------------------------------------------------------
//
// File: TableStats.h
//
//----------------------------------------------------------------

#pragma once

#include <string>
#include <craps/BetStats.h>
#include <craps/CrapsBet.h>
#include <craps/Dice.h>
#include <craps/RollStats.h>
#include <craps/SessionHistory.h>
#include <gen/MoneyUtils.h>
#include <yaml-cpp/yaml.h>

namespace Craps {

class TableStats
{
public:
    /// @name Lifecycle
    /// @{
    TableStats() = default;
    /// @}

    /// @name Modifiers
    /// @{
    void recordWin     (const CrapsBet& bet, Gen::Money amtWin, unsigned roll = 0);
    void recordLose    (const CrapsBet& bet, Gen::Money amtLose, unsigned roll = 0);
    void recordWin     (const DecisionRecord& dr);
    void recordLose    (const DecisionRecord& dr);
    void recordProgressive(bool win, const std::string& key,
                           Gen::Money wager, Gen::Money amount);
    void recordKeep    (const CrapsBet& bet);
    void recordDiceRoll(unsigned point, const Dice& curRoll);
    void merge         (const TableStats& session);
    void reset();
    /// @}

    /// @name Observers
    /// @{
    bool operator==(const TableStats&) const = default;  // Only generates ==
    /// @}

    // YAML operations
    void toYAML(YAML::Node& node) const;
    void fromYAML(const YAML::Node& node);

    // These are saved and read from YAML file.
    BetStats       betStats;
    RollStats      rollStats;
    SessionHistory sessionHistory;

private:
    void countDiceNumbers     (unsigned roll);
    void countDroughts        (unsigned roll);
    void bumpPassWin          ();
    void bumpPassLose         ();
    void countRepeaters       (unsigned point, unsigned roll);
    void countPointNumbers    (unsigned point, unsigned roll);
    void countAllPoints       (unsigned roll);
    void countComeOutRolls    (unsigned point);
    void countPointRolls      (unsigned point, unsigned roll);
    void countShooterRolls    (unsigned point, unsigned roll);
    void countFieldBetWins    (unsigned roll);
    void countFieldBetLose    (unsigned roll);
    void countOneRollBets     (unsigned roll);
    void countHardwayWins     (unsigned point, unsigned d1, unsigned d2);
    void countHardwayLose     (unsigned point, unsigned d1, unsigned d2);
    void countPassLinePntWins (unsigned roll);
    void countPassLinePntLose (unsigned roll);
    void countDontPassPntWins (unsigned roll);
    void countDontPassPntLose (unsigned roll);
    void countComePntWins     (unsigned point, unsigned roll);
    void countComePntLose     (unsigned point, unsigned roll);
    void countDontComePntWins (unsigned point, unsigned roll);
    void countDontComePntLose (unsigned point, unsigned roll);
    void disarmSomeCounts     (unsigned point, unsigned roll);
    void bumpHardwayWins      (unsigned roll);
    void bumpHardwayLose      (unsigned roll);
    void bumpRecentRolls      (const Dice& dice);
    
    void update2 (unsigned point);
    void update3 (unsigned point);
    void update7 (unsigned point);
    void update11(unsigned point);
    void update12(unsigned point);
    void updatePointRoll(unsigned point, unsigned roll);
};

/*-----------------------------------------------------------*//**

@class TableStats

@brief Track statistics about rolls and dice

*/

} // namespace Craps

//----------------------------------------------------------------

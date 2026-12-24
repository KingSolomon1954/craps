//----------------------------------------------------------------
//
// File: RollStats.h
//
//----------------------------------------------------------------

#pragma once

#include <array>
#include <map>
#include <craps/EnumBetName.h>
#include <craps/Repeaters.h>
#include <yaml-cpp/yaml.h>

namespace Craps {

/// A struct to hold stats on bets
struct Counter
{
    unsigned count_     = 0;
    unsigned curRepeats = 0;
    unsigned maxRepeats = 0;
    unsigned pivot      = 0;
    bool armed          = false;

    unsigned count()   const;
    unsigned repeats() const;

    /// Length of the run in progress: events in a row since the last
    /// disarm(). 0 when not armed. Not saved.
    unsigned run()     const;

    /// Length of the longest run ever seen, including merged sessions.
    /// repeats() is one less, since a run's first event is not a repeat.
    unsigned longest() const;
    void bump();
    void disarm();
    void reset();
    void merge(const Counter& session);
    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);
    bool operator==(const Counter&) const = default;  // Only generates ==
};

/// A struct to hold stats on point bets
struct PointCounts
{
    Counter wins;
    Counter lose;
    void reset();
    void merge(const PointCounts& session);
    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);
    bool operator==(const PointCounts&) const = default;  // Only generates ==
};

//----------------------------------------------------------------

/// Number of times a bet type would have won/lost given the rolls seen
struct WinLossCounts
{
    unsigned wins   = 0;
    unsigned losses = 0;
};

/// Simulated hardway losses split by cause
struct HardwayLossCounts
{
    unsigned easy  = 0;   // Number rolled the easy way
    unsigned seven = 0;   // Seven rolled
};

//----------------------------------------------------------------

/// Collection of statistics on every roll
class RollStats
{
public:
    std::array<Counter,     13> numberCounts   {};  // Index 2-12 used
    std::array<Counter,     11> anyEstPntCnts  {};  // Index 4,5,6,8,9,10 used
    std::array<PointCounts, 11> passPntCnts    {};  // Index 4,5,6,8,9,10 used
    std::array<PointCounts, 11> comePntCnts    {};  // Index 4,5,6,8,9,10 used
    std::array<PointCounts, 11> dontPassPntCnts{};  // Index 4,5,6,8,9,10 used
    std::array<PointCounts, 11> dontComePntCnts{};  // Index 4,5,6,8,9,10 used
    std::array<PointCounts, 11> hardwayCounts  {};  // Index 4,6,8,10 used
    std::array<Counter,     11> hardwayEasy    {};  // Index 4,6,8,10 used
    std::array<Counter,     11> hardwaySeven   {};  // Index 4,6,8,10 used
    std::array<Counter,     13> pointNumberCounts {};  // Rolls made while a
                                                       // point was on, 2-12

    unsigned numRolls             = 0;
    unsigned numPointsEstablished = 0;
    Counter comeOutRolls;
    Counter pointRolls;
    Counter passWinsComeOut;
    Counter passLoseComeOut;
    Counter comeWinsComeOut;
    Counter comeLoseComeOut;
    Counter dontPassWinsComeOut;
    Counter dontPassLoseComeOut;
    Counter dontComeWinsComeOut;
    Counter dontComeLoseComeOut;
    Counter fieldBetWins;
    Counter fieldBetLose;
    Counter sevenOuts;
    Counter shooterCounts;
    Counter twosOnComeOutRoll;
    Counter threesOnComeOutRoll;
    Counter sevensOnComeOutRoll;
    Counter elevensOnComeOutRoll;
    Counter twelvesOnComeOutRoll;
    Counter crapsOnComeOutRoll;

    // "Longest" streaks. Each Counter's longest() is the record and its
    // run() is the streak in progress. See also numberCounts, shooterCounts,
    // hardwayCounts, pointRolls, comeOutRolls and the field counts.
    std::array<Counter, 13> droughts {};   // Rolls in a row without number
                                           // 2-12. droughts[7] is the
                                           // longest stretch with no 7.
    Counter passLineWins;                  // Pass line decisions won in a row
    Counter passLineLose;                  // Pass line decisions lost in a row
    Counter pointsMadeInHand;              // Points made by one shooter

    // One roll bets: what each would have done on every roll, with the
    // runs of wins and of losses in a row. The Field has its own pair
    // above. C & E and Horn win on the same rolls and share bookEndsBet.
    // Saved in a file as optional keys, so older files still load.
    PointCounts anyCrapsBet;
    PointCounts anySevenBet;
    PointCounts any711Bet;
    PointCounts bookEndsBet;
    PointCounts worldBet;

    // Number of hits of a number before a 7, see Repeaters.
    Repeaters pointRepeaters{NonSevenNums};  // Any 7 ends a run
    Repeaters placeRepeaters{PointNums};     // Point-phase hits, seven-out ends

    WinLossCounts simulatedCounts(BetName name, unsigned pivot = 0) const;
    HardwayLossCounts simulatedHardwayLosses(unsigned pivot) const;
    void reset();
    void merge(const RollStats& session);
    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);
    bool operator==(const RollStats&) const = default;  // Only generates ==

private:    
    void numberCountsToYAML(YAML::Node& node) const;
    void pointCountsToYAML (YAML::Node& node) const;
    void singleCountsToYAML(YAML::Node& node) const;
    void numberCountsFromYAML(const YAML::Node& node);
    void pointCountsFromYAML (const YAML::Node& node);
    void singleCountsFromYAML(const YAML::Node& node);
};
    
} // namespace Craps

//----------------------------------------------------------------

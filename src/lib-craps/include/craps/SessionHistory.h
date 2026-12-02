//----------------------------------------------------------------
//
// File: SessionHistory.h
//
//----------------------------------------------------------------

#pragma once

#include <string>
#include <vector>
#include <yaml-cpp/yaml.h>
#include <gen/MoneyUtils.h>
#include <gen/Timepoint.h>

namespace Craps {

class SessionHistory
{
public:
    struct Summary
    {
        unsigned                 numPlayers  = 0;
        unsigned                 numBets     = 0;
        Gen::Money               amtIntake = 0;
        Gen::Money               amtPayout = 0;
        Gen::Timepoint           date; 
        Gen::Timepoint::Duration duration;
        
        YAML::Node toYAML() const;
        void fromYAML(const YAML::Node& node);
        bool operator==(const Summary&) const = default;  // Only generates ==
    };

    // Oldest summary in first position. Most recent summary in last.
    using Sessions = std::vector<Summary>;

    /// The best or worst session so far by net: payout less intake. What
    /// a player or a table kept is the reverse, intake less payout, so the
    /// best session has the least of this. Kept for every session ever
    /// played, not only the ones still in the list.
    struct NetSession
    {
        bool           valid = false;   ///< False until a session is recorded
        long long      net   = 0;
        Gen::Timepoint date;
        bool operator==(const NetSession&) const = default;
    };

    // Getters
    unsigned                 getNumSessionsAlltime()    const;
    Gen::Timepoint           getFirstSessionDate()      const;
    Gen::Timepoint::Duration getLongestSessionAlltime() const;
    Gen::Timepoint           getCurSessionStartTime()   const;
    const Sessions&          getSessions()              const;
    const NetSession&        getBestNetSession()        const;   ///< Most payout over intake, the least kept
    const NetSession&        getWorstNetSession()       const;   ///< Least payout over intake, the most kept
    size_t                   getSessionCount()          const;
    size_t                   getMaxSessions()           const;

    void setMaxSessions(size_t maxSessions);
    void beginNextSession();
    void addSessionSummary(
        unsigned numPlayers,
        unsigned numBets,
        Gen::Money amtDeposited,
        Gen::Money amtWithdrawn);
    
    // YAML operations
    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);
    bool operator==(const SessionHistory&) const = default;  // Only generates ==
    
private:
    unsigned numSessionsAlltime_ = 0;
    Gen::Timepoint curSessionStartTime_;
    Gen::Timepoint firstSessionDate_;
    Gen::Timepoint::Duration longestSessionAlltime_ = std::chrono::seconds::zero();
    Sessions sessions_;
    NetSession bestNet_;
    NetSession worstNet_;
    size_t maxSessions_ = 50;
    
    void trimToMaxSessions();
    void noteNet(const Summary& sum);
};

/*-----------------------------------------------------------*//**

@class SessionHistory

@brief Capture session summaries in a history file

Goal is to make possible a user display similar to this:

@code
Las Vegas Table Session History   or Lefty the Gambler Session History
-------------------------------      ---------------------------------

Date                Duration    Bets   Intake   Payout  Balance Players
-----------------   ----------- ------ -------- ------- ------- -------
2025-07-12T09:29:56 0d 01:33:08 112    246222   334577  +88355  6
2025-05-12T08:05:44 0d 00:22:11 24     1009     950     +59     6
@endcode

Responsibilities:

@li Write current session summary YAML nodes
@li Read SessionHistory from YAML nodes
@li Make available a vector of session summaries

*/

} // namespace Craps

//----------------------------------------------------------------

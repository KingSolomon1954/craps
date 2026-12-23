//----------------------------------------------------------------
//
// File: GameNarrator.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameEvents.h>
#include <controller/core/GameMessage.h>
#include <craps/LastRollStats.h>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Cui {

/// @brief What the narrator needs to know about the people at the table
//
/// Separate so tests can supply their own.
class NarratorRoster
{
public:
    virtual ~NarratorRoster() = default;
    virtual std::string name(const Craps::PlayerId& id) const = 0;
    virtual bool        isBuddy(const Craps::PlayerId& id) const = 0;
    virtual std::size_t buddiesAtTable() const = 0;
    virtual std::string tableName() const = 0;
    /// The user's player name. Empty if unknown.
    virtual std::string userName() const { return {}; }
    /// Who is at the table now, in table order.
    virtual std::vector<std::pair<Craps::PlayerId, std::string>>
        playersAtTable() const { return {}; }
};

/*-----------------------------------------------------------*//**

@class GameNarrator

@brief Turns game events into Message Area messages

@li One method per event the Message Area reports. WorkOrderDispatcher
    calls them on the CUI thread, as the events are released.
@li Everything that results from a roll is held until betting opens
    again and then reported in a fixed order: table state (point, seven
    out), bets the table took, one result line per player, the new
    shooter, and any records broken. The Model's events arrive in a
    different order.
@li On a seven-out the bets the table took are not listed one by one.
    Each player's result line carries a count, such as 1W,1L.
@li A bet the player removes is reported as taken down. A bet the table
    removes is reported as gone.
@li Buddies' bets are reported one by one while there are at most
    MaxBuddiesListed buddies at the table. With more, they are counted
    and reported as one line when betting closes.
@li Knows nothing of ncurses. The messages go to a sink, which is the
    Message Area in the game and a list in tests.
*/
class GameNarrator
{
public:
    using Sink = std::function<void(const Ctrl::GameMessage&)>;

    /// Up to this many buddies, each bet gets its own line.
    static constexpr std::size_t MaxBuddiesListed = 2;

    /// The game's narrator: real roster, posts to WindowMessageArea.
    static GameNarrator& instance();

    GameNarrator(const NarratorRoster& roster, Sink sink)
        : roster_(roster), sink_(std::move(sink)) {}

    /// @name Event reports
    /// @{
    void onBetMade       (const Ctrl::UslBetMade& ev);
    void onBetChanged    (const Ctrl::UslBetChanged& ev);
    void onBetRemoved    (const Ctrl::UslBetRemoved& ev);
    void onBetResolved   (const Ctrl::UslBetResolved& ev);
    void onPlayerLastRollStats(const Craps::PlayerId& id,
                               const Craps::LastRollStats& stats);
    void onRecordBroken  (const Ctrl::UslRecordBroken& ev);
    void onBettingClosed();
    void onBettingOpened();
    void onPointEstablished(unsigned point);
    void onSevenOut();
    void onPassLineWinner();
    void onNewShooter    (const Craps::PlayerId& id);
    void onPlayerJoined  (const Craps::PlayerId& id);
    void onPlayerLeft    (const Craps::PlayerId& id);
    void onTableSwitched ();
    void onUserPlayerSwitched(const Craps::PlayerId& toId);
    void onAutoOddsApplied(const Ctrl::UslAutoOddsApplied& ev);
    void onGameMessage   (const Ctrl::GameMessage& m);  ///< From the Model

    /// Program startup, in order: welcome (@p appInfo is
    /// BuildInfo::shortInfo()), a reminder to rename an "unnamed"
    /// player, and who is at the table.
    void onStartup(const std::string& appInfo);
    /// @}

private:
    struct Result
    {
        Craps::PlayerId id;
        Gen::Money won = 0, lost = 0, returned = 0, commission = 0;
        unsigned   betsWon = 0, betsLost = 0;
    };
    struct GoneBet
    {
        Craps::PlayerId id;
        Craps::BetId    betId;
        BetName         betName;
        unsigned        pivot;
    };
    struct MovedBet                 // A Come bet that went to its number
    {
        Craps::PlayerId id;
        BetName         betName;
        unsigned        pivot;
    };
    enum class Outcome { Won, Lost };
    struct BuddyTally
    {
        std::string name;
        unsigned    bets = 0;
    };

    static std::string betLabel(BetName b, unsigned pivot);
    bool tallyThisBuddy(const Craps::PlayerId& id);
    void post(const Ctrl::GameMessage& m) { sink_(m); }
    void flushRoll();
    Result& resultFor(const Craps::PlayerId& id);

    const NarratorRoster& roster_;
    Sink                  sink_;
    bool                  inRoll_    = false;      // betting closed
    bool                  sevenOut_  = false;
    std::vector<Result>   results_;                // in order first seen
    std::vector<GoneBet>  gone_;                   // taken by the table
    std::vector<MovedBet> moved_;                  // Come bets that traveled
    std::map<Craps::BetId, unsigned> pivots_;      // last pivot seen per bet
    std::map<Craps::BetId, Outcome>  outcomes_;    // this roll's decisions
    std::vector<Ctrl::GameMessage> tableLines_;    // point, seven out, ...
    std::vector<Ctrl::GameMessage> progressiveLines_;  // progressive results
    std::vector<Ctrl::GameMessage> shooterLines_;
    std::vector<Ctrl::GameMessage> recordLines_;   // streaks and records
    std::map<Craps::BetId, Gen::Money> odds_;      // last odds seen per bet
    std::vector<std::pair<Craps::PlayerId, BuddyTally>> tally_;
};

} // namespace Cui

//----------------------------------------------------------------

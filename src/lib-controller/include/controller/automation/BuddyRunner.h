//----------------------------------------------------------------
//
// File: BuddyRunner.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoOdds.h>
#include <controller/automation/BuddyBrain.h>
#include <controller/automation/BuddyRng.h>
#include <craps/CrapsTypes.h>
#include <map>
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace Craps {
    class Player;   // fwd
}

namespace Ctrl {

struct UslBetResolved;   // fwd

/// The bets of a player that AutoOdds may put odds on, with the table's
/// odds limits looked up. Needs the table and so cannot be unit tested.
std::vector<AutoOdds::Candidate> oddsCandidates(const Craps::Player& player);

class BuddyRunner
{
public:
    explicit BuddyRunner(std::uint64_t seed = std::random_device{}());

    /// Lets every buddy at the table bet by its strategy. Called when
    /// betting opens, after the user's AutoOdds. Does nothing for a buddy
    /// whose strategy is not playing.
    void onBettingOpened();

    /// Called just before the dice are rolled. Buddies that have not had
    /// their turn to bet in this betting round, e.g. at the start of the
    /// game or after joining, bet now.
    void beforeRoll();

    /// @name Events that feed the sit outs
    /// Called for events from the table, on the event thread, in the
    /// order they happened. A sit out starts at the next betting opened.
    /// @{
    void onBetResolved(const Ctrl::UslBetResolved& ev);
    void onPointCycleEnded();       ///< A seven out or a pass line winner
    void onTableSwitched();         ///< Forgets what the buddies remembered
    /// @}

private:
    void runAll();
    void runBuddy(Craps::Player& buddy);
    void say(const Craps::Player& buddy, const std::string& text) const;

    BuddyRng                   rng_;
    std::set<Craps::PlayerId>  stopped_;    ///< Said so, so say it once
    std::set<Craps::PlayerId>  done_;       ///< Had their turn this round
    std::map<Craps::PlayerId, BuddyState> states_;  ///< Not saved
    unsigned                   cyclesEnded_ = 0;    ///< Since the table began
};

/*-----------------------------------------------------------*//**

@class BuddyRunner

@brief Applies buddy strategies to the live game

The thin part of buddy automation. It collects what the game looks
like into a BuddyContext, asks decide() what to do, and does it through
BetExecutor like any other automatic bet, so the usual bet events tell
the View and the Message area. Buddy bets are not LastFill entries.
Seats are served in table order, one buddy at a time, on the event
thread. What a buddy decided but could not place, e.g. for lack of funds,
goes to the log. A buddy that hits its stop-win or stop-loss says so once
and sits out until its session net is back inside the limits.

What a buddy remembers for its 'cycle' rules and its sitOut is kept here,
per player, and is forgotten on a table switch. It is not saved.

*/

} // namespace Ctrl

//----------------------------------------------------------------

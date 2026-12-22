//----------------------------------------------------------------
//
// File: BuddyBrain.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoOdds.h>
#include <controller/automation/BetSpec.h>
#include <controller/automation/BuddyRng.h>
#include <controller/automation/Strategy.h>
#include <craps/TableRules.h>
#include <functional>
#include <string>
#include <vector>

namespace Ctrl {

/// Everything the brain may know, copied from the game by the caller.
struct BuddyContext
{
    Trigger    event       = Trigger::EveryRoll;   ///< What just happened
    unsigned   point       = 0;                    ///< 0 on the come out
    unsigned   rollCount   = 0;
    bool       isShooter   = false;                ///< The buddy is shooting
    Gen::Money balance     = 0;
    long       sessionNet  = 0;                    ///< Won minus lost this session
    unsigned   betsOnTable = 0;

    /// Bets that AutoOdds may put odds on
    std::vector<AutoOdds::Candidate> candidates;

    /// The table's limits for a bet. Needed to turn units into dollars.
    std::function<Craps::BetAmountLimits(BetName, unsigned pivot, bool isOdds)> limitsFor;

    /// The wager limits of a progressive bet (kind, number or 0)
    std::function<Craps::BetAmountLimits(Craps::ProgressiveKind, unsigned number)>
        progressiveLimitsFor;
};

/// What the brain decided
struct BuddyDecision
{
    std::vector<BetSpec>     specs;          ///< Bets to place, in order
    bool                     takeDown = false;   ///< Take the buddy's bets down
    bool                     stopBetting = false;///< Limit reached
    std::vector<std::string> notes;          ///< Sentences for the narrator

    bool nothing() const { return specs.empty() && !takeDown && !stopBetting; }
};

/// Decides what a buddy does. A pure function: nothing is read from or
/// written to the game. Only odds (the AutoOdds handled list) and the
/// random numbers change.
BuddyDecision decide(const Strategy& strategy, AutoOdds& autoOdds,
                     const BuddyContext& ctx, BuddyRng& rng);

/// Turns a plan bet into dollars with the table's limits. Units are
/// multiples of the minimum, rounded down to the increment and held to
/// the maximum. An amount below the minimum is not raised: returns 0.
Gen::Money resolveAmount(const UnitBet& bet, const Craps::BetAmountLimits& limits);

/*-----------------------------------------------------------*//**

@file BuddyBrain.h

@brief The buddy's betting decisions

decide() goes through the strategy's rules in order. A rule applies when
its trigger matches the event (EveryRoll matches every event) and its
conditions hold; a chance is rolled last so that rules that do not apply
use no random numbers. All applying rules contribute, and a later bet on
the same spot replaces an earlier one. If a stop-win or stop-loss limit
is reached nothing is bet and stopBetting is set.

*/

} // namespace Ctrl

//----------------------------------------------------------------

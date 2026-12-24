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
    /// Point cycles the table has finished, counted from some fixed start.
    /// Only the difference matters: it times a sit out.
    unsigned   cyclesEnded = 0;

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
    /// Sentences for the Message Area every time, e.g. a sit out starting
    std::vector<std::string> announce;

    bool nothing() const { return specs.empty() && !takeDown && !stopBetting; }
};

/// What a buddy remembers from one decision to the next. Runtime only,
/// never saved. The brain changes it as it decides; noteBetResult() feeds it.
struct BuddyState
{
    std::vector<unsigned> ruleTurns;   ///< Per rule: times considered, for 'cycle'
    unsigned lossRun    = 0;           ///< Losses in a row of the sitOut bet
    bool     sittingOut = false;
    unsigned sitUntil   = 0;           ///< Sitting out until cyclesEnded gets here
};

/// Decides what a buddy does. A pure function: nothing is read from or
/// written to the game. Only odds (the AutoOdds handled list), the state
/// and the random numbers change.
BuddyDecision decide(const Strategy& strategy, AutoOdds& autoOdds,
                     const BuddyContext& ctx, BuddyRng& rng, BuddyState& state);

/// The same, for a buddy that has no memory (rules with a 'cycle' then
/// always bet, and a sit out never starts).
BuddyDecision decide(const Strategy& strategy, AutoOdds& autoOdds,
                     const BuddyContext& ctx, BuddyRng& rng);

/// A bet of the buddy's has been resolved. Counts the losses in a row
/// that start a sit out. Ignored if the strategy has no sitOut or the
/// bet is not the one it watches.
void noteBetResult(const Strategy& strategy, BuddyState& state,
                   BetName bet, bool won);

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

A rule with a cycle is considered only on its bet turns, counted from the
times its trigger and conditions held. After that comes the chance.

A strategy's sitOut ends the buddy's betting once its watched bet has lost
'after' times in a row, until the table has finished 'cycles' more point
cycles. Nothing is bet while sitting out, and the cycle counters wait.

*/

} // namespace Ctrl

//----------------------------------------------------------------

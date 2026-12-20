//----------------------------------------------------------------
//
// File: ProgressiveBets.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/ProgressiveBet.h>
#include <craps/ProgressiveRules.h>
#include <gen/MoneyUtils.h>
#include <string>
#include <vector>

namespace Craps {

/// One progressive bet and the wager behind it
struct ProgressiveEntry
{
    unsigned    id = 0;
    Gen::Money  wager = 0;
    ProgressiveBet bet;
};

/// What happened to one entry when it left the table
struct ProgressiveOutcome
{
    unsigned        id = 0;
    ProgressiveKind kind = ProgressiveKind::Invalid;
    unsigned        number = 0;
    Gen::Money      wager = 0;
    ProgressiveSettlement settlement;
    Gen::Money      won = 0;       ///< Profit paid by the house (Win only)
    Gen::Money      returned = 0;  ///< Money going back to the player
};

/*-----------------------------------------------------------*//**

@class ProgressiveBets

@brief One player's progressive bets

Pure bookkeeping, with no table, bank or events. Player moves the money
and CrapsTable calls roll(). One bet of each kind and number at a time.

@li place() applies the placement rules: the kind may be placed at the
    point now on, the wager is within the table's limits, and the player
    does not already have that bet.
@li roll() gives the roll, with the point before it, to every bet and
    returns the ones that ended.
@li remove() takes a bet off. It fails when the bet is locked, which
    ProgressiveBet::canRemove() decides.
@li A bet's money (wager plus winnings) is in the outcome, never kept here.

*/
class ProgressiveBets
{
public:
    struct Placed
    {
        unsigned    id = 0;
        std::string error;      ///< Empty when placed
        bool ok() const { return error.empty(); }
    };

    struct Removed
    {
        ProgressiveOutcome outcome;
        std::string        error;   ///< Empty when removed
        bool ok() const { return error.empty(); }
    };

    /// Checks everything but the player's funds. Empty if allowed.
    std::string checkPlace(ProgressiveKind kind, unsigned number,
                           Gen::Money wager, unsigned point,
                           const ProgressiveRules& rules) const;

    Placed  place(ProgressiveKind kind, unsigned number, Gen::Money wager,
                  unsigned point, const ProgressiveRules& rules);
    Removed remove(unsigned id, unsigned point, const ProgressiveRules& rules);
    std::vector<ProgressiveOutcome> roll(const ProgressiveRoll& roll,
                                         const ProgressiveRules& rules);

    /// Takes every bet off and returns the wagers. For leaving the table.
    Gen::Money clear();

    const ProgressiveEntry* find(unsigned id) const;
    const ProgressiveEntry* find(ProgressiveKind kind, unsigned number) const;
    const std::vector<ProgressiveEntry>& entries() const { return entries_; }
    unsigned   count()        const { return static_cast<unsigned>(entries_.size()); }
    Gen::Money totalWagered() const;

private:
    static ProgressiveOutcome outcomeFor(const ProgressiveEntry& e,
                                         const ProgressiveSettlement& s,
                                         const ProgressiveRules& rules);

    std::vector<ProgressiveEntry> entries_;
    unsigned nextId_ = 1;
};

} // namespace Craps

//----------------------------------------------------------------

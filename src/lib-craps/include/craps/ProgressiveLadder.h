//----------------------------------------------------------------
//
// File: ProgressiveLadder.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/ProgressiveKind.h>
#include <optional>
#include <string>
#include <vector>

namespace Craps {

/// One step of a ladder: reach @c count, be paid @c centi hundredths of the
/// wager on top of the wager (4.7 to 1 is 470).
struct ProgressiveTier
{
    unsigned count = 0;
    unsigned centi = 0;
    bool operator==(const ProgressiveTier&) const = default;
};

/*-----------------------------------------------------------*//**

@class ProgressiveLadder

@brief The tiers a progressive bet pays, lowest first

@li A bet pays exactly one tier: the highest one whose count it reached. Below
    the lowest tier it loses.
@li The last tier is the cap. A Run that reaches it is paid at once.
@li A bonus, if any, is the Royal Run or Royal Cluster payout (the Rainbow
    Ratchet's is the Jackpot). It is paid in place of the tier when it is
    earned, and is the least a bet pays once earned.
@li Payouts are whole hundredths of a wager, so settling needs no floating
    point.

*/
class ProgressiveLadder
{
public:
    ProgressiveLadder() = default;
    ProgressiveLadder(std::vector<ProgressiveTier> tiers, unsigned royalCenti = 0);

    const std::vector<ProgressiveTier>& tiers() const { return tiers_; }
    unsigned royalCenti() const { return royalCenti_; }
    bool     hasRoyal()   const { return royalCenti_ != 0; }
    bool     empty()      const { return tiers_.empty(); }

    unsigned minCount() const;   ///< Lowest tier. 0 if empty
    unsigned cap()      const;   ///< Highest tier. 0 if empty

    /// The lowest tier above count, if any. For "next tier" displays
    std::optional<ProgressiveTier> nextTier(unsigned count) const;

    /// Hundredths paid for a bet that ended with count. No value when count
    /// is below the lowest tier: the wager is lost.
    std::optional<unsigned> centiFor(unsigned count, bool royalEarned) const;

    /// Empty when the ladder can be used: tiers in ascending count, payouts
    /// not decreasing, not empty. Otherwise says what is wrong.
    std::string problems() const;

    bool operator==(const ProgressiveLadder&) const = default;

    /// The shipped ladder at a 1.5% house edge. number is the chosen number
    /// for the bets that take one, otherwise 0. Empty ladder if invalid.
    static ProgressiveLadder standard(ProgressiveKind kind, unsigned number = 0);

private:
    std::vector<ProgressiveTier> tiers_;
    unsigned royalCenti_ = 0;
};

} // namespace Craps

//----------------------------------------------------------------

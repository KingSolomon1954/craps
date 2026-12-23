//----------------------------------------------------------------
//
// File: ProgressiveBet.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/ProgressiveKind.h>
#include <craps/ProgressiveLadder.h>
#include <cstdint>
#include <optional>
#include <vector>

namespace Craps {

/// One roll of the dice, as a progressive bet needs to see it.
struct ProgressiveRoll
{
    unsigned total = 0;     ///< 2 to 12
    bool     hard  = false; ///< Both dice show the same number
    unsigned point = 0;     ///< The point before this roll. 0 on a come-out
};

/// How a progressive bet ended.
struct ProgressiveSettlement
{
    enum class Result
    {
        Lose,     ///< Below the lowest tier. The wager is lost
        Return,   ///< Removed below the lowest tier. The wager comes back
        Win       ///< The wager comes back and centi hundredths of it are won
    };
    Result   result = Result::Lose;
    unsigned count  = 0;       ///< Hits or clicks reached
    bool     royal  = false;   ///< The royal bonus was earned
    unsigned centi  = 0;       ///< Win only: hundredths of the wager won
};

/// What one roll did to a bet.
struct ProgressiveStep
{
    bool                  counted = false;  ///< The roll added to the count
    bool                  settled = false;  ///< The bet is over
    ProgressiveSettlement settlement;       ///< Valid when settled
};

/*-----------------------------------------------------------*//**

@class ProgressiveBet

@brief The counting state of one progressive bet

A pure state machine. It sees each roll with the point before it, counts
what its kind counts, and says when the bet is over and what it pays. It
holds no money: the wager belongs to the caller, who converts the
settlement.

@li Not placed on a come-out roll? See EnumProgressiveKind::canPlace().
    PassLine Run, DontPass Run and the Ratchets are placed only then, so they
    always start counting at the first point established after that. The
    engine does not enforce this, but a bet built mid-cycle is worth
    more than its wager to a player who can see the point.
@li The bet never changes the table. The caller moves the point.
@li Rolls arriving after the bet is over are ignored.
@li stateKey() names the counting state without the order of the hits, so a
    test can search over states.

See etc/Enhancements-progressive-bets.md for each kind's rules.

*/
class ProgressiveBet
{
public:
    /// number is the chosen number for kinds that take one, else 0.
    /// worksOnComeOut applies to the kinds that follow the come-out rule
    /// of the ordinary bet (Place, DontPlace, Hardway, Easyway).
    ProgressiveBet(ProgressiveKind   kind,
                   unsigned          number,
                   ProgressiveLadder ladder,
                   bool              worksOnComeOut = false);

    /// Counts a roll. Does nothing once the bet is over.
    ProgressiveStep step(const ProgressiveRoll& roll);

    /// Between rolls. point is the table's point, 0 on a come-out. False
    /// when over, and for a bet whose odds depend on the point that is below
    /// the lowest tier while a point is on.
    bool canRemove(unsigned point) const;

    /// Ends the bet at the player's request, paying the tier it has reached.
    /// Does nothing and returns a Lose if canRemove() is false.
    ProgressiveSettlement remove(unsigned point);

    /// @name Observers
    /// @{
    ProgressiveKind          kind()      const { return kind_; }
    unsigned                 number()    const { return number_; }
    const ProgressiveLadder& ladder()    const { return ladder_; }
    bool                     worksOnComeOut() const { return worksOnComeOut_; }
    bool                     isOver()    const { return over_; }
    unsigned                 count()     const { return count_; }
    /// The numbers that counted, in order. For a Ratchet, the numbers
    /// clicked, ending with the point if it was made.
    const std::vector<uint8_t>& hits()   const { return hits_; }
    /// The first six PassLine Run or DontPass Run points have been six
    /// different numbers so far. Ratchet: no number repeated so far.
    bool                     royalAlive() const { return royalAlive_; }
    bool                     royalEarned() const { return royalEarned_; }
    /// What the bet pays if it ended now. No value below the lowest tier.
    std::optional<unsigned>  centiNow()  const;
    /// The counting state, without the order of the hits.
    uint64_t                 stateKey()  const;
    /// @}

private:
    ProgressiveKind   kind_;
    unsigned          number_;
    ProgressiveLadder ladder_;
    bool              worksOnComeOut_;

    bool     over_         = false;
    unsigned count_        = 0;
    uint16_t mask_         = 0;      // Bit n: number n counted or clicked
    bool     royalAlive_   = true;
    bool     royalEarned_  = false;
    std::vector<uint8_t> hits_;

    ProgressiveStep counted(unsigned number);
    ProgressiveStep afterCount();
    ProgressiveStep notCounted() const;
    ProgressiveStep settle(bool didCount);
    ProgressiveSettlement settlementNow() const;
    bool works(const ProgressiveRoll& r) const;
    void trackDistinct(unsigned point);

    ProgressiveStep stepPassLine(const ProgressiveRoll& r);
    ProgressiveStep stepDontPass(const ProgressiveRoll& r);
    ProgressiveStep stepNatural(const ProgressiveRoll& r);
    ProgressiveStep stepCraps(const ProgressiveRoll& r);
    ProgressiveStep stepField(const ProgressiveRoll& r);
    ProgressiveStep stepDontField(const ProgressiveRoll& r);
    ProgressiveStep stepPlace(const ProgressiveRoll& r);
    ProgressiveStep stepDontPlace(const ProgressiveRoll& r);
    ProgressiveStep stepHardway(const ProgressiveRoll& r);
    ProgressiveStep stepEasyway(const ProgressiveRoll& r);
    ProgressiveStep stepRatchet(const ProgressiveRoll& r);
};

} // namespace Craps

//----------------------------------------------------------------

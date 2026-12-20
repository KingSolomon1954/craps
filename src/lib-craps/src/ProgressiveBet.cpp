//----------------------------------------------------------------
//
// File: ProgressiveBet.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveBet.h>
#include <craps/CrapsTypes.h>
#include <cassert>

using namespace Craps;

namespace {

constexpr uint16_t bit(unsigned n) { return static_cast<uint16_t>(1u << n); }

uint16_t
maskOf(const DiceNums& nums)
{
    uint16_t m = 0;
    for (unsigned n : nums) m |= bit(n);
    return m;
}

// The numbers a Ratchet clicks, as a mask. The point is taken out per cycle.
uint16_t
collection(ProgressiveKind k)
{
    static const uint16_t points = maskOf(PointNums);
    static const uint16_t edge   = maskOf(BookEnds);
    switch (k)
    {
    case ProgressiveKind::PointRatchet:   return points;
    case ProgressiveKind::EdgeRatchet:    return edge;
    case ProgressiveKind::RainbowRatchet: return points | edge;
    default:                              return 0;
    }
}

} // namespace

//----------------------------------------------------------------

ProgressiveBet::ProgressiveBet(ProgressiveKind   kind,
                               unsigned          number,
                               ProgressiveLadder ladder,
                               bool              worksOnComeOut)
    : kind_(kind)
    , number_(number)
    , ladder_(std::move(ladder))
    , worksOnComeOut_(worksOnComeOut)
{
    assert(EnumProgressiveKind::validNumber(kind, number));
    assert(ladder_.problems().empty());
}

//----------------------------------------------------------------

std::optional<unsigned>
ProgressiveBet::centiNow() const
{
    return ladder_.centiFor(count_, royalEarned_);
}

//----------------------------------------------------------------

uint64_t
ProgressiveBet::stateKey() const
{
    return  static_cast<uint64_t>(count_)
          | static_cast<uint64_t>(mask_) << 8
          | static_cast<uint64_t>(royalAlive_)  << 24
          | static_cast<uint64_t>(royalEarned_) << 25
          | static_cast<uint64_t>(over_)        << 26;
}

//----------------------------------------------------------------

bool
ProgressiveBet::canRemove(unsigned point) const
{
    if (over_) return false;
    if (!EnumProgressiveKind::dependsOnPoint(kind_)) return true;
    return point == 0 || count_ >= ladder_.minCount();
}

//----------------------------------------------------------------

ProgressiveSettlement
ProgressiveBet::remove(unsigned point)
{
    if (!canRemove(point)) return {};
    over_ = true;
    ProgressiveSettlement s = settlementNow();
    if (s.result == ProgressiveSettlement::Result::Lose)
        s.result = ProgressiveSettlement::Result::Return;
    return s;
}

//----------------------------------------------------------------

ProgressiveSettlement
ProgressiveBet::settlementNow() const
{
    ProgressiveSettlement s;
    s.count = count_;
    s.royal = royalEarned_;
    if (auto centi = ladder_.centiFor(count_, royalEarned_))
    {
        s.result = ProgressiveSettlement::Result::Win;
        s.centi  = *centi;
    }
    return s;
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::counted(unsigned number)
{
    ++count_;
    hits_.push_back(static_cast<uint8_t>(number));
    return afterCount();
}

//----------------------------------------------------------------
//
// Reaching the top tier pays at once, except for a Ratchet, which ends
// with its cycle.
//
ProgressiveStep
ProgressiveBet::afterCount()
{
    if (!EnumProgressiveKind::isRatchet(kind_) && count_ >= ladder_.cap())
        return settle(true);
    ProgressiveStep st;
    st.counted = true;
    return st;
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::notCounted() const
{
    return {};
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::settle(bool didCount)
{
    over_ = true;
    ProgressiveStep st;
    st.counted    = didCount;
    st.settled    = true;
    st.settlement = settlementNow();
    return st;
}

//----------------------------------------------------------------

bool
ProgressiveBet::works(const ProgressiveRoll& r) const
{
    return worksOnComeOut_ || r.point != 0;
}

//----------------------------------------------------------------
//
// PassLine and DontPass Runs: the point numbers counted must be six
// different ones for the first six counts to earn the Royal Run.
//
void
ProgressiveBet::trackDistinct(unsigned point)
{
    if (count_ <= 6)
    {
        if (mask_ & bit(point)) royalAlive_ = false;
        mask_ |= bit(point);
    }
    if (count_ == 6 && royalAlive_) royalEarned_ = true;
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::step(const ProgressiveRoll& r)
{
    if (over_) return {};

    switch (kind_)
    {
    case ProgressiveKind::PassLineRun:    return stepPassLine(r);
    case ProgressiveKind::DontPassRun:    return stepDontPass(r);
    case ProgressiveKind::NaturalRun:     return stepNatural(r);
    case ProgressiveKind::CrapsRun:       return stepCraps(r);
    case ProgressiveKind::FieldRun:       return stepField(r);
    case ProgressiveKind::DontFieldRun:   return stepDontField(r);
    case ProgressiveKind::PlaceRun:       return stepPlace(r);
    case ProgressiveKind::DontPlaceRun:   return stepDontPlace(r);
    case ProgressiveKind::HardwayRun:     return stepHardway(r);
    case ProgressiveKind::EasywayRun:     return stepEasyway(r);
    case ProgressiveKind::PointRatchet:
    case ProgressiveKind::EdgeRatchet:
    case ProgressiveKind::RainbowRatchet: return stepRatchet(r);
    default:                              return {};
    }
}

//----------------------------------------------------------------
//
// Come-out rolls are no action. A point made adds one, a seven-out ends it.
//
ProgressiveStep
ProgressiveBet::stepPassLine(const ProgressiveRoll& r)
{
    if (r.point == 0) return notCounted();
    if (r.total == r.point)
    {
        ++count_;
        hits_.push_back(static_cast<uint8_t>(r.point));
        trackDistinct(r.point);
        return afterCount();
    }
    if (r.total == 7) return settle(false);
    return notCounted();
}

//----------------------------------------------------------------
//
// A seven-out adds one, the point made ends it.
//
ProgressiveStep
ProgressiveBet::stepDontPass(const ProgressiveRoll& r)
{
    if (r.point == 0) return notCounted();
    if (r.total == 7)
    {
        ++count_;
        hits_.push_back(static_cast<uint8_t>(r.point));
        trackDistinct(r.point);
        return afterCount();
    }
    if (r.total == r.point) return settle(false);
    return notCounted();
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepNatural(const ProgressiveRoll& r)
{
    if (r.point != 0) return notCounted();
    if (NaturalNums.contains(r.total)) return counted(r.total);
    return settle(false);
}

//----------------------------------------------------------------
//
// A 12 is a push: it neither counts nor ends the run.
//
ProgressiveStep
ProgressiveBet::stepCraps(const ProgressiveRoll& r)
{
    if (r.point != 0) return notCounted();
    if (CrapsNumsBar12.contains(r.total)) return counted(r.total);
    if (CrapsNums.contains(r.total))      return notCounted();   // The 12
    return settle(false);
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepField(const ProgressiveRoll& r)
{
    if (FieldNums.contains(r.total)) return counted(r.total);
    return settle(false);
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepDontField(const ProgressiveRoll& r)
{
    if (FieldLoseNums.contains(r.total)) return counted(r.total);
    return settle(false);
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepPlace(const ProgressiveRoll& r)
{
    if (!works(r)) return notCounted();
    if (r.total == number_) return counted(r.total);
    if (r.total == 7)       return settle(false);
    return notCounted();
}

//----------------------------------------------------------------
//
// Repeats count. The chosen number ends it, as a 7 does.
//
ProgressiveStep
ProgressiveBet::stepDontPlace(const ProgressiveRoll& r)
{
    if (!works(r)) return notCounted();
    if (r.total == 7 || r.total == number_) return settle(false);
    if (PointNums.contains(r.total)) return counted(r.total);
    return notCounted();
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepHardway(const ProgressiveRoll& r)
{
    if (!works(r)) return notCounted();
    if (r.total == number_ && r.hard) return counted(r.total);
    if (r.total == 7 || r.total == number_) return settle(false);
    return notCounted();
}

//----------------------------------------------------------------

ProgressiveStep
ProgressiveBet::stepEasyway(const ProgressiveRoll& r)
{
    if (!works(r)) return notCounted();
    if (r.total == number_ && !r.hard) return counted(r.total);
    if (r.total == 7 || r.total == number_) return settle(false);
    return notCounted();
}

//----------------------------------------------------------------
//
// Nothing happens until a point is on. Each number of the collection is a
// click the first time it is rolled. The point made is a click too and ends
// the cycle, as does a 7. The Royal Cluster is every number of the
// collection but the point, none twice, and then the point.
//
ProgressiveStep
ProgressiveBet::stepRatchet(const ProgressiveRoll& r)
{
    if (r.point == 0) return notCounted();

    const uint16_t others = collection(kind_) & ~bit(r.point);

    if (r.total == 7) return settle(false);

    if (r.total == r.point)
    {
        const bool royal = (mask_ == others) && royalAlive_;
        ++count_;
        hits_.push_back(static_cast<uint8_t>(r.total));
        royalEarned_ = royal;
        return settle(true);
    }

    if (others & bit(r.total))
    {
        if (mask_ & bit(r.total))
        {
            royalAlive_ = false;     // A repeat: no click
            return notCounted();
        }
        mask_ |= bit(r.total);
        return counted(r.total);
    }
    return notCounted();
}

//----------------------------------------------------------------

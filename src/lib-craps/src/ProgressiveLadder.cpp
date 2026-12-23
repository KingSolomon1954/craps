//----------------------------------------------------------------
//
// File: ProgressiveLadder.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveLadder.h>
#include <craps/CrapsTypes.h>
#include <algorithm>

using namespace Craps;

namespace {

using Tiers = std::vector<ProgressiveTier>;

// Counts start at first and go up by one. centi are hundredths of a wager.
Tiers
run(unsigned first, std::initializer_list<unsigned> centi)
{
    Tiers t;
    unsigned count = first;
    for (unsigned c : centi) t.push_back({count++, c});
    return t;
}

} // namespace

//----------------------------------------------------------------

ProgressiveLadder::ProgressiveLadder(std::vector<ProgressiveTier> tiers,
                                     unsigned royalCenti)
    : tiers_(std::move(tiers))
    , royalCenti_(royalCenti)
{
}

//----------------------------------------------------------------

unsigned
ProgressiveLadder::minCount() const
{
    return tiers_.empty() ? 0 : tiers_.front().count;
}

//----------------------------------------------------------------

unsigned
ProgressiveLadder::cap() const
{
    return tiers_.empty() ? 0 : tiers_.back().count;
}

//----------------------------------------------------------------

std::optional<ProgressiveTier>
ProgressiveLadder::nextTier(unsigned count) const
{
    for (const auto& t : tiers_)
        if (t.count > count) return t;
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<unsigned>
ProgressiveLadder::centiFor(unsigned count, bool royalEarned) const
{
    std::optional<unsigned> paid;
    for (const auto& t : tiers_)
    {
        if (count >= t.count) paid = t.centi;
    }
    if (royalEarned && hasRoyal())
    {
        paid = std::max(paid.value_or(0), royalCenti_);
    }
    return paid;
}

//----------------------------------------------------------------

std::string
ProgressiveLadder::problems() const
{
    if (tiers_.empty()) return "A ladder needs at least one tier. ";
    std::string out;
    for (size_t i = 0; i < tiers_.size(); ++i)
    {
        if (tiers_[i].count == 0)
            out += "A tier count of 0 is not allowed. ";
        if (i > 0 && tiers_[i].count <= tiers_[i - 1].count)
            out += "Tier counts must go up. ";
        if (i > 0 && tiers_[i].centi < tiers_[i - 1].centi)
            out += "A higher tier must not pay less. ";
    }
    if (hasRoyal() && royalCenti_ < tiers_.back().centi)
        out += "The royal payout must not be less than the top tier. ";
    return out;
}

//----------------------------------------------------------------
//
// The payouts of "Payouts at a 1.5% house edge" in
// etc/Enhancements-progressive-bets.md, in hundredths.
//
ProgressiveLadder
ProgressiveLadder::standard(ProgressiveKind kind, unsigned number)
{
    if (!EnumProgressiveKind::validNumber(kind, number)) return {};

    const bool n68 = SixEightNums.contains(number);
    const bool n59 = FiveNineNums.contains(number);

    switch (kind)
    {
    case ProgressiveKind::PassLineRun:
        return { run(3, {470, 1100, 2900, 7400}), 71000 };

    case ProgressiveKind::DontPassRun:
        return { run(3, {70, 130, 240, 410, 700, 1200, 2000, 3500}), 15000 };

    case ProgressiveKind::NaturalRun:
        return { run(1, {100, 460, 2100, 9600}) };

    case ProgressiveKind::CrapsRun:
        return { run(1, {100, 5800, 68500}) };

    case ProgressiveKind::FieldRun:
        return { run(3, {310, 700, 1600, 3800, 8100}) };

    case ProgressiveKind::DontFieldRun:
        return { run(3, {100, 200, 370, 680, 1200, 2300, 4000, 7400}) };

    case ProgressiveKind::PlaceRun:
        if (n68) return { run(1, {29, 94, 230, 550}) };
        if (n59) return { run(1, {36, 130, 360, 920}) };
        return { run(1, {51, 200, 630, 1900}) };

    case ProgressiveKind::DontPlaceRun:
        if (n68) return { run(6, {670, 1100, 1800, 2600}) };
        if (n59) return { run(6, {490, 730, 1100, 1800}) };
        return { run(6, {340, 520, 780, 1200}) };

    case ProgressiveKind::HardwayRun:
        if (n68) return { run(1, {330, 3930, 43400}) };
        return { run(1, {260, 2500, 25000}) };

    case ProgressiveKind::EasywayRun:
        if (n68) return { run(1, {45, 170, 480, 1300}) };
        return { run(1, {85, 480, 2200, 10000}) };

    case ProgressiveKind::RainbowRatchet:      // Royal Cluster is the Jackpot
        return { run(5, {120, 240, 600, 1800, 7400, 63000}), 1000000 };

    case ProgressiveKind::PointRatchet:
        return { run(3, {52, 130, 400, 2000}), 24000 };

    case ProgressiveKind::EdgeRatchet:
        return { run(2, {46, 180, 1200, 13000}), 110000 };

    default:
        return {};
    }
}

//----------------------------------------------------------------

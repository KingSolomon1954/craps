//----------------------------------------------------------------
//
// File: ProgressiveOddsTest.cpp
//
// Exact checks of the progressive bets, by walking every roll of the dice
// through the real ProgressiveBet engine. Nothing here samples.
//
//   1. Each shipped ladder returns a 1.5% house edge to a player who holds
//      the bet to the end.
//   2. No bet can be beaten. A player who places a bet only when it
//      suits them and removes it whenever that is worth more than holding it
//      can do no better than get the wager back (best-play value 1.0).
//   3. The chances quoted in etc/Enhancements-progressive-bets.md.
//
// Run these whenever a ladder or a rule changes.
//
//----------------------------------------------------------------

#include <craps/CrapsTypes.h>
#include <craps/ProgressiveBet.h>
#include <doctest/doctest.h>
#include <cmath>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

using namespace Craps;
using Kind = ProgressiveKind;
using Result = ProgressiveSettlement::Result;

namespace {

unsigned nextPoint(unsigned point, unsigned total)
{
    if (point == 0) return PointNums.contains(total) ? total : 0;
    return (total == 7 || total == point) ? 0 : point;
}

double settleValue(const ProgressiveSettlement& s)
{
    switch (s.result)
    {
    case Result::Win:    return 1.0 + s.centi / 100.0;
    case Result::Return: return 1.0;
    default:             return 0.0;
    }
}

// Expected return per unit wagered, by walking every roll of the dice.
//
// The states are (the bet's counting state, the table's point). They are
// found by following every roll from the start, and the values are then
// iterated until they stop changing. Some states loop back on themselves
// (a bet that ignores come-out rolls goes round the table's points), so
// the values cannot simply be found by recursion.
class Walk
{
public:
    // holdOnly: the player never removes. Otherwise the player removes
    // whenever it is allowed and worth at least as much as holding.
    Walk(bool holdOnly, const ProgressiveBet& bet, unsigned point)
        : holdOnly_(holdOnly)
    {
        find(bet, point);
        iterate();
    }

    double start() const { return value_[0]; }

private:
    struct Edge { double p; int to; double terminal; };    // to < 0: terminal

    bool                                    holdOnly_;
    std::vector<ProgressiveBet>             bets_;
    std::vector<unsigned>                   points_;
    std::vector<std::vector<Edge>>          edges_;
    std::vector<double>                     removeValue_;  // < 0: not allowed
    std::vector<double>                     value_;
    std::map<std::pair<uint64_t, unsigned>, int> index_;

    int intern(const ProgressiveBet& b, unsigned point)
    {
        const auto key = std::make_pair(b.stateKey(), point);
        if (auto it = index_.find(key); it != index_.end()) return it->second;
        const int id = static_cast<int>(bets_.size());
        index_[key] = id;
        bets_.push_back(b);
        points_.push_back(point);
        edges_.emplace_back();
        removeValue_.push_back(-1.0);
        return id;
    }

    void find(const ProgressiveBet& bet, unsigned point)
    {
        intern(bet, point);
        for (size_t i = 0; i < bets_.size(); ++i)
        {
            const ProgressiveBet cur = bets_[i];
            const unsigned       pt  = points_[i];
            if (cur.canRemove(pt))
            {
                ProgressiveBet copy = cur;
                removeValue_[i] = settleValue(copy.remove(pt));
            }
            for (unsigned d1 = 1; d1 <= 6; ++d1)
            {
                for (unsigned d2 = 1; d2 <= 6; ++d2)
                {
                    const unsigned total = d1 + d2;
                    ProgressiveBet next = cur;
                    const auto st = next.step({total, d1 == d2, pt});
                    Edge e{1.0 / 36.0, -1, 0.0};
                    if (st.settled)
                        e.terminal = settleValue(st.settlement);
                    else
                        e.to = intern(next, nextPoint(pt, total));
                    edges_[i].push_back(e);
                }
            }
        }
    }

    void iterate()
    {
        value_.assign(bets_.size(), 0.0);
        for (int sweep = 0; sweep < 200000; ++sweep)
        {
            double delta = 0.0;
            for (size_t i = bets_.size(); i-- > 0; )
            {
                double hold = 0.0;
                for (const auto& e : edges_[i])
                    hold += e.p * (e.to < 0 ? e.terminal : value_[e.to]);
                if (!holdOnly_ && removeValue_[i] >= 0.0)
                    hold = std::max(hold, removeValue_[i]);
                delta = std::max(delta, std::fabs(hold - value_[i]));
                value_[i] = hold;
            }
            if (delta < 1e-14) return;
        }
        FAIL("The values did not settle");
    }
};

double holdValue(const ProgressiveBet& b, unsigned point = 0)
{
    return Walk(true, b, point).start();
}

double bestValue(const ProgressiveBet& b, unsigned point = 0)
{
    return Walk(false, b, point).start();
}

// The chance of reaching count: a bet that pays 1 to 1 for reaching it.
double chanceOf(Kind k, unsigned number, unsigned count, bool comeOutWorks = false)
{
    ProgressiveLadder one({{count, 100}});
    ProgressiveBet b(k, number, one, comeOutWorks);
    return (holdValue(b) - 0.0) / 2.0;
}

struct Case
{
    Kind     kind;
    unsigned number;
};

std::vector<Case> allCases()
{
    std::vector<Case> out;
    for (Kind k : EnumProgressiveKind::enumerators)
    {
        if (!EnumProgressiveKind::needsNumber(k))
        {
            out.push_back({k, 0});
            continue;
        }
        for (unsigned n : {4u, 5u, 6u, 8u, 9u, 10u})
        {
            if (EnumProgressiveKind::validNumber(k, n)) out.push_back({k, n});
        }
    }
    return out;
}

std::string label(const Case& c, bool comeOut)
{
    std::ostringstream os;
    os << EnumProgressiveKind::toString(c.kind);
    if (c.number) os << "(" << c.number << ")";
    if (comeOut) os << " working on the come-out";
    return os.str();
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("Progressive odds: held to the end, every ladder returns 98.5%")
{
    for (const auto& c : allCases())
    {
        for (bool comeOut : {false, true})
        {
            if (comeOut && !EnumProgressiveKind::followsComeOutRule(c.kind))
                continue;
            ProgressiveBet bet(c.kind, c.number,
                               ProgressiveLadder::standard(c.kind, c.number),
                               comeOut);
            const double edge = 1.0 - holdValue(bet);
            INFO(label(c, comeOut) << " edge " << edge);
            CHECK_MESSAGE(std::fabs(edge - 0.015) <= 0.0003,
                          label(c, comeOut) << " has edge " << edge);
        }
    }
}

//----------------------------------------------------------------

TEST_CASE("Progressive odds: best play never beats the house")
{
    for (const auto& c : allCases())
    {
        for (bool comeOut : {false, true})
        {
            if (comeOut && !EnumProgressiveKind::followsComeOutRule(c.kind))
                continue;
            ProgressiveBet bet(c.kind, c.number,
                               ProgressiveLadder::standard(c.kind, c.number),
                               comeOut);

            // Placed when the rules allow: on a come-out only for the bets
            // whose odds depend on the point, otherwise with any point.
            for (unsigned point : {0u, 4u, 5u, 6u, 8u, 9u, 10u})
            {
                if (!EnumProgressiveKind::canPlace(c.kind, point)) continue;
                const double v = bestValue(bet, point);
                CHECK_MESSAGE(v <= 1.0 + 1e-9,
                    label(c, comeOut) << " placed at point " << point
                    << " is worth " << v);
                CHECK(v >= 1.0 - 1e-9);   // The player can remove at once
            }
        }
    }
}

//----------------------------------------------------------------
//
// Why the rule "only on a come-out roll" exists: a bet whose odds depend
// on the point is worth more than its wager to a player who sees an
// unfavorable point and places it then.
//
TEST_CASE("Progressive odds: placing a point bet with the point known beats the house")
{
    auto beatable = [](Kind k, unsigned point, double atLeast)
    {
        ProgressiveBet b(k, 0, ProgressiveLadder::standard(k, 0));
        const double v = bestValue(b, point);
        CHECK_MESSAGE(v >= atLeast, EnumProgressiveKind::toString(k)
                      << " at point " << point << " is worth " << v);
    };
    beatable(Kind::PassLineRun,    6, 1.05);
    beatable(Kind::DontPassRun,    4, 1.05);
    beatable(Kind::RainbowRatchet, 4, 1.20);
    beatable(Kind::PointRatchet,   4, 1.05);
    beatable(Kind::EdgeRatchet,    4, 1.02);
    CHECK_FALSE(EnumProgressiveKind::canPlace(Kind::PassLineRun, 6));
    CHECK(EnumProgressiveKind::canPlace(Kind::PassLineRun, 0));
}

//----------------------------------------------------------------

TEST_CASE("Progressive odds: chances of reaching a tier")
{
    struct Row { Kind k; unsigned number; unsigned count; double pct; double tol; };
    const Row rows[] =
    {
        { Kind::PassLineRun,    0, 3,  6.70,  0.006 },
        { Kind::PassLineRun,    0, 6,  0.45,  0.006 },
        { Kind::DontPassRun,    0, 3,  20.95, 0.006 },
        { Kind::DontPassRun,    0, 10, 0.55,  0.006 },
        { Kind::NaturalRun,     0, 1,  22.2,  0.06  },
        { Kind::NaturalRun,     0, 4,  0.24,  0.006 },
        { Kind::CrapsRun,       0, 1,  8.57,  0.006 },
        { Kind::CrapsRun,       0, 3,  0.063, 0.0006 },
        { Kind::FieldRun,       0, 3,  8.78,  0.006 },
        { Kind::DontFieldRun,   0, 3,  17.2,  0.06  },
        { Kind::RainbowRatchet, 0, 5,  14.1,  0.06  },
        { Kind::PointRatchet,   0, 3,  29.1,  0.06  },
        { Kind::EdgeRatchet,    0, 2,  21.7,  0.06  },
        { Kind::PlaceRun,       6, 1,  45.5,  0.06  },
        { Kind::PlaceRun,       4, 4,  1.2,   0.06  },
        { Kind::HardwayRun,     6, 1,  9.1,   0.06  },
        { Kind::EasywayRun,     6, 1,  36.4,  0.06  },
        { Kind::DontPlaceRun,   6, 6,  6.5,   0.06  },
    };
    for (const auto& r : rows)
    {
        const double pct = 100.0 * chanceOf(r.k, r.number, r.count);
        CHECK_MESSAGE(std::fabs(pct - r.pct) <= r.tol,
            EnumProgressiveKind::toString(r.k) << " " << r.number
            << " tier " << r.count << " is " << pct << "%, expected " << r.pct);
    }
}

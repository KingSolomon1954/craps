//----------------------------------------------------------------
//
// File: ProgressiveBetTest.cpp
//
// Scripted rolls through each kind of progressive bet.
//
//----------------------------------------------------------------

#include <craps/CrapsTypes.h>
#include <craps/ProgressiveBet.h>
#include <doctest/doctest.h>
#include <initializer_list>

using namespace Craps;
using Kind   = ProgressiveKind;
using Result = ProgressiveSettlement::Result;

namespace {

// Rolls dice into a bet and keeps the table's point, as the table does.
struct Rig
{
    ProgressiveBet bet;
    unsigned       point = 0;
    ProgressiveStep last;

    Rig(Kind k, unsigned number = 0, bool comeOut = false)
        : bet(k, number, ProgressiveLadder::standard(k, number), comeOut) {}

    Rig(ProgressiveBet b, unsigned startPoint = 0)
        : bet(std::move(b)), point(startPoint) {}

    // d1, d2: the two dice
    ProgressiveStep roll(unsigned d1, unsigned d2)
    {
        const unsigned total = d1 + d2;
        last = bet.step({total, d1 == d2, point});
        if (point == 0)
        {
            if (PointNums.contains(total)) point = total;
        }
        else if (total == 7 || total == point)
        {
            point = 0;
        }
        return last;
    }

    // Rolls a total the easy way where there is one (7 as 3+4, 6 as 1+5...)
    ProgressiveStep roll(unsigned total)
    {
        switch (total)
        {
        case 2:  return roll(1, 1);
        case 3:  return roll(1, 2);
        case 4:  return roll(1, 3);
        case 5:  return roll(1, 4);
        case 6:  return roll(1, 5);
        case 7:  return roll(3, 4);
        case 8:  return roll(2, 6);
        case 9:  return roll(3, 6);
        case 10: return roll(4, 6);
        case 11: return roll(5, 6);
        default: return roll(6, 6);
        }
    }

    void rolls(std::initializer_list<unsigned> totals)
    {
        for (unsigned t : totals) roll(t);
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: PassLine Run counts points made")
{
    Rig r(Kind::PassLineRun);
    r.rolls({7, 11, 2});                   // Come-outs are no action
    CHECK(r.bet.count() == 0);
    CHECK_FALSE(r.bet.isOver());

    r.rolls({6, 3, 6});                    // First point made
    CHECK(r.bet.count() == 1);
    r.rolls({4, 4});                       // Second
    CHECK(r.bet.count() == 2);
    CHECK_FALSE(r.bet.isOver());
    CHECK_FALSE(r.bet.centiNow().has_value());   // Below tier 3

    r.rolls({5, 5});                       // Third
    CHECK(r.bet.count() == 3);
    CHECK(*r.bet.centiNow() == 470);

    r.roll(8);                             // Point 8
    const auto st = r.roll(7);             // Seven out
    REQUIRE(st.settled);
    CHECK(st.settlement.result == Result::Win);
    CHECK(st.settlement.count == 3);
    CHECK(st.settlement.centi == 470);
    CHECK_FALSE(st.settlement.royal);
    CHECK(r.bet.isOver());
}

TEST_CASE("ProgressiveBet: PassLine Run below the lowest tier loses")
{
    Rig r(Kind::PassLineRun);
    r.rolls({6, 6, 8});                    // One point made
    const auto st = r.roll(7);
    REQUIRE(st.settled);
    CHECK(st.settlement.result == Result::Lose);
    CHECK(st.settlement.count == 1);
}

TEST_CASE("ProgressiveBet: PassLine Run pays at once at the cap, royal if six numbers")
{
    SUBCASE("six different points is a Royal Run")
    {
        Rig r(Kind::PassLineRun);
        for (unsigned p : {4u, 5u, 6u, 8u, 9u})
        {
            r.roll(p); r.roll(p);
            CHECK_FALSE(r.bet.isOver());
        }
        CHECK(r.bet.royalAlive());
        r.roll(10);
        const auto st = r.roll(10);
        REQUIRE(st.settled);
        CHECK(st.settlement.royal);
        CHECK(st.settlement.centi == 71000);
        CHECK(st.settlement.count == 6);
    }
    SUBCASE("a repeated point number pays the 6-point tier")
    {
        Rig r(Kind::PassLineRun);
        for (unsigned p : {4u, 4u, 5u, 6u, 8u})
        {
            r.roll(p); r.roll(p);
        }
        CHECK_FALSE(r.bet.royalAlive());
        r.roll(9);
        const auto st = r.roll(9);
        REQUIRE(st.settled);
        CHECK_FALSE(st.settlement.royal);
        CHECK(st.settlement.centi == 7400);
    }
}

TEST_CASE("ProgressiveBet: PassLine Run cannot be removed below the lowest tier with a point on")
{
    Rig r(Kind::PassLineRun);
    CHECK(r.bet.canRemove(r.point));       // Before the first point
    r.roll(6);                             // Point on, count 0
    CHECK_FALSE(r.bet.canRemove(r.point));
    const auto refused = r.bet.remove(r.point);
    CHECK(refused.result == Result::Lose);
    CHECK_FALSE(r.bet.isOver());

    r.roll(6);                             // Made. Come-out, count 1
    CHECK(r.bet.canRemove(r.point));
    r.rolls({4, 4, 5, 5});                 // Count 3
    r.roll(9);                             // Point on, but at tier 3
    CHECK(r.bet.canRemove(r.point));
    const auto s = r.bet.remove(r.point);
    CHECK(s.result == Result::Win);
    CHECK(s.centi == 470);
    CHECK(r.bet.isOver());
}

TEST_CASE("ProgressiveBet: removing below the lowest tier returns the wager")
{
    Rig r(Kind::PassLineRun);
    r.rolls({6, 6});                       // Count 1, on a come-out
    const auto s = r.bet.remove(r.point);
    CHECK(s.result == Result::Return);
    CHECK(s.centi == 0);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: DontPass Run counts seven-outs and keeps a Royal Run as its floor")
{
    Rig r(Kind::DontPassRun);
    r.roll(6);                             // Come-out sets the point, no count
    CHECK(r.bet.count() == 0);
    r.roll(7);                             // Seven out: 1
    CHECK(r.bet.count() == 1);
    r.rolls({4, 7});                       // 2
    r.rolls({5, 7});                       // 3
    CHECK(*r.bet.centiNow() == 70);

    SUBCASE("a point made ends it")
    {
        r.roll(8);
        const auto st = r.roll(8);
        REQUIRE(st.settled);
        CHECK(st.settlement.centi == 70);
        CHECK(st.settlement.count == 3);
    }
    SUBCASE("six different seven-outs earn the Royal Run, which is the floor")
    {
        r.rolls({8, 7});                   // 4
        r.rolls({9, 7});                   // 5
        CHECK(r.bet.royalAlive());
        r.rolls({10, 7});                  // 6 distinct: 6, 4, 5, 8, 9, 10
        CHECK(r.bet.royalEarned());
        CHECK_FALSE(r.bet.isOver());
        r.rolls({4, 7});                   // 7
        r.roll(4);
        const auto st = r.roll(4);         // Point made ends it
        REQUIRE(st.settled);
        CHECK(st.settlement.royal);
        CHECK(st.settlement.count == 7);
        CHECK(st.settlement.centi == 15000);   // Not the 7-point tier, 700
    }
    SUBCASE("pays at once at ten")
    {
        for (int i = 0; i < 6; ++i) r.rolls({6, 7});
        r.roll(6);
        const auto st = r.roll(7);
        REQUIRE(st.settled);
        CHECK(st.settlement.count == 10);
        CHECK(st.settlement.centi == 3500);
        CHECK_FALSE(st.settlement.royal);
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: Natural Run counts come-out 7s and 11s")
{
    Rig r(Kind::NaturalRun);
    r.rolls({7, 11});
    CHECK(r.bet.count() == 2);
    r.roll(6);                             // Point established: ends it
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.centi == 460);
}

TEST_CASE("ProgressiveBet: Natural Run ignores rolls with a point on")
{
    Rig mid(ProgressiveBet(Kind::NaturalRun, 0,
            ProgressiveLadder::standard(Kind::NaturalRun)), 6);   // Point on
    mid.rolls({7});                        // Seven out: not a come-out roll
    CHECK(mid.bet.count() == 0);
    CHECK_FALSE(mid.bet.isOver());
    mid.roll(11);                          // A come-out now
    CHECK(mid.bet.count() == 1);
}

TEST_CASE("ProgressiveBet: Natural Run loses when the first come-out is not a natural, pays at 4")
{
    Rig lose(Kind::NaturalRun);
    lose.roll(3);
    REQUIRE(lose.last.settled);
    CHECK(lose.last.settlement.result == Result::Lose);

    Rig win(Kind::NaturalRun);
    win.rolls({7, 7, 11});
    const auto st = win.roll(7);
    REQUIRE(st.settled);
    CHECK(st.settlement.centi == 9600);
}

TEST_CASE("ProgressiveBet: Craps Run counts 2 and 3, a 12 is a push")
{
    Rig r(Kind::CrapsRun);
    r.rolls({2, 12, 3});
    CHECK(r.bet.count() == 2);
    CHECK_FALSE(r.bet.isOver());
    r.roll(11);
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.centi == 5800);
}

TEST_CASE("ProgressiveBet: Craps Run pays at 3")
{
    Rig r(Kind::CrapsRun);
    r.rolls({2, 3});
    const auto st = r.roll(2);
    REQUIRE(st.settled);
    CHECK(st.settlement.centi == 68500);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: Field Run and DontField Run")
{
    Rig f(Kind::FieldRun);
    f.rolls({2, 3, 4});
    CHECK(f.bet.count() == 3);
    CHECK(*f.bet.centiNow() == 310);
    f.roll(7);
    REQUIRE(f.last.settled);
    CHECK(f.last.settlement.centi == 310);

    Rig d(Kind::DontFieldRun);
    d.rolls({5, 6, 7});
    CHECK(d.bet.count() == 3);
    d.roll(9);                             // A Field win ends it
    REQUIRE(d.last.settled);
    CHECK(d.last.settlement.centi == 100);

    Rig lose(Kind::DontFieldRun);
    lose.roll(12);
    CHECK(lose.last.settlement.result == Result::Lose);
}

TEST_CASE("ProgressiveBet: Field Run pays at once at 7")
{
    Rig f(Kind::FieldRun);
    f.rolls({2, 3, 4, 9, 10, 11});
    const auto st = f.roll(12);
    REQUIRE(st.settled);
    CHECK(st.settlement.count == 7);
    CHECK(st.settlement.centi == 8100);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: Place Run is off on the come-out unless the table says")
{
    SUBCASE("off")
    {
        Rig r(Kind::PlaceRun, 6, false);
        r.roll(7);                         // Come-out 7: no effect
        CHECK_FALSE(r.bet.isOver());
        r.roll(6);                         // Come-out 6: sets the point, not a hit
        CHECK(r.bet.count() == 0);
        r.roll(6);                         // Point made: a hit
        CHECK(r.bet.count() == 1);
    }
    SUBCASE("on")
    {
        Rig r(Kind::PlaceRun, 6, true);
        r.roll(6);                         // Come-out 6 counts
        CHECK(r.bet.count() == 1);
        r.roll(7);                         // Seven ends it
        REQUIRE(r.last.settled);
        CHECK(r.last.settlement.centi == 29);
    }
}

TEST_CASE("ProgressiveBet: Place Run pays at 4 hits and a 7 ends it")
{
    Rig r(Kind::PlaceRun, 8);
    r.roll(5);                             // Point 5
    r.rolls({8, 8, 8});
    CHECK(r.bet.count() == 3);
    const auto st = r.roll(8);
    REQUIRE(st.settled);
    CHECK(st.settlement.centi == 550);
}

TEST_CASE("ProgressiveBet: DontPlace Run counts the other point numbers, repeats too")
{
    Rig r(Kind::DontPlaceRun, 6);
    r.roll(5);                             // Point
    r.rolls({4, 4, 8, 9, 10, 11, 2, 3, 12});   // 4, 4, 8, 9, 10: five hits
    CHECK(r.bet.count() == 5);
    r.roll(5);                             // Point made: a hit, 6
    CHECK(r.bet.count() == 6);
    CHECK(*r.bet.centiNow() == 670);
    r.roll(8);                             // Come-out: ignored, sets point 8
    r.roll(6);                             // The chosen number ends it
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.centi == 670);
}

TEST_CASE("ProgressiveBet: DontPlace Run follows the come-out rule")
{
    Rig r(Kind::DontPlaceRun, 6, false);
    r.roll(4);                             // Come-out 4 not counted
    CHECK(r.bet.count() == 0);
    Rig on(Kind::DontPlaceRun, 6, true);
    on.roll(4);
    CHECK(on.bet.count() == 1);
}

TEST_CASE("ProgressiveBet: Hardway Run and Easyway Run")
{
    Rig h(Kind::HardwayRun, 6);
    h.roll(5);                             // Point
    h.roll(3, 3);                          // Hard 6
    CHECK(h.bet.count() == 1);
    h.roll(2, 4);                          // Easy 6 ends it
    REQUIRE(h.last.settled);
    CHECK(h.last.settlement.centi == 330);

    Rig e(Kind::EasywayRun, 6);
    e.roll(5);
    e.roll(2, 4);                          // Easy 6
    e.roll(1, 5);
    CHECK(e.bet.count() == 2);
    e.roll(3, 3);                          // Hard 6 ends it
    REQUIRE(e.last.settled);
    CHECK(e.last.settlement.centi == 170);

    Rig h7(Kind::HardwayRun, 4);
    h7.roll(5);
    h7.roll(7);
    CHECK(h7.last.settlement.result == Result::Lose);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBet: Ratchet waits for a point, then clicks each new number once")
{
    Rig r(Kind::PointRatchet);
    r.rolls({7, 2, 11});                   // Come-outs: no action
    CHECK_FALSE(r.bet.isOver());
    r.roll(6);                             // Point 6: not a click
    CHECK(r.bet.count() == 0);
    r.rolls({4, 4, 5, 9, 2, 3});           // Clicks 4, 5, 9. Repeat 4, others ignored
    CHECK(r.bet.count() == 3);
    CHECK_FALSE(r.bet.royalAlive());
    r.roll(6);                             // Point made: click 4, ends the cycle
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.count == 4);
    CHECK(r.last.settlement.centi == 130);
    CHECK_FALSE(r.last.settlement.royal);
}

TEST_CASE("ProgressiveBet: Point Ratchet Royal Cluster")
{
    Rig r(Kind::PointRatchet);
    r.roll(6);
    r.rolls({4, 5, 8, 9, 10});             // All five others, none twice
    CHECK(r.bet.royalAlive());
    r.roll(6);
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.royal);
    CHECK(r.last.settlement.count == 6);
    CHECK(r.last.settlement.centi == 24000);
}

TEST_CASE("ProgressiveBet: a repeat spoils the Royal Cluster but not the top tier")
{
    Rig r(Kind::PointRatchet);
    r.roll(6);
    r.rolls({4, 4, 5, 8, 9, 10, 6});
    REQUIRE(r.last.settled);
    CHECK_FALSE(r.last.settlement.royal);
    CHECK(r.last.settlement.centi == 2000);
}

TEST_CASE("ProgressiveBet: Ratchet ended by a seven pays the tier reached")
{
    Rig r(Kind::EdgeRatchet);
    r.roll(8);
    r.rolls({2, 12, 3});
    CHECK(r.bet.count() == 3);
    r.roll(7);
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.centi == 180);

    Rig low(Kind::RainbowRatchet);
    low.roll(5);
    low.rolls({2, 3, 4});
    low.roll(7);
    CHECK(low.last.settlement.result == Result::Lose);   // 3 clicks of 5 needed
}

TEST_CASE("ProgressiveBet: Rainbow Jackpot and a Ratchet's removal lock")
{
    Rig r(Kind::RainbowRatchet);
    r.roll(6);
    CHECK_FALSE(r.bet.canRemove(r.point));
    r.rolls({2, 3, 4, 5});
    CHECK_FALSE(r.bet.canRemove(r.point));      // 4 clicks, tier 5 not reached
    r.roll(8);
    CHECK(r.bet.canRemove(r.point));            // 5 clicks
    r.rolls({9, 10, 11, 12});
    r.roll(6);
    REQUIRE(r.last.settled);
    CHECK(r.last.settlement.royal);
    CHECK(r.last.settlement.count == 10);
    CHECK(r.last.settlement.centi == 1000000);  // 10,000 to 1
}

TEST_CASE("ProgressiveBet: rolls after the bet is over are ignored")
{
    Rig r(Kind::FieldRun);
    r.roll(7);
    REQUIRE(r.last.settled);
    const auto st = r.roll(2);
    CHECK_FALSE(st.settled);
    CHECK_FALSE(st.counted);
    CHECK(r.bet.count() == 0);
}

TEST_CASE("ProgressiveBet: hits are kept in the order rolled")
{
    Rig r(Kind::PassLineRun);
    r.rolls({8, 8, 5, 5});
    REQUIRE(r.bet.hits().size() == 2);
    CHECK(r.bet.hits()[0] == 8);
    CHECK(r.bet.hits()[1] == 5);
}

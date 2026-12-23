//----------------------------------------------------------------
// File: ProgressiveBetsTest.cpp
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <craps/ProgressiveBets.h>

using namespace Craps;
using Kind   = ProgressiveKind;
using Result = ProgressiveSettlement::Result;

namespace {

ProgressiveRoll roll(unsigned d1, unsigned d2, unsigned point)
{
    return {d1 + d2, d1 == d2, point};
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: placement rules")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;

    SUBCASE("PassLineRun only on a come-out")
    {
        CHECK_FALSE(bets.place(Kind::PassLineRun, 0, 10, 6, rules).ok());
        CHECK(bets.place(Kind::PassLineRun, 0, 10, 0, rules).ok());
    }
    SUBCASE("Ratchets only on a come-out")
    {
        CHECK_FALSE(bets.place(Kind::RainbowRatchet, 0, 10, 8, rules).ok());
        CHECK(bets.place(Kind::RainbowRatchet, 0, 10, 0, rules).ok());
    }
    SUBCASE("Natural Run any time")
    {
        CHECK(bets.place(Kind::NaturalRun, 0, 10, 8, rules).ok());
    }
    SUBCASE("one of each kind and number")
    {
        CHECK(bets.place(Kind::PlaceRun, 6, 10, 0, rules).ok());
        CHECK_FALSE(bets.place(Kind::PlaceRun, 6, 10, 0, rules).ok());
        CHECK(bets.place(Kind::PlaceRun, 8, 10, 0, rules).ok());
        CHECK(bets.count() == 2);
    }
    SUBCASE("number must be valid for the kind")
    {
        CHECK_FALSE(bets.place(Kind::PlaceRun, 7, 10, 0, rules).ok());
        CHECK_FALSE(bets.place(Kind::PlaceRun, 0, 10, 0, rules).ok());
        CHECK_FALSE(bets.place(Kind::FieldRun, 6, 10, 0, rules).ok());
    }
    SUBCASE("wager limits")
    {
        CHECK_FALSE(bets.place(Kind::FieldRun, 0, 4, 0, rules).ok());     // under
        CHECK_FALSE(bets.place(Kind::FieldRun, 0, 1001, 0, rules).ok());  // over
        CHECK(bets.place(Kind::FieldRun, 0, 5, 0, rules).ok());
    }
    SUBCASE("wager increment")
    {
        ProgressiveRules stepped;
        stepped.wager.increment = 5;
        CHECK_FALSE(bets.place(Kind::FieldRun, 0, 12, 0, stepped).ok());
        CHECK(bets.place(Kind::FieldRun, 0, 15, 0, stepped).ok());
    }
    SUBCASE("a failed placement changes nothing")
    {
        CHECK_FALSE(bets.place(Kind::PassLineRun, 0, 10, 6, rules).ok());
        CHECK(bets.count() == 0);
        CHECK(bets.totalWagered() == 0);
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: a PassLineRun that makes three points wins")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    const auto placed = bets.place(Kind::PassLineRun, 0, 10, 0, rules);
    REQUIRE(placed.ok());
    CHECK(bets.totalWagered() == 10);

    CHECK(bets.roll(roll(3, 3, 0), rules).empty());   // point 6
    CHECK(bets.roll(roll(2, 4, 6), rules).empty());   // made
    CHECK(bets.roll(roll(2, 3, 0), rules).empty());   // point 5
    CHECK(bets.roll(roll(1, 4, 5), rules).empty());   // made
    CHECK(bets.roll(roll(4, 4, 0), rules).empty());   // point 8
    CHECK(bets.roll(roll(3, 5, 8), rules).empty());   // made, 3 counted
    CHECK(bets.roll(roll(3, 3, 0), rules).empty());   // point 6
    const auto done = bets.roll(roll(3, 4, 6), rules);   // seven-out
    REQUIRE(done.size() == 1);
    CHECK(done[0].id == placed.id);
    CHECK(done[0].settlement.result == Result::Win);
    CHECK(done[0].settlement.count == 3);
    CHECK(done[0].won == 47);        // 4.7 to 1 on $10
    CHECK(done[0].returned == 57);
    CHECK(bets.count() == 0);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: below the lowest tier loses the wager")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    REQUIRE(bets.place(Kind::PassLineRun, 0, 10, 0, rules).ok());
    CHECK(bets.roll(roll(3, 3, 0), rules).empty());
    const auto done = bets.roll(roll(3, 4, 6), rules);
    REQUIRE(done.size() == 1);
    CHECK(done[0].settlement.result == Result::Lose);
    CHECK(done[0].won == 0);
    CHECK(done[0].returned == 0);
    CHECK(done[0].wager == 10);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: removal")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;

    SUBCASE("unknown id")
    {
        CHECK_FALSE(bets.remove(99, 0, rules).ok());
    }
    SUBCASE("a Run with no hits comes back whole")
    {
        const auto p = bets.place(Kind::NaturalRun, 0, 20, 0, rules);
        REQUIRE(p.ok());
        const auto r = bets.remove(p.id, 0, rules);
        REQUIRE(r.ok());
        CHECK(r.outcome.settlement.result == Result::Return);
        CHECK(r.outcome.returned == 20);
        CHECK(r.outcome.won == 0);
        CHECK(bets.count() == 0);
    }
    SUBCASE("PassLineRun is locked once a point is on")
    {
        const auto p = bets.place(Kind::PassLineRun, 0, 10, 0, rules);
        REQUIRE(p.ok());
        CHECK(bets.roll(roll(3, 3, 0), rules).empty());   // point 6
        const auto r = bets.remove(p.id, 6, rules);
        CHECK_FALSE(r.ok());
        CHECK(bets.count() == 1);
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: Place and Hardway Runs follow the table's come-out rule")
{
    ProgressiveRules rules;       // Place off, Hardway on by default
    CHECK_FALSE(rules.worksOnComeOut(Kind::PlaceRun));
    CHECK_FALSE(rules.worksOnComeOut(Kind::DontPlaceRun));
    CHECK(rules.worksOnComeOut(Kind::HardwayRun));
    CHECK(rules.worksOnComeOut(Kind::EasywayRun));
    CHECK_FALSE(rules.worksOnComeOut(Kind::FieldRun));

    SUBCASE("off: a come-out 6 does not count")
    {
        ProgressiveBets bets;
        REQUIRE(bets.place(Kind::PlaceRun, 6, 10, 0, rules).ok());
        CHECK(bets.roll(roll(3, 3, 0), rules).empty());      // establishes 6
        CHECK(bets.entries().front().bet.count() == 0);
    }
    SUBCASE("on: a come-out 6 counts")
    {
        rules.placeRunComeOut = true;
        ProgressiveBets bets;
        REQUIRE(bets.place(Kind::PlaceRun, 6, 10, 0, rules).ok());
        CHECK(bets.roll(roll(2, 4, 0), rules).empty());
        CHECK(bets.entries().front().bet.count() == 1);
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: clear returns every wager")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    REQUIRE(bets.place(Kind::NaturalRun, 0, 10, 0, rules).ok());
    REQUIRE(bets.place(Kind::FieldRun, 0, 25, 0, rules).ok());
    CHECK(bets.totalWagered() == 35);
    CHECK(bets.clear() == 35);
    CHECK(bets.count() == 0);
    CHECK(bets.totalWagered() == 0);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: a table ladder replaces the standard one")
{
    ProgressiveRules rules;
    rules.ladders["NaturalRun"] =
        ProgressiveLadder({{1, 50}, {2, 200}}, 0);
    ProgressiveBets bets;
    REQUIRE(bets.place(Kind::NaturalRun, 0, 10, 0, rules).ok());
    CHECK(bets.roll(roll(3, 4, 0), rules).empty());       // natural 7
    const auto done = bets.roll(roll(1, 1, 0), rules);   // craps 2 ends it
    REQUIRE(done.size() == 1);
    CHECK(done[0].settlement.count == 1);
    CHECK(done[0].won == 5);         // 50 hundredths of $10
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveRules: winnings round down to the dollar")
{
    CHECK(ProgressiveRules::winFor(10, 470)  == 47);
    CHECK(ProgressiveRules::winFor(10, 46)   == 4);    // 4.6 -> 4
    CHECK(ProgressiveRules::winFor(10, 44)   == 4);    // 4.4 -> 4
    CHECK(ProgressiveRules::winFor(5, 10)    == 0);    // 0.5 -> 0
    CHECK(ProgressiveRules::winFor(1000, 1000000) == 10000000);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: a bet is free to change until it is rolled")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    const auto p = bets.place(Kind::PassLineRun, 0, 10, 0, rules);
    REQUIRE(p.ok());
    CHECK_FALSE(bets.find(p.id)->rolled);

    SUBCASE("its wager can be replaced, up or down")
    {
        CHECK(bets.checkChange(p.id, 15, rules).empty());
        CHECK(bets.change(p.id, 15, rules).empty());
        CHECK(bets.find(p.id)->wager == 15);
        CHECK(bets.change(p.id, 5, rules).empty());
        CHECK(bets.find(p.id)->wager == 5);
        CHECK(bets.totalWagered() == 5);
    }
    SUBCASE("the new wager has to be allowed")
    {
        CHECK_FALSE(bets.checkChange(p.id, 5000, rules).empty());
        CHECK_FALSE(bets.checkChange(p.id, 4, rules).empty());
        CHECK_FALSE(bets.checkChange(p.id, 0, rules).empty());
        CHECK_FALSE(bets.checkChange(99, 5, rules).empty());
        CHECK(bets.find(p.id)->wager == 10);
    }
    SUBCASE("it comes back whole even where a rolled one would be locked")
    {
        const auto r = bets.remove(p.id, 6, rules);   // point on, never rolled
        REQUIRE(r.ok());
        CHECK(r.outcome.settlement.result == Result::Return);
        CHECK(r.outcome.returned == 10);
    }
    SUBCASE("a roll fixes it")
    {
        CHECK(bets.roll(roll(3, 3, 0), rules).empty());   // point 6
        CHECK(bets.find(p.id)->rolled);
        CHECK_FALSE(bets.checkChange(p.id, 15, rules).empty());
        CHECK_FALSE(bets.change(p.id, 15, rules).empty());
        CHECK(bets.find(p.id)->wager == 10);
        CHECK_FALSE(bets.checkPlace(Kind::PassLineRun, 0, 10, 0, rules).empty());
    }
    SUBCASE("undo can put a wager back")
    {
        REQUIRE(bets.change(p.id, 15, rules).empty());
        CHECK(bets.setWager(p.id, 10));
        CHECK(bets.find(p.id)->wager == 10);
        CHECK_FALSE(bets.setWager(99, 10));
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveOutcome: statistics name")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    const auto a = bets.place(Kind::PassLineRun, 0, 10, 0, rules);
    const auto b = bets.place(Kind::PlaceRun, 6, 10, 0, rules);
    REQUIRE(a.ok());
    REQUIRE(b.ok());
    CHECK(bets.remove(a.id, 0, rules).outcome.statsKey() == "PassLineRun");
    CHECK(bets.remove(b.id, 0, rules).outcome.statsKey() == "PlaceRun6");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveBets: a bet that reaches a tier and goes on is reported")
{
    const ProgressiveRules rules;
    ProgressiveBets bets;
    const auto p = bets.place(Kind::PassLineRun, 0, 10, 0, rules);
    REQUIRE(p.ok());

    std::vector<ProgressiveTierHit> hits;
    // Points 6, 5 and 8 made are the three counts of the lowest tier
    CHECK(bets.roll(roll(3, 3, 0), rules, &hits).empty());   // point 6
    CHECK(hits.empty());
    CHECK(bets.roll(roll(2, 4, 6), rules, &hits).empty());   // made, 1
    CHECK(bets.roll(roll(2, 3, 0), rules, &hits).empty());   // point 5
    CHECK(bets.roll(roll(1, 4, 5), rules, &hits).empty());   // made, 2
    CHECK(bets.roll(roll(4, 4, 0), rules, &hits).empty());   // point 8
    CHECK(hits.empty());
    CHECK(bets.roll(roll(3, 5, 8), rules, &hits).empty());   // made, 3
    REQUIRE(hits.size() == 1);
    CHECK(hits[0].kind  == Kind::PassLineRun);
    CHECK(hits[0].tier  == 1);
    CHECK(hits[0].count == 3);
    CHECK(hits[0].centi == 470);
}

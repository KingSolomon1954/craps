//----------------------------------------------------------------
// File: ProgressiveMessagesTest.cpp
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <craps/ProgressiveMessages.h>

using namespace Craps;
using Kind   = ProgressiveKind;
using Result = ProgressiveSettlement::Result;

namespace {

ProgressiveOutcome outcome(Kind kind, unsigned number, Result result,
                           unsigned count, Gen::Money wager, Gen::Money won)
{
    ProgressiveOutcome o;
    o.kind = kind;
    o.number = number;
    o.wager = wager;
    o.settlement.result = result;
    o.settlement.count = count;
    o.won = won;
    o.returned = result == Result::Lose ? 0 : wager + won;
    return o;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: label")
{
    CHECK(ProgressiveMessages::label(Kind::PassLineRun, 0) == "PassLine Run");
    CHECK(ProgressiveMessages::label(Kind::PlaceRun, 6) == "Place Run 6");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: placed")
{
    const auto m = ProgressiveMessages::placed("id1", "Alice",
                                               Kind::HardwayRun, 8, 25);
    CHECK(m.category == Ctrl::MessageCategory::Bet);
    CHECK(m.text() == "Alice bets $25 on Hardway Run 8");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: ended")
{
    SUBCASE("win")
    {
        const auto m = ProgressiveMessages::ended("id1", "Alice",
            outcome(Kind::PassLineRun, 0, Result::Win, 3, 10, 47), false);
        CHECK(m.text() == "Alice wins $47 on PassLine Run, count 3");
    }
    SUBCASE("lose")
    {
        const auto m = ProgressiveMessages::ended("id1", "Alice",
            outcome(Kind::PassLineRun, 0, Result::Lose, 2, 10, 0), false);
        CHECK(m.text() == "Alice loses $10 on PassLine Run, count 2");
    }
    SUBCASE("taken down with nothing")
    {
        const auto m = ProgressiveMessages::ended("id1", "Alice",
            outcome(Kind::NaturalRun, 0, Result::Return, 0, 10, 0), true);
        CHECK(m.text() == "Alice took down Natural Run");
    }
    SUBCASE("taken down with winnings")
    {
        const auto m = ProgressiveMessages::ended("id1", "Alice",
            outcome(Kind::NaturalRun, 0, Result::Win, 1, 10, 10), true);
        CHECK(m.text() == "Alice took down Natural Run and wins $10, count 1");
    }
    SUBCASE("royal")
    {
        auto o = outcome(Kind::PassLineRun, 0, Result::Win, 6, 10, 7100);
        o.settlement.royal = true;
        const auto m = ProgressiveMessages::ended("id1", "Alice", o, false);
        CHECK(m.text().find("royal") != std::string::npos);
    }
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: odds text")
{
    CHECK(ProgressiveMessages::oddsText(470)   == "4.7");
    CHECK(ProgressiveMessages::oddsText(1100)  == "11");
    CHECK(ProgressiveMessages::oddsText(29)    == "0.29");
    CHECK(ProgressiveMessages::oddsText(100)   == "1");
    CHECK(ProgressiveMessages::oddsText(1000000) == "10000");
    CHECK(ProgressiveMessages::oddsText(5)     == "0.05");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: ladder help uses the second tier")
{
    const auto lines = ProgressiveMessages::ladderHelp(
        ProgressiveLadder::standard(Kind::PassLineRun, 0));
    REQUIRE(lines.size() == 3);
    CHECK(lines[0].find("4:11 is read as") != std::string::npos);
    CHECK(lines[1].find("paid 11 to 1") != std::string::npos);
    CHECK(lines[2].find("royal 710") != std::string::npos);

    // No bonus, no third line
    CHECK(ProgressiveMessages::ladderHelp(
        ProgressiveLadder::standard(Kind::NaturalRun, 0)).size() == 2);
    CHECK(ProgressiveMessages::ladderHelp(ProgressiveLadder()).empty());
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: ladder text")
{
    CHECK(ProgressiveMessages::ladderText(
              ProgressiveLadder::standard(Kind::PassLineRun, 0)) ==
          "3:4.7 4:11 5:29 6:74 royal 710");
    CHECK(ProgressiveMessages::ladderText(
              ProgressiveLadder::standard(Kind::NaturalRun, 0)) ==
          "1:1 2:4.6 3:21 4:96");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: changed")
{
    const auto m = ProgressiveMessages::changed("id1", "Alice",
                                                Kind::PassLineRun, 0, 5, 10);
    CHECK(m.category == Ctrl::MessageCategory::Bet);
    CHECK(m.text() == "Alice changes PassLine Run from $5 to $10");
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveMessages: tier reached")
{
    const ProgressiveTierHit hit{Kind::PointRatchet, 0, 1, 3, 470};
    const auto m = ProgressiveMessages::tierReached("id1", "Alice", hit);
    CHECK(m.text() == "Alice Point Ratchet bet achieved a tier 1 payout (4.7 to 1)");
}

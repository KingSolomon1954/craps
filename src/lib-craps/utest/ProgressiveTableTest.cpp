//----------------------------------------------------------------
// File: ProgressiveTableTest.cpp
//
// Progressive bets through Player and CrapsTable: the money moves,
// the point rules are enforced, and the house is settled.
//----------------------------------------------------------------

#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>

using namespace Craps;
using Kind = ProgressiveKind;

namespace {

struct ProgressiveTableFixture
{
    TableConfig config;
    std::unique_ptr<Player>     p1;
    std::unique_ptr<CrapsTable> t;

    ProgressiveTableFixture()
    {
        config.maxSessions = 50;
        config.maxRecentRolls = 25;
        p1.reset(Player::createPlayer("uuid1"));
        t.reset(new CrapsTable("Table-1", config));
        REQUIRE(p1->joinTable(*t));
        t->setShooter(*p1);
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: placing takes the wager")
{
    const Gen::Money before = p1->getBalance();
    auto id = p1->makeProgressiveBet(Kind::NaturalRun, 0, 10);
    REQUIRE(id);
    CHECK(p1->getBalance() == before - 10);
    CHECK(p1->getNumProgressiveBets() == 1);
    CHECK(p1->getProgressiveAmountOnTable() == 10);

    // On the table, like the others
    CHECK(p1->getNumBetsOnTable() == 1);
    CHECK(t->getNumBetsOnTable() == 1);
    CHECK(t->getAmountOnTable() == 10);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: placement is refused")
{
    SUBCASE("wager under the minimum")
    {
        CHECK_FALSE(p1->makeProgressiveBet(Kind::NaturalRun, 0, 4));
    }
    SUBCASE("PassLineRun with a point on")
    {
        t->testRollDice(3, 3);                      // point 6
        REQUIRE(t->getPoint() == 6);
        const Gen::Money before = p1->getBalance();
        CHECK_FALSE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));
        CHECK(p1->getBalance() == before);
        CHECK(p1->getNumProgressiveBets() == 0);
        CHECK(p1->makeProgressiveBet(Kind::NaturalRun, 0, 10));   // allowed
    }
    SUBCASE("not enough money")
    {
        CHECK_FALSE(p1->makeProgressiveBet(Kind::NaturalRun, 0, 1000000));
    }
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: a winning PassLineRun is paid by the house")
{
    const Gen::Money start = p1->getBalance();
    const int houseStart = t->getBalance();
    REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));

    t->testRollDice(3, 3);   // point 6
    t->testRollDice(2, 4);   // made
    t->testRollDice(2, 3);   // point 5
    t->testRollDice(1, 4);   // made
    t->testRollDice(4, 4);   // point 8
    t->testRollDice(3, 5);   // made, three points
    CHECK(p1->getNumProgressiveBets() == 1);
    t->testRollDice(3, 3);   // point 6
    t->testRollDice(3, 4);   // seven-out ends it

    CHECK(p1->getNumProgressiveBets() == 0);
    CHECK(p1->getBalance() == start + 47);          // 4.7 to 1
    CHECK(t->getBalance() == houseStart - 47);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: a losing bet goes to the house")
{
    const Gen::Money start = p1->getBalance();
    const int houseStart = t->getBalance();
    REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));

    t->testRollDice(3, 3);   // point 6
    t->testRollDice(3, 4);   // seven-out with no point made

    CHECK(p1->getNumProgressiveBets() == 0);
    CHECK(p1->getBalance() == start - 10);
    CHECK(t->getBalance() == houseStart + 10);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: removal")
{
    const Gen::Money start = p1->getBalance();

    SUBCASE("an unstarted bet comes back whole")
    {
        auto id = p1->makeProgressiveBet(Kind::NaturalRun, 0, 10);
        REQUIRE(id);
        auto out = p1->removeProgressiveBet(*id);
        REQUIRE(out);
        CHECK(out->returned == 10);
        CHECK(p1->getBalance() == start);
        CHECK(p1->getNumProgressiveBets() == 0);
    }
    SUBCASE("PassLineRun is locked while a point is on")
    {
        auto id = p1->makeProgressiveBet(Kind::PassLineRun, 0, 10);
        REQUIRE(id);
        t->testRollDice(3, 3);   // point 6
        CHECK_FALSE(p1->removeProgressiveBet(*id));
        CHECK(p1->getNumProgressiveBets() == 1);
        CHECK(p1->getBalance() == start - 10);
    }
    SUBCASE("unknown bet")
    {
        CHECK_FALSE(p1->removeProgressiveBet(42));
    }
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: leaving the table returns the wagers")
{
    const Gen::Money start = p1->getBalance();
    REQUIRE(p1->makeProgressiveBet(Kind::NaturalRun, 0, 10));
    REQUIRE(p1->makeProgressiveBet(Kind::FieldRun, 0, 25));
    CHECK(p1->getBalance() == start - 35);
    REQUIRE(p1->leaveTable());
    CHECK(p1->getBalance() == start);
    CHECK(p1->getNumProgressiveBets() == 0);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: a loss is counted in the stats")
{
    REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));
    t->testRollDice(3, 3);   // point 6
    t->testRollDice(3, 4);   // seven-out with no point made

    // The player's last roll and session
    CHECK(p1->getLastRollStats().numBetsLose == 1);
    CHECK(p1->getLastRollStats().amountLose == 10);
    const auto& ps = p1->getCurrentStats().betStats;
    CHECK(ps.totNumLoseAllBets == 1);
    CHECK(ps.totAmtLoseAllBets == 10);
    CHECK(ps.byBet.at("PassLineRun").losses.count == 1);

    // The table's, from the house's side
    CHECK(t->getLastRollStats().numBetsWin == 1);
    CHECK(t->getLastRollStats().amountWin == 10);
    CHECK(t->getCurrentStats().betStats.totAmtLoseAllBets == 10);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: a win is counted in the stats")
{
    REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));
    t->testRollDice(3, 3);   // point 6
    t->testRollDice(2, 4);   // made
    t->testRollDice(2, 3);   // point 5
    t->testRollDice(1, 4);   // made
    t->testRollDice(4, 4);   // point 8
    t->testRollDice(3, 5);   // made, three points
    t->testRollDice(3, 3);   // point 6
    t->testRollDice(3, 4);   // seven-out ends it, paid 4.7 to 1

    const auto& ps = p1->getCurrentStats().betStats;
    REQUIRE(ps.totNumWinsAllBets == 1);
    CHECK(ps.totAmtWinsAllBets == 47);
    CHECK(ps.byBet.at("PassLineRun").wins.count == 1);
    CHECK(p1->getLastRollStats().numBetsWin == 1);
    CHECK(p1->getLastRollStats().amountWin == ps.totAmtWinsAllBets);
    CHECK(t->getLastRollStats().numBetsLose == 1);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: the same bet again replaces its wager until it is rolled")
{
    const Gen::Money start = p1->getBalance();
    auto id = p1->makeProgressiveBet(Kind::PassLineRun, 0, 10);
    REQUIRE(id);

    SUBCASE("a larger wager replaces it")
    {
        auto again = p1->makeProgressiveBet(Kind::PassLineRun, 0, 15);
        REQUIRE(again);
        CHECK(*again == *id);
        CHECK(p1->getNumProgressiveBets() == 1);
        CHECK(p1->getProgressiveAmountOnTable() == 15);
        CHECK(p1->getBalance() == start - 15);
    }
    SUBCASE("a smaller wager replaces it")
    {
        REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 5));
        CHECK(p1->getProgressiveAmountOnTable() == 5);
        CHECK(p1->getBalance() == start - 5);
    }
    SUBCASE("the same wager changes nothing")
    {
        REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 10));
        CHECK(p1->getProgressiveAmountOnTable() == 10);
        CHECK(p1->getBalance() == start - 10);
    }
    SUBCASE("the new wager has to be allowed")
    {
        CHECK_FALSE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 4));
        CHECK(p1->getProgressiveAmountOnTable() == 10);
        CHECK(p1->getBalance() == start - 10);
    }
    SUBCASE("undo puts the wager back")
    {
        Gen::ErrorPass ep;
        REQUIRE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 15));
        CHECK(p1->restoreProgressiveWager(*id, 10, ep) == Gen::ReturnCode::Success);
        CHECK(p1->getProgressiveAmountOnTable() == 10);
        CHECK(p1->getBalance() == start - 10);
    }
    SUBCASE("a roll fixes it")
    {
        t->testRollDice(3, 3);      // point 6; the bet goes on
        REQUIRE(p1->getNumProgressiveBets() == 1);
        CHECK_FALSE(p1->makeProgressiveBet(Kind::PassLineRun, 0, 15));
        CHECK(p1->getProgressiveAmountOnTable() == 10);
        Gen::ErrorPass ep;
        CHECK(p1->restoreProgressiveWager(*id, 5, ep) == Gen::ReturnCode::Fail);
        CHECK(p1->getProgressiveAmountOnTable() == 10);
    }
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(ProgressiveTableFixture, "Progressive: they are bets on the table")
{
    REQUIRE(p1->makeProgressiveBet(Kind::NaturalRun, 0, 10));
    REQUIRE(p1->makeProgressiveBet(Kind::FieldRun, 0, 25));
    CHECK(p1->getNumBetsOnTable() == 2);
    CHECK(p1->getAmountOnTable() == 35);
    CHECK(t->getNumBetsOnTable() == 2);
    CHECK(t->getAmountOnTable() == 35);

    REQUIRE(p1->makeOrChangeBet(BetName::PassLine, 100, 0));
    CHECK(p1->getNumBetsOnTable() == 3);
    CHECK(p1->getAmountOnTable() == 135);
}

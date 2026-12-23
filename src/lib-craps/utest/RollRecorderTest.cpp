//----------------------------------------------------------------
//
// File: RollRecorderTest.cpp
//
// RollRecorder and PointRecorder, alone and as a CrapsTable keeps them.
//
//----------------------------------------------------------------

#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/PointRecorder.h>
#include <craps/RollRecorder.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>

using namespace Craps;

//----------------------------------------------------------------

TEST_CASE("RollRecorder: newest first, flags land on the newest roll")
{
    RollRecorder log;
    log.markSevenOut();                 // Nothing yet: must not crash
    CHECK(log.records().empty());
    CHECK(log.newest() == 0);

    log.add(1, 3, 4);
    log.add(2, 2, 2);
    log.markPoint();
    REQUIRE(log.records().size() == 2);
    CHECK(log.records()[0].d1 == 2);
    CHECK(log.records()[0].number == 2);
    CHECK(log.records()[0].point);
    CHECK_FALSE(log.records()[1].point);
    CHECK(log.newest() == 2);

    log.markSevenOut();
    log.markPassLineWinner();
    CHECK(log.records()[0].sevenOut);
    CHECK(log.records()[0].passLineWinner);
    CHECK_FALSE(log.records()[1].sevenOut);
}

//----------------------------------------------------------------

TEST_CASE("RollRecorder: upTo hides the rolls after the one shown")
{
    RollRecorder log;
    for (unsigned n = 1; n <= 5; n++) log.add(n, 1, 2);

    const auto some = log.upTo(3);
    REQUIRE(some.size() == 3);
    CHECK(some[0].number == 3);        // Still newest first
    CHECK(some[2].number == 1);
    CHECK(log.upTo(0).empty());
    CHECK(log.upTo(99).size() == 5);
}

//----------------------------------------------------------------

TEST_CASE("RollRecorder: keeps only the most recent Capacity rolls")
{
    RollRecorder log;
    for (unsigned n = 1; n <= RollRecorder::Capacity + 7; n++)
        log.add(n, 3, 4);
    CHECK(log.records().size() == RollRecorder::Capacity);
    CHECK(log.records().front().number == RollRecorder::Capacity + 7);
    CHECK(log.records().back().number == 8);
    log.clear();
    CHECK(log.records().empty());
}

//----------------------------------------------------------------

TEST_CASE("PointRecorder: a cycle is the rolls after the point up to the decision")
{
    PointRecorder log;

    log.onRoll();                     // The point roll: no cycle yet
    log.onPointEstablished(8);
    log.onRoll();
    log.onRoll();
    log.onRoll();
    log.onSevenOut(4);

    log.onRoll();                     // A come-out roll
    log.onPointEstablished(4);
    log.onRoll();                     // Made on the very next roll
    log.onPassLineWinner(6);

    REQUIRE(log.entries().size() == 2);
    CHECK(log.entries()[0].point   == 4);       // Newest first
    CHECK(log.entries()[0].span    == 1);
    CHECK(log.entries()[0].winner);
    CHECK(log.entries()[0].endRoll == 6);
    CHECK(log.entries()[1].point   == 8);
    CHECK(log.entries()[1].span    == 3);
    CHECK_FALSE(log.entries()[1].winner);
    CHECK(log.entries()[1].endRoll == 4);

    CHECK(log.upTo(5).size() == 1);   // The second cycle ended on roll 6
    CHECK(log.upTo(5)[0].point == 8);
    CHECK(log.upTo(3).empty());
}

//----------------------------------------------------------------

TEST_CASE("PointRecorder: a decision with no point on is ignored")
{
    PointRecorder log;
    log.onSevenOut(1);                // The point was set before we began
    log.onPassLineWinner(2);
    CHECK(log.entries().empty());

    log.onPointEstablished(6);
    log.onRoll();
    log.onSevenOut(3);
    log.onSevenOut(4);                // Only the first one ends it
    CHECK(log.entries().size() == 1);

    log.onPointEstablished(5);        // Cleared mid cycle: not recorded
    log.onRoll();
    log.clear();
    log.onSevenOut(5);
    CHECK(log.entries().empty());
}

//----------------------------------------------------------------

TEST_CASE("PointRecorder: keeps only the last Capacity cycles")
{
    PointRecorder log;
    for (unsigned i = 1; i <= PointRecorder::Capacity + 5; i++)
    {
        log.onPointEstablished(6);
        log.onRoll();
        log.onSevenOut(i);
    }
    CHECK(log.entries().size() == PointRecorder::Capacity);
    CHECK(log.entries().front().endRoll == PointRecorder::Capacity + 5);
    CHECK(log.entries().back().endRoll  == 6);
}

//----------------------------------------------------------------

namespace {

struct RecorderTableFixture
{
    TableConfig config;
    std::unique_ptr<Player>     p1;
    std::unique_ptr<CrapsTable> t;

    RecorderTableFixture()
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

TEST_CASE_FIXTURE(RecorderTableFixture, "CrapsTable: records its rolls and point cycles")
{
    t->testRollDice(4, 4);   // 8, a point
    t->testRollDice(2, 3);   // 5
    t->testRollDice(3, 5);   // 8, the point is made
    t->testRollDice(1, 3);   // 4, a point
    t->testRollDice(3, 4);   // 7, seven out

    const auto& rolls = t->getRollRecorder().records();
    REQUIRE(rolls.size() == 5);
    CHECK(rolls[0].sevenOut);
    CHECK(rolls[1].point);
    CHECK(rolls[2].passLineWinner);
    CHECK_FALSE(rolls[3].point);
    CHECK(rolls[4].point);
    CHECK(rolls[0].number > rolls[1].number);
    CHECK(rolls[4].d1 == 4);

    const auto& points = t->getPointRecorder().entries();
    REQUIRE(points.size() == 2);
    CHECK(points[0].point  == 4);
    CHECK(points[0].span   == 1);
    CHECK_FALSE(points[0].winner);
    CHECK(points[0].endRoll == rolls[0].number);
    CHECK(points[1].point  == 8);
    CHECK(points[1].span   == 2);
    CHECK(points[1].winner);
    CHECK(points[1].endRoll == rolls[2].number);

    // The viewer has only seen up to the made point: the seven out waits
    const unsigned shown = rolls[2].number;
    CHECK(t->getRollRecorder().upTo(shown).size()  == 3);
    CHECK(t->getPointRecorder().upTo(shown).size() == 1);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(RecorderTableFixture, "CrapsTable: a new session starts the logs over")
{
    t->testRollDice(4, 4);
    t->testRollDice(3, 4);
    REQUIRE(t->getPointRecorder().entries().size() == 1);

    t->resetStats();
    CHECK(t->getRollRecorder().records().empty());
    CHECK(t->getPointRecorder().entries().empty());
}

//----------------------------------------------------------------

TEST_CASE("CrapsTable: each table keeps its own logs")
{
    TableConfig config;
    config.maxSessions = 50;
    config.maxRecentRolls = 25;
    std::unique_ptr<Player> p(Player::createPlayer("uuid1"));
    CrapsTable a("Table-1", config);
    CrapsTable b("Table-2", config);
    REQUIRE(p->joinTable(a));
    a.setShooter(*p);

    a.testRollDice(4, 4);
    CHECK(a.getRollRecorder().records().size() == 1);
    CHECK(b.getRollRecorder().records().empty());
}

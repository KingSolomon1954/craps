//----------------------------------------------------------------
//
// File: MoneyRecorderTest.cpp
//
//----------------------------------------------------------------

#include <controller/core/MoneyRecorder.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>
#include <string>

namespace {

struct MoneyFixture
{
    MoneyFixture() : table(makeTable("Table-1"))
    {
        player.reset(Craps::Player::createPlayer("money-player"));
        other.reset(Craps::Player::createPlayer("money-other"));
        REQUIRE(player->joinTable(*table));
    }

    std::unique_ptr<Craps::CrapsTable> table;
    std::unique_ptr<Craps::Player>     player;
    std::unique_ptr<Craps::Player>     other;
    Ctrl::MoneyRecorder                recorder;

    static std::unique_ptr<Craps::CrapsTable> makeTable(const std::string& name)
    {
        Craps::TableConfig config;
        config.maxSessions    = 50;
        config.maxRecentRolls = 25;
        return std::make_unique<Craps::CrapsTable>(name, config);
    }

    void roll(Craps::CrapsTable& on, unsigned d1, unsigned d2)
    {
        const unsigned point = on.getPoint();
        on.testRollDice(d1, d2);
        recorder.record(on, point);
    }

    const Ctrl::MoneyTrail::Line& lineOf(const Craps::Player& who) const
    {
        return recorder.trail().players.at(who.getPlayerId());
    }
};

using Line = Ctrl::MoneyTrail::Line;

} // namespace

//----------------------------------------------------------------

TEST_CASE_FIXTURE(MoneyFixture, "MoneyRecorder:only decided bets count")
{
    REQUIRE(player->makeOrChangeBet(BetName::PassLine, 100, 0));
    roll(*table, 2, 2);                                     // The point is 4
    CHECK((lineOf(*player) == Line{0}));                    // Still on the table
    roll(*table, 3, 4);
    CHECK((lineOf(*player) == Line{0, -100}));
    CHECK((recorder.trail().house == Line{0, 100}));

    const auto& rolls = recorder.trail().rolls;
    REQUIRE(rolls.size() == 2);
    CHECK(rolls[0].number == 1);
    CHECK(rolls[0].total  == 4);
    CHECK(rolls[0].point  == 0);
    CHECK_FALSE(rolls[0].sevenOut);
    CHECK(rolls[1].point  == 4);
    CHECK(rolls[1].sevenOut);

    roll(*table, 3, 4);                                     // On the come out roll
    CHECK_FALSE(recorder.trail().rolls.back().sevenOut);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(MoneyFixture, "MoneyRecorder:joining late and leaving early")
{
    roll(*table, 1, 2);
    REQUIRE(other->joinTable(*table));
    REQUIRE(other->makeOrChangeBet(BetName::Field, 10, 0));
    roll(*table, 1, 2);
    CHECK((lineOf(*other) == Line{std::nullopt, 10}));

    REQUIRE(other->leaveTable());
    roll(*table, 1, 2);
    CHECK((lineOf(*other)  == Line{std::nullopt, 10, std::nullopt}));
    CHECK((lineOf(*player) == Line{0, 0, 0}));
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(MoneyFixture, "MoneyRecorder:another table starts afresh")
{
    roll(*table, 1, 2);
    REQUIRE(player->leaveTable());
    const auto next = makeTable("Table-2");
    REQUIRE(player->joinTable(*next));
    roll(*next, 1, 2);
    CHECK(recorder.trail().rolls.size() == 1);
    CHECK(recorder.trail().players.size() == 1);
}

//----------------------------------------------------------------

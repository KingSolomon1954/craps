//----------------------------------------------------------------
//
// File: ShownTableTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownTable.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>
#include <string>
#include <vector>

//----------------------------------------------------------------

TEST_CASE("ShownTable:is a copy of the table")
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    const std::unique_ptr<Craps::Player> p1(Craps::Player::createPlayer("Ivy"));
    const std::unique_ptr<Craps::Player> p2(Craps::Player::createPlayer("Dutch"));
    Craps::CrapsTable table("Table-1", config);
    REQUIRE(p1->joinTable(table));
    REQUIRE(p2->joinTable(table));
    table.setShooter(*p2);
    REQUIRE(p1->makeOrChangeBet(BetName::PassLine, 10, 0));

    const Gui::ShownTable before = Gui::copyTable(table, p1->getPlayerId());
    CHECK(before.name    == table.getTableName());
    CHECK(before.minBet  == table.getMinLineBet());
    CHECK(before.maxBet  == table.getMaxLineBet());
    CHECK(before.maxOdds == table.getMaxOdds());
    CHECK(before.point   == 0);
    CHECK(before.field[12].pays == table.getTableRules().fieldPayouts[12].numerator);
    CHECK(before.field[12].to   == table.getTableRules().fieldPayouts[12].denominator);
    CHECK(before.field[7].to    == 0);

    REQUIRE(before.seats[1]);
    REQUIRE(before.seats[2]);
    const Gui::ShownPlayer& ivy = *before.seats[1];
    CHECK(ivy.name    == "Ivy");
    CHECK(ivy.balance == p1->getBalance());
    CHECK(ivy.net     == p1->getSessionNet());
    CHECK(ivy.numBets == 1);
    CHECK(ivy.onTable == 10);
    CHECK(ivy.isUser);
    CHECK_FALSE(ivy.isShooter);
    CHECK(before.seats[2]->isShooter);
    CHECK_FALSE(before.seats[2]->isUser);

    // A roll changes the table, and only a new copy knows
    table.testRollDice(4, 2);
    CHECK(before.point == 0);
    const Gui::ShownTable after = Gui::copyTable(table, p1->getPlayerId());
    CHECK(after.point == 6);
    CHECK(after.die1  == 4);
    CHECK(after.die2  == 2);

    using What = Gui::ShownRoll::What;
    REQUIRE(after.history.size() == 1);
    CHECK(after.history[0].what == What::Point);

    // The seven out, seen from the house
    REQUIRE(p1->makeProgressiveBet(Craps::ProgressiveKind::NaturalRun, 0, 5));
    const Gui::ShownTable during = Gui::copyTable(table, p1->getPlayerId());
    CHECK(during.seats[1]->numProgressive == 1);
    CHECK(during.seats[1]->progressive    == 5);
    CHECK(during.seats[1]->numBets        == 2);
    CHECK(during.house.numBets            == 2);
    CHECK(during.house.onTable            == 15);

    table.testRollDice(3, 4);
    const Gui::ShownTable end = Gui::copyTable(table, p1->getPlayerId());
    REQUIRE(end.history.size() == 2);
    CHECK(end.history[0].what == What::SevenOut);  // Newest first
    CHECK(end.history[1].what == What::Point);
    CHECK(end.house.won   >= 1);
    CHECK(end.seats[1]->won      == 0);
    CHECK(end.seats[1]->lost     == 1);
    CHECK(end.seats[1]->lastWon  == 0);
    CHECK(end.seats[1]->lastLost == 10);
    // The seven keeps the Natural Run going, so its wager is still out
    CHECK(end.seats[1]->onTable == 5);
    CHECK(end.house.net == -(end.seats[1]->net +
                             static_cast<int>(end.seats[1]->onTable)));
    CHECK(end.house.net   >= 10);
    CHECK(end.house.lastIn >= 10);
}

//----------------------------------------------------------------

TEST_CASE("ShownTable:the user is lower left and the rest follow around")
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    std::vector<std::unique_ptr<Craps::Player>> players;
    Craps::CrapsTable table("Table-1", config);
    auto join = [&](const char* name)
    {
        players.emplace_back(Craps::Player::createPlayer(name));
        REQUIRE(players.back()->joinTable(table));
    };
    auto seats = [&](std::size_t user)
    {
        std::string s;
        for (const auto& seat : Gui::copyTable(table, players[user]->getPlayerId()).seats)
        {
            s += seat ? seat->name : "-";
        }
        return s;
    };

    for (const char* name : {"A", "B", "C", "D"}) join(name);
    CHECK(seats(0) == "-ABCD-");
    CHECK(seats(2) == "-CDAB-");
    join("E");
    join("F");
    CHECK(seats(0) == "FABCDE");
    CHECK(seats(3) == "CDEFAB");

    // Nobody at the table is the user
    CHECK(Gui::copyTable(table, "none").seats[1]->name == "A");
}

//----------------------------------------------------------------

TEST_CASE("ShownTable:has every bet where it is on the felt")
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    const std::unique_ptr<Craps::Player> player(Craps::Player::createPlayer("Ivy"));
    Craps::CrapsTable table("Table-1", config);
    REQUIRE(player->joinTable(table));

    auto shown = [&](BetName name) -> std::vector<Gui::ShownBet>
    {
        std::vector<Gui::ShownBet> found;
        for (const Gui::ShownBet& bet :
             Gui::copyTable(table, player->getPlayerId()).seats[1]->bets)
        {
            if (bet.name == name) found.push_back(bet);
        }
        return found;
    };

    REQUIRE(player->makeOrChangeBet(BetName::PassLine, 10, 0));
    REQUIRE(player->makeOrChangeBet(BetName::Hardway,   5, 8));
    REQUIRE(shown(BetName::PassLine).size() == 1);
    CHECK(shown(BetName::PassLine)[0].amount == 10);
    CHECK(shown(BetName::PassLine)[0].odds   == 0);
    REQUIRE(shown(BetName::Hardway).size() == 1);
    CHECK(shown(BetName::Hardway)[0].number == 8);

    // With a point the bet stays on its line, and takes odds
    table.testRollDice(4, 2);
    const Craps::BetPtr line = player->findBet(BetName::PassLine, 6);
    REQUIRE(line);
    REQUIRE(player->setOddsAmount(line, 20));
    REQUIRE(shown(BetName::PassLine).size() == 1);
    CHECK(shown(BetName::PassLine)[0].number == 0);
    CHECK(shown(BetName::PassLine)[0].odds   == 20);

    // A Come bet moves to its number
    REQUIRE(player->makeOrChangeBet(BetName::Come, 15, 0));
    REQUIRE(shown(BetName::Come).size() == 1);
    CHECK(shown(BetName::Come)[0].number == 0);
    table.testRollDice(5, 4);
    REQUIRE(shown(BetName::Come).size() == 1);
    CHECK(shown(BetName::Come)[0].number == 9);
    CHECK(shown(BetName::Come)[0].amount == 15);

    // Seven out takes them all
    table.testRollDice(3, 4);
    CHECK(Gui::copyTable(table, player->getPlayerId()).seats[1]->bets.empty());
}

//----------------------------------------------------------------

TEST_CASE("ShownTable:has the progressive bets and what they pay")
{
    using Craps::ProgressiveKind;
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    const std::unique_ptr<Craps::Player> p1(Craps::Player::createPlayer("Ivy"));
    Craps::CrapsTable table("Table-1", config);
    REQUIRE(p1->joinTable(table));
    REQUIRE(p1->makeProgressiveBet(ProgressiveKind::DontPassRun, 0, 10));
    REQUIRE(p1->makeProgressiveBet(ProgressiveKind::FieldRun, 0, 5));

    const Gui::ShownTable before = Gui::copyTable(table, p1->getPlayerId());
    CHECK(before.ladders.size() == 9 + 6 + 6 + 4 + 4);
    for (const Gui::ShownLadder& ladder : before.ladders)
    {
        CHECK_FALSE(ladder.tiers.empty());
        CHECK(ladder.offComeOut == (ladder.kind == ProgressiveKind::PlaceRun ||
                                    ladder.kind == ProgressiveKind::DontPlaceRun));
    }
    REQUIRE(before.seats[1]->progressives.size() == 2);
    const Gui::ShownProgressive& fresh = before.seats[1]->progressives[0];
    CHECK(fresh.kind      == ProgressiveKind::DontPassRun);
    CHECK(fresh.wager     == 10);
    CHECK(fresh.count     == 0);
    CHECK(fresh.paysNow   == 0);
    CHECK(fresh.nextCount == 3);
    CHECK(fresh.nextPays  == 70);
    CHECK(fresh.bonus     == 15000);

    auto sevenOut = [&](unsigned d1, unsigned d2)
    {
        table.testRollDice(d1, d2);
        table.testRollDice(3, 4);
    };
    sevenOut(1, 3);
    sevenOut(1, 4);
    sevenOut(1, 5);
    const auto three = Gui::copyTable(table, p1->getPlayerId()).seats[1]->progressives[0];
    CHECK(three.hits      == std::vector<unsigned>{4, 5, 6});
    CHECK(three.paysNow   == 70);
    CHECK(three.winsNow   == 7);
    CHECK(three.nextCount == 4);

    // The bonus is more than all the counts after it
    sevenOut(2, 6);
    sevenOut(3, 6);
    sevenOut(4, 6);
    const auto royal = Gui::copyTable(table, p1->getPlayerId()).seats[1]->progressives[0];
    CHECK(royal.count     == 6);
    CHECK(royal.paysNow   == 15000);
    CHECK(royal.nextCount == 0);
    CHECK(royal.bonus     == 0);
}

//----------------------------------------------------------------

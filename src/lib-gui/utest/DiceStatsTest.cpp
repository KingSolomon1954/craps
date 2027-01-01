//----------------------------------------------------------------
//
// File: DiceStatsTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/DiceStats.h>
#include <gui/table/RollHistory.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>
#include <string>

namespace Stats = Gui::DiceStats;
using Gui::ShownTable;
using Lines = std::vector<std::string>;

//----------------------------------------------------------------

TEST_CASE("DiceStats:the table's dice are copied")
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    const std::unique_ptr<Craps::Player> ivy(Craps::Player::createPlayer("Ivy"));
    Craps::CrapsTable table("Table-1", config);
    REQUIRE(ivy->joinTable(table));
    table.setShooter(*ivy);
    table.testRollDice(6, 5);
    table.testRollDice(4, 4);                 // The point is 8, the hard way
    table.testRollDice(5, 1);
    table.testRollDice(6, 2);                 // Made
    table.testRollDice(2, 2);
    table.testRollDice(3, 4);                 // Seven out

    const ShownTable shown = Gui::copyTable(table, ivy->getPlayerId());
    CHECK(shown.dice.rolls == 6);
    CHECK(shown.dice.hands == 1);
    CHECK(shown.dice.made  == 1);
    CHECK(shown.dice.all[8]     == 2);
    CHECK(shown.dice.pointOn[8] == 1);
    CHECK(shown.dice.pointOn[4] == 0);        // It set the point
    CHECK(shown.dice.pointOn[7] == 1);
    CHECK(shown.dice.since[7]   == 0);
    CHECK(shown.dice.since[8]   == 2);
    CHECK(shown.dice.since[12]  == 6);
    CHECK(shown.dice.hardways[8].made   == 1);
    CHECK(shown.dice.hardways[8].easy   == 1);
    CHECK(shown.dice.hardways[8].sevens == 1);
    CHECK(shown.dice.hardways[6].easy   == 1);
    CHECK(shown.diceAllTime.rolls  == 6);     // With this session
    CHECK(shown.diceAllTime.all[8] == 2);
}

//----------------------------------------------------------------

TEST_CASE("DiceStats:the tips have the exact numbers")
{
    ShownTable table;
    table.dice.rolls    = 72;
    table.dice.all[8]   = 9;
    table.dice.all[7]   = 63;
    table.dice.since[8] = 1;
    table.dice.pointOn[8]  = 1;
    table.dice.hardways[8] = {1, 4, 6};
    const sf::Vector2f eight = Stats::column(8).getCenter();
    CHECK(Stats::tipAt(table, {}, eight) == Lines{
        "Total for 8", "9 of 72 rolls, 12.50%", "Expected 10.0, 13.89%",
        "5 ways in 36", "Last rolled 1 roll ago"});
    CHECK(Stats::tipAt(table, {}, Stats::column(7).getCenter()).back() ==
          "It was the last roll");
    CHECK(Stats::tipAt(table, {}, Stats::column(2).getCenter()).back() == "Not rolled yet");
    CHECK(Stats::tipAt(table, {.pointOn = true}, eight) == Lines{
        "Total for 8", "1 of 1 roll, 100.00%", "Expected 0.1, 13.89%", "5 ways in 36"});
    CHECK(Stats::tipAt(table, {.allTime = true}, eight)[1] == "0 of 0 rolls, 0.00%");
    CHECK(Stats::tipAt(table, {}, {640.0f, 600.0f}) == Lines{
        "Hard 8", "Made 1 of 11 times, 9.09%", "Expected 1.0, 9.09%",
        "1 way to win, 10 to lose"});
    CHECK(Stats::tipAt(table, {}, {5.0f, 5.0f}).empty());

    unsigned ways = 0;
    for (unsigned total = 2; total <= 12; ++total) ways += Stats::waysToRoll(total);
    CHECK(ways == 36);
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the dice window has two switches")
{
    using What = Gui::TableAction::What;
    Gui::BetMaker maker(Gui::TableStyle::royalBlue());
    const ShownTable table;
    const auto openStats = [&]
    {
        maker.pressRight(table, Gui::rollHistoryArea().getCenter());
        (void) maker.key(table, 's');
    };
    (void) maker.key(table, 'a');                       // Not open yet
    CHECK(maker.diceView() == Stats::View{});
    openStats();
    REQUIRE(maker.diceStatsWindow().isOpen());
    (void) maker.key(table, 'a');
    (void) maker.key(table, 'o');
    CHECK(maker.diceView() == Stats::View{true, true});
    CHECK(maker.key(table, 'r').what == What::Roll);

    const auto at = [&](float x)
    {
        return maker.diceStatsWindow().area().position + sf::Vector2f{x, 69.0f};
    };
    (void) maker.press(table, at(240.0f));              // All time already
    CHECK(maker.diceView() == Stats::View{true, true});
    (void) maker.press(table, at(100.0f));
    CHECK(maker.diceView() == Stats::View{false, true});
    (void) maker.press(table, at(900.0f));
    CHECK(maker.diceView() == Stats::View{});

    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    (void) maker.key(table, 'o');                       // Not the front one now
    (void) maker.key(table, 't');
    CHECK(maker.onPayouts());
    CHECK(maker.diceView() == Stats::View{});
}

//----------------------------------------------------------------

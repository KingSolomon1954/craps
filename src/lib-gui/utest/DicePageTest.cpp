//----------------------------------------------------------------
//
// File: DicePageTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownDice.h>
#include <gui/stats/DicePage.h>
#include <gui/stats/StreaksPage.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>
#include <string>

namespace Page = Gui::DicePage;
using Gui::ShownDice;
using Lines = std::vector<std::string>;

//----------------------------------------------------------------

TEST_CASE("ShownDice:the table's dice are copied")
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

    const Craps::RollStats& stats = table.getCurrentStats().rollStats;
    const ShownDice shown = Gui::diceOf(stats, &stats);
    CHECK(shown.rolls == 6);
    CHECK(shown.hands == 1);
    CHECK(shown.made  == 1);
    CHECK(shown.all[8]     == 2);
    CHECK(shown.pointOn[8] == 1);
    CHECK(shown.pointOn[4] == 0);        // It set the point
    CHECK(shown.pointOn[7] == 1);
    CHECK(*shown.waits[7].now  == 0);
    CHECK(*shown.waits[8].now  == 2);
    CHECK(*shown.waits[12].now == 6);
    CHECK(shown.hardways[8].made   == 1);
    CHECK(shown.hardways[8].easy   == 1);
    CHECK(shown.hardways[8].sevens == 1);
    CHECK(shown.hardways[6].easy   == 1);
    CHECK(shown.comeOuts == 3);
    CHECK(shown.naturals == 1);
    CHECK(shown.points[8].set  == 1);
    CHECK(shown.points[8].made == 1);
    CHECK(shown.points[4].lost == 1);
    CHECK(shown.handRolls.longest  == 6);
    CHECK(*shown.handRolls.now     == 0);     // The hand is over
    CHECK(shown.handPoints.longest == 1);
    CHECK_FALSE(Gui::diceOf(stats, nullptr).waits[7].now);
}

//----------------------------------------------------------------

TEST_CASE("ShownDice:the longest to expect from fair dice")
{
    CHECK(Gui::usualRun(0, 0.5) == 0.0);
    CHECK(Gui::usualRun(1, 0.5) == doctest::Approx(0.5));
    // About 6 heads in a row in 100 tosses, and 9.3 in 1000
    CHECK(Gui::usualRun(100,  0.5) == doctest::Approx(5.99).epsilon(0.03));
    CHECK(Gui::usualRun(1000, 0.5) == doctest::Approx(9.30).epsilon(0.02));
    // One hand is 8.5255 rolls on average, and the longest of one is that hand
    Craps::RollStats stats;
    stats.numRolls = 1;
    CHECK(Gui::diceOf(stats, nullptr).handRolls.usual == doctest::Approx(8.5255).epsilon(0.001));
    unsigned ways = 0;
    for (unsigned total = 2; total <= 12; ++total) ways += Gui::waysToRoll(total);
    CHECK(ways == 36);
}

//----------------------------------------------------------------

TEST_CASE("DicePage:the tips have the exact numbers")
{
    ShownDice dice;
    dice.rolls       = 72;
    dice.all[8]      = 9;
    dice.all[7]      = 63;
    dice.pointOn[8]  = 1;
    dice.hardways[8] = {1, 4, 6};
    dice.waits[8]    = {.longest = 30, .now = 1, .usual = 24.04};
    const sf::Vector2f eight = Page::countArea(8).getCenter();
    CHECK(Page::tipAt(dice, false, eight) == Lines{
        "Total for 8", "9 of 72 rolls, 12.50%", "Expected 10.0, 13.89%", "5 ways in 36"});
    CHECK(Page::tipAt(dice, true, eight) == Lines{
        "Total for 8", "1 of 1 roll, 100.00%", "Expected 0.1, 13.89%", "5 ways in 36"});
    CHECK(Page::tipAt(dice, false, Page::waitArea(8).getCenter()) == Lines{
        "Waiting for 8", "Longest 30 rolls", "Usual for fair dice 24.0", "Now 1 roll"});
    CHECK(Page::tipAt(dice, false, Page::hardArea(8).getCenter()) == Lines{
        "Hard 8", "Made 1 of 11 times, 9.09%", "Expected 1.0, 9.09%",
        "Lost to 4 easy ones and 6 sevens", "1 way to win, 10 to lose"});
    CHECK(Page::tipAt(dice, false, {5.0f, 5.0f}).empty());
    CHECK(Page::example(dice) == "For example: the longest wait for an 8 was 30 rolls. "
                                 "It has now been 1 roll since the last one.");
}

//----------------------------------------------------------------

TEST_CASE("StreaksPage:the tips")
{
    ShownDice dice;
    dice.handRolls = {.longest = 31, .now = 4, .usual = 28.6};
    dice.inRow[6]  = {.longest = 1, .usual = 2.5};
    dice.bets      = {{.name = BetName::PassLine, .won = false,
                       .streak = {.longest = 5, .now = 0, .usual = 4.2}}};
    namespace Streaks = Gui::StreaksPage;
    CHECK(Streaks::tipAt(dice, Streaks::shooterArea(0).getCenter()) == Lines{
        "Rolls by one shooter", "Longest 31 rolls", "Usual for fair dice 28.6", "Now 4 rolls"});
    CHECK(Streaks::tipAt(dice, Streaks::betArea(0).getCenter()) == Lines{
        "Pass Line lost in a row", "Longest 5 times", "Usual for fair dice 4.2", "Now 0 times"});
    CHECK(Streaks::tipAt(dice, Streaks::numberArea(6).getCenter()) == Lines{
        "6 in a row", "Longest 1 time", "Usual for fair dice 2.5"});
}

//----------------------------------------------------------------

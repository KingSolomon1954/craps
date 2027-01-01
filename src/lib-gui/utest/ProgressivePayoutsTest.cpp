//----------------------------------------------------------------
//
// File: ProgressivePayoutsTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/ProgressivePayouts.h>
#include <craps/CrapsTable.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <algorithm>

using Craps::ProgressiveKind;
using Gui::ShownTable;
using Pays = std::vector<std::string>;

//----------------------------------------------------------------

TEST_CASE("ProgressivePayouts:numbers that pay the same share a line")
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    const ShownTable table = Gui::copyTable(Craps::CrapsTable("Table-1", config), "");
    const auto rows = Gui::payoutRows(table);
    CHECK(rows.size() == 9 + 3 + 3 + 2 + 2);

    const auto find = [&](const std::string& name)
    {
        const auto row = std::ranges::find(rows, name, &Gui::PayoutRow::name);
        REQUIRE(row != rows.end());
        return *row;
    };
    CHECK(find("PassLine Run").pays         == Pays{"", "", "4.7", "11", "29", "74"});
    CHECK(find("PassLine Run").bonus        == "710");
    CHECK(find("Place Run 6 and 8").pays    == Pays{"0.29", "0.94", "2.3", "5.5"});
    CHECK(find("Place Run 6 and 8").bonus.empty());
    CHECK(find("Hardway Run 4 and 10").pays == Pays{"2.6", "25", "250"});
}

//----------------------------------------------------------------

TEST_CASE("ProgressivePayouts:a table with its own payouts")
{
    ShownTable table;
    table.ladders =
    {
        {.kind = ProgressiveKind::PlaceRun, .number = 4, .tiers = {{2, 100}, {4, 300}}},
        {.kind = ProgressiveKind::PlaceRun, .number = 5, .tiers = {{2, 100}, {4, 300}}},
        {.kind = ProgressiveKind::PlaceRun, .number = 6, .tiers = {{2, 100}, {4, 250}}},
        {.kind = ProgressiveKind::PlaceRun, .number = 8, .tiers = {{2, 100}, {4, 300}}},
        {.kind = ProgressiveKind::FieldRun, .number = 0, .tiers = {}}
    };
    const auto rows = Gui::payoutRows(table);
    REQUIRE(rows.size() == 2);
    CHECK(rows[0].name == "Place Run 4, 5 and 8");
    CHECK(rows[0].pays == Pays{"", "1", "1", "3"});       // 3 pays like 2
    CHECK(rows[1].name == "Place Run 6");
}

//----------------------------------------------------------------

TEST_CASE("ProgressivePayouts:the button and t change the page")
{
    using What = Gui::TableAction::What;
    Gui::BetMaker maker(Gui::TableStyle::royalBlue());
    ShownTable    table;
    table.ladders = {{.kind = ProgressiveKind::FieldRun, .tiers = {{3, 310}}}};
    table.offers  = {{.progressive = ProgressiveKind::FieldRun, .minimum = 5,
                      .maximum = 99, .lastFill = 5}};
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 500};
    const sf::Vector2f corner = maker.progressiveWindow().area().position;
    const sf::Vector2f button = corner + Gui::payoutsButton().getCenter();
    const sf::Vector2f box    = corner +
        Gui::ProgressiveLayout(table).rows()[0].box(0).getCenter();

    (void) maker.key(table, 't');                          // Not without the window
    CHECK_FALSE(maker.onPayouts());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    CHECK(maker.press(table, box).what == What::Bet);

    (void) maker.press(table, button);
    CHECK(maker.onPayouts());
    CHECK(maker.press(table, box).what == What::Nothing);  // No bets on this page
    maker.pressRight(table, box);
    CHECK_FALSE(maker.menuOpen());
    (void) maker.press(table, button);
    CHECK_FALSE(maker.onPayouts());

    (void) maker.key(table, 't');
    CHECK(maker.onPayouts());
    (void) maker.key(table, Gui::MenuItem::escape);        // Back, and then closed
    CHECK_FALSE(maker.onPayouts());
    CHECK(maker.progressiveWindow().isOpen());
    (void) maker.key(table, 't');
    (void) maker.press(table, maker.progressiveWindow().cross().getCenter());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    CHECK_FALSE(maker.onPayouts());                        // Opens with the bets
}

//----------------------------------------------------------------

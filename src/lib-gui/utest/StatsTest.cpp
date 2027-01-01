//----------------------------------------------------------------
//
// File: StatsTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownStats.h>
#include <gui/stats/BetsPage.h>
#include <gui/stats/NumbersPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/stats/StatsScreen.h>
#include <gui/table/BetMaker.h>
#include <gui/table/Seats.h>
#include <craps/BetStats.h>
#include <craps/TableRules.h>
#include <doctest/doctest.h>

using Gui::BetResult;
using Gui::BetResults;
using Gui::ShownTable;
using Gui::StatsScreen;
using Gui::StatsSubject;
using Kind  = StatsSubject::Kind;
using Lines = std::vector<std::string>;

namespace {

Craps::BetOutcomeStats
outcome(unsigned won, unsigned wonMoney, unsigned lost, unsigned lostMoney)
{
    Craps::BetOutcomeStats stats;
    stats.wins.count       = won;
    stats.wins.amount      = wonMoney;
    stats.wins.amountBet   = won * 12;
    stats.losses.count     = lost;
    stats.losses.amount    = lostMoney;
    stats.losses.amountBet = lost * 12;
    return stats;
}

const BetResult*
find(const std::vector<BetResult>& results, BetName name, unsigned number = 0)
{
    for (const BetResult& result : results)
    {
        if (result.name == name && result.number == number) return &result;
    }
    return nullptr;
}

ShownTable
sample()
{
    ShownTable table;
    table.userId     = "P-1";
    table.house.net  = 30;
    table.seats[1]   = Gui::ShownPlayer{.name = "Ivy", .id = "P-1", .net = -40, .onTable = 15,
                                        .isUser = true};
    table.seats[0]   = Gui::ShownPlayer{.name = "Lenny", .id = "B-2"};
    table.seats[3]   = Gui::ShownPlayer{.name = "Paige", .id = "B-1"};
    table.others     = {{"P-5", "Nathan", "Me too"}};
    table.buddies    = {{"B-3", "Arthur", ""}};
    table.tables     = {{"T-1", "Strip", "", true}, {"T-2", "High Roller", "High limits"}};
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("ShownStats:what each bet made, next to what to expect")
{
    const Craps::TableRules rules;
    Craps::BetStats stats;
    stats.byBet["Place6"]    = outcome(25, 350, 44, 528);
    stats.byBet["Place8"]    = outcome(34, 476, 42, 504);
    stats.byBet["Hardway8"]  = outcome(2, 216, 9, 108);
    stats.byBet["PlaceRun6"] = outcome(1, 10, 4, 48);
    const BetResults all = Gui::betResults(stats, &rules, false);

    REQUIRE(all.bets.size() == 3);                          // Only those that were made
    CHECK(all.bets[0].name == BetName::Hardway);            // The best first
    CHECK(all.bets[1].name == BetName::Invalid);            // Progressive
    CHECK(all.bets[1].net  == -38);
    CHECK_FALSE(all.bets[1].expectedNet);
    const BetResult* place = find(all.bets, BetName::Place);
    REQUIRE(place);
    CHECK(place->won  == 59);
    CHECK(place->lost == 86);
    CHECK(place->bet  == 145 * 12);
    CHECK(place->net  == -206);
    CHECK(*place->expectedWon == doctest::Approx(145 * 5.0 / 11.0));
    CHECK(*place->expectedNet == doctest::Approx(-145 * 12 / 66.0));

    const BetResult* six = find(all.numbers, BetName::Place, 6);
    REQUIRE(six);
    CHECK(six->net == -178);
    CHECK_FALSE(find(all.numbers, BetName::Place, 5));

    const BetResults house = Gui::betResults(stats, &rules, true);
    place = find(house.bets, BetName::Place);
    REQUIRE(place);
    CHECK(place->won == 86);
    CHECK(place->net == 206);
    CHECK(*place->expectedWon == doctest::Approx(145 * 6.0 / 11.0));
    CHECK(*place->expectedNet == doctest::Approx(145 * 12 / 66.0));
    CHECK(house.bets.front().name == BetName::Place);

    const BetResults elsewhere = Gui::betResults(stats, nullptr, false);
    CHECK_FALSE(find(elsewhere.bets, BetName::Place)->expectedNet);
    CHECK(find(elsewhere.bets, BetName::Place)->expectedWon);
}

//----------------------------------------------------------------

TEST_CASE("ShownStats:the odds of a line bet are fair")
{
    const Craps::TableRules rules;
    Craps::BetStats stats;
    Craps::BetOutcomeStats line = outcome(5, 120, 5, 110);
    line.wins.oddsBet     = 20;
    line.losses.oddsBet   = 40;
    line.wins.oddsAmount  = 24;
    line.losses.oddsAmount = 40;
    stats.byBet["PassLine6"] = line;
    stats.byBet["PassLine"]  = outcome(8, 96, 4, 48);       // On the come out roll
    const BetResults all = Gui::betResults(stats, &rules, false);

    const BetResult* pass = find(all.bets, BetName::PassLine);
    REQUIRE(pass);
    CHECK(pass->decided() == 22);
    CHECK(pass->odds      == 60);
    CHECK(pass->oddsNet   == -16);
    CHECK(*pass->expectedNet == doctest::Approx((22 * 12 - 60) * -7.0 / 495.0));
    CHECK(*pass->expectedWon == doctest::Approx(22 * 244.0 / 495.0));

    const BetResult* first = find(all.numbers, BetName::PassLine);
    REQUIRE(first);
    CHECK(first->net == 48);
    CHECK(*first->expectedWon == doctest::Approx(8.0));
    const BetResult* six = find(all.numbers, BetName::PassLine, 6);
    REQUIRE(six);
    CHECK(*six->expectedWon == doctest::Approx(50.0 / 11.0));
    CHECK_FALSE(six->expectedNet);
}

//----------------------------------------------------------------

TEST_CASE("StatsPages:the tips have the exact numbers")
{
    BetResults results;
    results.bets    = {{.name = BetName::PassLine, .won = 65, .lost = 69, .bet = 3100,
                        .odds = 1760, .net = 150, .oddsNet = 190, .expectedWon = 66.05,
                        .expectedNet = -18.95},
                       {.name = BetName::Invalid, .won = 1, .lost = 2, .bet = 15, .net = -5}};
    results.numbers = {{.name = BetName::PassLine, .won = 1, .bet = 10, .net = 10},
                       {.name = BetName::Hardway, .number = 10, .lost = 1, .bet = 5, .net = -5}};
    CHECK(Gui::BetsPage::tipAt(results, Gui::BetsPage::rowArea(0).getCenter()) == Lines{
        "Pass Line", "65 won, 69 lost: 48.51%", "Expected 66.0 won: 49.29%",
        "Bet $3,100, $1,760 of it odds", "Net +$150, +$190 from odds",
        "Expected net -$18.95"});
    CHECK(Gui::BetsPage::tipAt(results, Gui::BetsPage::rowArea(1).getCenter()) == Lines{
        "Progressive", "1 won, 2 lost: 33.33%", "Bet $15", "Net -$5"});
    CHECK(Gui::BetsPage::tipAt(results, Gui::BetsPage::rowArea(2).getCenter()).empty());

    namespace Numbers = Gui::NumbersPage;
    CHECK(Numbers::tipAt(results, Numbers::square(0, 0).getCenter()).front() ==
          "Pass Line, Come Out Roll");
    CHECK(Numbers::tipAt(results, Numbers::square(7, 6).getCenter()).front() == "Hard 10");
    CHECK(Numbers::tipAt(results, Numbers::square(1, 0).getCenter()).empty());

    // Every kind of bet and the total fit on the page
    const sf::FloatRect total = Gui::BetsPage::rowArea(EnumBetName::enumerators.size() + 1);
    const sf::FloatRect& body = Gui::StatsParts::body;
    CHECK(total.position.y + total.size.y < body.position.y + body.size.y);
    const sf::FloatRect last = Numbers::square(7, 6);
    CHECK(body.contains(last.position + last.size));
}

//----------------------------------------------------------------

TEST_CASE("StatsScreen:the names and the pages")
{
    ShownTable  table = sample();
    StatsScreen screen;
    auto entries = screen.entries(table);
    REQUIRE(entries.size() == 4);
    CHECK(entries[0].name == "The Table");
    CHECK(entries[1].name == "Ivy");                        // The user first
    CHECK(*entries[1].net == -25);                          // $15 is not lost yet
    CHECK(entries[2].name == "Paige");
    CHECK(entries[3].name == "Lenny");                      // In the last seat

    screen.press(table, entries[2].area.getCenter());
    CHECK(screen.subject() == StatsSubject{Kind::Player, "B-1"});
    screen.step(table, 2);
    CHECK(screen.subject() == StatsSubject{});
    screen.step(table, -1);
    CHECK(screen.subject() == StatsSubject{Kind::Player, "B-2"});

    screen.press(table, StatsScreen::tabArea(StatsScreen::Page::Numbers).getCenter());
    CHECK(screen.page() == StatsScreen::Page::Numbers);
    screen.turn(1);
    CHECK(screen.page() == StatsScreen::Page::Bets);
    screen.turn(-1);
    CHECK(screen.page() == StatsScreen::Page::Numbers);
    screen.press(table, StatsScreen::switchArea(true).getCenter());
    CHECK(screen.allTime());
    CHECK(screen.key(table, 'a'));
    CHECK_FALSE(screen.allTime());
    CHECK_FALSE(screen.key(table, Gui::MenuItem::escape));  // Closes the window
}

//----------------------------------------------------------------

TEST_CASE("StatsScreen:somebody who is not at the table")
{
    ShownTable  table = sample();
    StatsScreen screen;
    screen.press(table, screen.pickArea(table).getCenter());
    REQUIRE(screen.picking());
    const Gui::Menu menu = screen.menu(table);
    REQUIRE(menu.items.size() == 4);
    CHECK(menu.items[2].words  == "High Roller");
    CHECK(menu.items[2].detail == "Table. High limits");
    CHECK(screen.key(table, Gui::MenuItem::escape));        // Only the menu
    CHECK_FALSE(screen.picking());
    CHECK(screen.subject() == StatsSubject{});

    screen.press(table, screen.pickArea(table).getCenter());
    CHECK(screen.key(table, '3'));
    CHECK(screen.subject() == StatsSubject{Kind::Table, "T-2"});
    CHECK(screen.entries(table).back().name == "High Roller");
    screen.press(table, screen.pickArea(table).getCenter());
    (void) screen.key(table, '1');
    CHECK(screen.subject() == StatsSubject{Kind::Player, "P-5"});
    CHECK(screen.entries(table).size() == 5);
    CHECK_FALSE(screen.entries(table).back().net);

    screen.show({Kind::Player, "B-1"});
    table.seats[3].reset();                                 // Leaves, and stays shown
    table.buddies.push_back({"B-1", "Paige", ""});
    CHECK(screen.entries(table).back().name == "Paige");
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the menus ask for the statistics")
{
    Gui::BetMaker maker(Gui::TableStyle::royalBlue());
    const ShownTable table = sample();
    const auto keys = [&](const std::string& all)
    {
        for (char key : all) (void) maker.key(table, key);
    };
    CHECK_FALSE(maker.takeStatistics());
    keys("st");
    CHECK(maker.takeStatistics() == StatsSubject{});
    CHECK_FALSE(maker.takeStatistics());                    // Once
    keys("sp");
    CHECK(maker.takeStatistics() == StatsSubject{Kind::Player, "P-1"});
    maker.pressRight(table, Gui::seatArea(3).getCenter());
    keys("t");
    CHECK(maker.takeStatistics() == StatsSubject{Kind::Player, "B-1"});
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

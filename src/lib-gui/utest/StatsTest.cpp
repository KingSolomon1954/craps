//----------------------------------------------------------------
//
// File: StatsTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/ShownStats.h>
#include <gui/stats/BetsPage.h>
#include <gui/stats/MoneyPage.h>
#include <gui/stats/NumbersPage.h>
#include <gui/stats/RepeatsPage.h>
#include <gui/stats/SessionsPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/stats/StatsScreen.h>
#include <gui/table/BetMaker.h>
#include <gui/table/RollHistory.h>
#include <gui/table/Seats.h>
#include <craps/BetStats.h>
#include <craps/RollStats.h>
#include <craps/TableRules.h>
#include <doctest/doctest.h>

using Gui::BetResult;
using Gui::BetResults;
using Gui::ShownTable;
using Gui::StatsScreen;
using Gui::StatsRequest;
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

    screen.press(table, screen.tabArea(StatsScreen::Page::Numbers).getCenter());
    CHECK(screen.page() == StatsScreen::Page::Numbers);
    screen.turn(3);
    CHECK(screen.page() == StatsScreen::Page::Money);       // Round and round
    screen.press(table, Gui::MoneyPage::othersArea.getCenter());
    CHECK_FALSE(screen.others());
    screen.turn(-3);
    CHECK(screen.page() == StatsScreen::Page::Numbers);
    screen.press(table, StatsScreen::switchArea(true).getCenter());
    CHECK(screen.allTime());
    CHECK(screen.key(table, 'a'));
    CHECK_FALSE(screen.allTime());
    CHECK_FALSE(screen.key(table, Gui::MenuItem::escape));  // Closes the window

    CHECK(screen.pages().size() == 5);                      // A player has no dice
    screen.show(StatsSubject{});
    CHECK(screen.pages().size() == 8);
    screen.turn(1);
    REQUIRE(screen.page() == StatsScreen::Page::Dice);
    (void) screen.key(table, 'o');
    CHECK(screen.pointOn());
    CHECK_FALSE(screen.others());                           // As it was
    screen.step(table, 1);
    CHECK(screen.page() == StatsScreen::Page::Money);
    screen.step(table, -1);
    CHECK(screen.page() == StatsScreen::Page::Dice);        // Back where it was
    screen.wheel(-1.0f);
    CHECK(screen.firstHand() == 0);
    screen.turn(1);
    screen.wheel(-1.0f);
    CHECK(screen.firstHand() == 1);
    screen.turn(2);
    REQUIRE(screen.page() == StatsScreen::Page::Repeats);
    (void) screen.key(table, 'o');
    CHECK(screen.way() == 1);
    (void) screen.key(table, 'o');
    CHECK(screen.way() == 0);
    screen.step(table, 1);
    REQUIRE(screen.page() == StatsScreen::Page::Repeats);   // A player has it too
    screen.press(table, Gui::RepeatsPage::wayArea(2, 3).getCenter());
    CHECK(screen.way() == 2);
    screen.turn(1);
    REQUIRE(screen.page() == StatsScreen::Page::Sessions);
    (void) screen.key(table, 'a');                          // No switch there
    screen.press(table, StatsScreen::switchArea(true).getCenter());
    CHECK_FALSE(screen.allTime());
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
    CHECK(maker.takeStatistics() == StatsRequest{});
    CHECK_FALSE(maker.takeStatistics());                    // Once
    keys("sp");
    CHECK(maker.takeStatistics() == StatsRequest{{Kind::Player, "P-1"}});
    maker.pressRight(table, Gui::seatArea(3).getCenter());
    keys("t");
    CHECK(maker.takeStatistics() == StatsRequest{{Kind::Player, "B-1"}});
    keys("sd");
    CHECK(maker.takeStatistics() == StatsRequest{{}, Gui::StatsPage::Dice});
    maker.pressRight(table, Gui::rollHistoryArea().getCenter());
    keys("h");
    CHECK(maker.takeStatistics() == StatsRequest{{}, Gui::StatsPage::Hands});
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("MoneyPage:the session, roll by roll")
{
    Ctrl::MoneyTrail trail;
    trail.rolls   = {{1, 8, 0, false}, {2, 5, 8, false}, {3, 7, 8, true}};
    trail.house   = {0, 10, 35};
    trail.players = {{"P-1", {0, -10, -35}}, {"B-1", {std::nullopt, 0, 5}}};

    Gui::MoneyStory story = Gui::storyOf(trail, {Kind::Player, "P-1"});
    REQUIRE(story.lines.size() == 2);                       // Not that of the house
    CHECK(story.lines[0].id == "P-1");
    CHECK(story.lines[0].subject);
    CHECK_FALSE(story.lines[1].subject);

    const sf::FloatRect& plot = Gui::MoneyPage::plot;
    const auto at = [&](float part)
    {
        return plot.position + sf::Vector2f{plot.size.x * part, 50.0f};
    };
    CHECK(Gui::MoneyPage::tipAt(story, at(0.99f)) == Lines{
        "Roll 3: 7", "Seven-out, the point was 8", "This roll -$25", "So far -$35"});
    CHECK(Gui::MoneyPage::tipAt(story, at(0.01f)) == Lines{
        "Roll 1: 8", "Come out roll", "This roll $0", "So far $0"});
    CHECK(Gui::MoneyPage::tipAt(story, {0.0f, 0.0f}).empty());

    story = Gui::storyOf(trail, {Kind::Player, "B-1"});
    CHECK(Gui::MoneyPage::tipAt(story, at(0.3f)) == Lines{
        "Roll 1: 8", "Come out roll", "Not at the table"});

    story = Gui::storyOf(trail, {Kind::Table, ""});
    REQUIRE(story.lines.size() == 3);
    CHECK(story.lines[0].subject);
    CHECK(*story.lines[0].net[2] == 35);

    story.start = 1000;
    story.now   = 715;
    CHECK(Gui::MoneyPage::balanceWords(story) == "started with $1,000, now $715");
    story.added = 200;
    CHECK(Gui::MoneyPage::balanceWords(story) == "started with $1,000, $200 added, now $715");
}

//----------------------------------------------------------------

TEST_CASE("MoneyPage:all time, session by session")
{
    Craps::SessionHistory::Sessions sessions;
    for (unsigned i = 0; i < 60; ++i)
    {
        Craps::SessionHistory::Summary one;
        one.amtIntake = 110;
        one.amtPayout = 100;
        sessions.push_back(one);
    }
    const Gui::MoneyStory story = Gui::storyOf(sessions, 575, -25);
    CHECK_FALSE(story.byRoll);
    REQUIRE(story.moments.size() == 50);                    // This session is the last
    REQUIRE(story.lines.size() == 1);
    CHECK(story.before == 110);
    CHECK(*story.lines[0].net.front() == 120);
    CHECK(*story.lines[0].net[48] == 600);
    CHECK(*story.lines[0].net[49] == 575);                  // Ends at what it all was
    CHECK(Gui::storyOf(sessions, 600, std::nullopt).moments.size() == 50);
    CHECK(Gui::storyOf({}, 0, std::nullopt).moments.empty());
}

//----------------------------------------------------------------

TEST_CASE("MoneyPage:round numbers on the scales")
{
    const auto check = [](int least, int most, int low, int high, int step)
    {
        CAPTURE(least);
        CAPTURE(most);
        const auto scale = Gui::MoneyPage::scaleFor(least, most);
        CHECK(scale.low  == low);
        CHECK(scale.high == high);
        CHECK(scale.step == step);
    };
    check(-900, 950, -1000, 1000, 500);
    check(-285, 371,  -300,  400, 100);
    check(-40,    0,   -40,   10,  10);
    check(0,      0,     0,    2,   2);
    CHECK(Gui::MoneyPage::rollStep(8)   == 1);
    CHECK(Gui::MoneyPage::rollStep(430) == 50);
    CHECK(Gui::MoneyPage::rollStep(5000) == 500);
}

//----------------------------------------------------------------

TEST_CASE("RepeatsPage:how often a number came before the seven")
{
    Craps::RollStats stats;
    const auto run = [&](unsigned hits)
    {
        for (unsigned i = 0; i < hits; ++i) stats.pointRepeaters.hit(6);
        stats.pointRepeaters.endRun();
    };
    for (unsigned hits : {1u, 1u, 2u, 8u, 11u}) run(hits);
    stats.pointRepeaters.hit(6);                            // Goes on
    stats.placeRepeaters.endRun(true);

    const auto ways = Gui::repeatsOf(stats, &stats);
    REQUIRE(ways.size() == 2);
    const auto& six = ways[0].numbers[6];
    CHECK(six.runs[1] == 2);
    CHECK(six.runs[8] == 2);                                // And more
    CHECK(six.total   == 5);
    CHECK(six.most    == 11);
    CHECK(*six.now    == 1);
    CHECK(ways[1].numbers[6].total == 0);
    CHECK(ways[1].numbers[6].none  == 1);
    CHECK_FALSE(Gui::repeatsOf(stats, nullptr)[0].numbers[6].now);

    for (unsigned number : {4u, 5u, 6u, 8u, 9u, 10u})
    {
        double sum = 0.0;
        for (unsigned times = 1; times <= 8; ++times) sum += Gui::fairRepeats(number, times);
        CHECK(sum == doctest::Approx(1.0));
    }
    namespace Page = Gui::RepeatsPage;
    CHECK(Page::tipAt(ways[0], Page::column(6, 1).getCenter()) == Lines{
        "6: once", "2 of 5 runs, 40.00%", "Expected 2.7, 54.55%"});
    CHECK(Page::tipAt(ways[0], Page::column(6, 8).getCenter()).front() == "6: 8 times or more");
    CHECK(Page::tipAt(ways[0], Page::card(6).position + sf::Vector2f{30.0f, 30.0f}) == Lines{
        "Number 6", "It came in 5 runs", "At most 11 times in one", "Now once so far"});
    CHECK(Page::card(5).position.x == Page::card(9).position.x);    // As likely
    CHECK(Page::card(6).position.x == Page::card(8).position.x);
}

//----------------------------------------------------------------

TEST_CASE("SessionsPage:the last sessions and the one of now")
{
    Craps::SessionHistory history;
    history.setMaxSessions(60);
    CHECK(Gui::sessionsOf(history, std::nullopt).sessions.empty());
    history.addSessionSummary(1, 5, 100, 400);              // Lost 300
    for (int i = 0; i < 54; ++i) history.addSessionSummary(1, 7, 150, 100);

    Gui::SessionStory story = Gui::sessionsOf(history, std::nullopt);
    REQUIRE(story.sessions.size() == 50);
    CHECK(story.sessions.front().net == 50);
    REQUIRE(story.worst);
    CHECK(story.worst->net == -300);                        // Older than those
    CHECK(story.best->net  == 50);

    story = Gui::sessionsOf(history, Gui::SessionStory::Session{
        .day = "now", .net = 80, .bets = 1, .seconds = 3900, .now = true});
    CHECK(story.sessions.size() == 50);
    CHECK(story.best->net == 80);
    CHECK(story.longest == 3900);

    const auto before = Gui::storyOf(history.getSessions(), 100, std::nullopt);
    for (int i = 0; i < 3; ++i) history.addSessionSummary(1, 0, 0, 0);
    CHECK(Gui::sessionsOf(history, Gui::SessionStory::Session{.now = true})
              .sessions.back().bets == 7);                  // Without a bet they are left out
    const auto after = Gui::storyOf(history.getSessions(), 100, std::nullopt);
    CHECK(after.moments.size() == before.moments.size());
    CHECK((after.lines[0].net == before.lines[0].net));

    namespace Page = Gui::SessionsPage;
    CHECK(Page::tipAt(story, Page::column(49, 50).getCenter()) == Lines{
        "This Session", "Won $80", "1 bet", "1 h 05 min"});
    CHECK(Page::durationWords(20)  == "under 1 min");
    CHECK(Page::durationWords(240) == "4 min");
    const sf::FloatRect last = Page::column(49, 50);
    CHECK(last.position.x + last.size.x <= 1861.0f);
}

//----------------------------------------------------------------

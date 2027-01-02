//----------------------------------------------------------------
//
// File: TakeDownItemsTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/TakeDownItems.h>
#include <doctest/doctest.h>

using Gui::ShownTable;
using What = Gui::TableAction::What;

//----------------------------------------------------------------

TEST_CASE("TakeDownItems:lists the user's bets")
{
    ShownTable table;
    table.offers =
    {
        {.name = BetName::Field},                             // No bet there
        {.name = BetName::PassLine, .odds = true, .betId = 7, .betNow = 10,
         .oddsNow = 20, .returns = 30},
        {.name = BetName::Place, .number = 6, .betId = 8, .betNow = 12, .returns = 12,
         .removable = true},
        {.number = 6, .progressive = Craps::ProgressiveKind::PlaceRun, .betId = 3,
         .betNow = 5, .returns = 5, .removable = true}
    };
    Gui::Menu menu;
    Gui::addTakeDownItems(menu, table);
    REQUIRE(menu.items.size() == 3);
    CHECK(menu.items[0].words == "Pass Line $10, odds $20");
    CHECK(menu.items[0].whyNot.empty());
    CHECK(menu.items[0].detail == "only the odds, $20 back");
    CHECK(menu.items[1].words == "Place 6 $12");
    CHECK(menu.items[1].detail == "$12 back");
    CHECK(menu.items[1].whyNot.empty());

    const auto line = Gui::takeDownFor(table, '1');           // The bet has to stay
    REQUIRE(line);
    CHECK(line->what == What::Bet);
    CHECK(line->bet.odds);
    CHECK(line->bet.betId == 7);
    CHECK(line->bet.total == 0);
    CHECK_FALSE(Gui::takeDownFor(table, '4'));
    CHECK_FALSE(Gui::takeDownFor(table, '?'));
    const auto place = Gui::takeDownFor(table, '2');
    REQUIRE(place);
    CHECK(place->what == What::RemoveBet);
    CHECK(place->bet.betId == 8);
    const auto run = Gui::takeDownFor(table, '3');
    REQUIRE(run);
    CHECK(run->bet.place().isProgressive());
    CHECK(run->bet.betId == 3);

    CHECK(Gui::whyNoTakeDownAll(ShownTable{}) == "You have no bets on the table.");
    CHECK(Gui::whyNoTakeDownAll(table).empty());
    table.offers[3].undoable = false;
    Gui::Menu all;
    Gui::addTakeDownAllLines(all, table);
    REQUIRE(all.items.size() == 3);
    CHECK(all.items[0].words == "2 bets and the odds on 1 more, $37 back.");
    CHECK(all.items[1].words == "1 bet has to stay.");
    CHECK(all.items[2].words == "Undo can't put back 1 progressive bet.");
    ShownTable stuck;
    stuck.offers = {table.offers[1]};
    CHECK(Gui::whyNoTakeDownAll(stuck).empty());              // The odds can go
    Gui::Menu odds;
    Gui::addTakeDownAllLines(odds, stuck);
    CHECK(odds.items[0].words == "The odds on 1 bet, $20 back.");
    stuck.offers[0].oddsNow = 0;
    CHECK_FALSE(Gui::takeDownFor(stuck, '1'));
    odds.items.clear();
    Gui::addTakeDownItems(odds, stuck);
    CHECK_FALSE(odds.items[0].whyNot.empty());
    CHECK(odds.items[0].detail == "has to stay");
    CHECK_FALSE(Gui::whyNoTakeDownAll(stuck).empty());

    for (unsigned i = 0; i < 30; ++i) table.offers.push_back(table.offers[2]);
    menu.items.clear();
    Gui::addTakeDownItems(menu, table);
    REQUIRE(menu.items.size() == 26);                         // And how many more
    CHECK(menu.items.back().key == 0);
    CHECK(menu.items.back().words.starts_with("8 more"));
}

//----------------------------------------------------------------

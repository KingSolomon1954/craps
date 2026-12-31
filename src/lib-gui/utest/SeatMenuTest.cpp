//----------------------------------------------------------------
//
// File: SeatMenuTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/Bets.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/SeatMenu.h>
#include <gui/table/Seats.h>
#include <doctest/doctest.h>

using Gui::BetMaker;
using Gui::SeatMenu;
using Gui::ShownTable;
using What = Gui::TableAction::What;

namespace {

ShownTable
sample()
{
    ShownTable table;
    table.seats[1] = Gui::ShownPlayer{.name = "Ivy", .id = "P-1", .isUser = true,
                                      .bets = {{BetName::Field, 0, 5}}};
    table.seats[2] = Gui::ShownPlayer{.name = "Paige", .id = "P-2",
                                      .bets = {{BetName::Field, 0, 10}}};
    table.offers = {{.name = BetName::Place, .number = 6, .takesFlags = true}};
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("SeatMenu:only the user has the betting flags")
{
    ShownTable table = sample();
    SeatMenu   menu;
    menu.open("P-2", {500.0f, 500.0f});
    CHECK(menu.menu(table).title == "Paige");
    REQUIRE(menu.menu(table).items.size() == 3);
    CHECK(menu.menu(table).items[0].words == "Show Paige’s Bets Only");
    CHECK(menu.menu(table).items[1].marked);                  // All, now
    CHECK(menu.key(table, 'g').action.what == What::Nothing);
    CHECK(menu.isOpen());
    const SeatMenu::Choice only = menu.key(table, 'o');
    CHECK(only.show == SeatMenu::Show::OnlyThis);
    CHECK(only.playerId == "P-2");
    CHECK_FALSE(menu.isOpen());

    menu.open("P-1", {500.0f, 500.0f});
    CHECK(menu.menu(table).items[0].words == "Show My Bets Only");
    (void) menu.key(table, 'g');
    REQUIRE(menu.menu(table).items.size() == 6);
    (void) menu.key(table, Gui::MenuItem::escape);            // Back
    CHECK(menu.menu(table).title == "Ivy");
    (void) menu.key(table, 'g');
    const Gui::TableAction flags = menu.key(table, '2').action;
    CHECK(flags.what == What::SetFlags);
    CHECK(flags.flags.allBets);
    CHECK(flags.flags.change == Ctrl::BetFlags::Change::NotWorkingNextRoll);
    CHECK_FALSE(menu.isOpen());

    table.offers.clear();                                     // Nothing to turn off
    menu.open("P-1", {500.0f, 500.0f});
    (void) menu.key(table, 'g');
    CHECK_FALSE(menu.key(table, '1').whyNot.empty());
    CHECK(menu.isOpen());

    table.seats[1].reset();                                   // Left the table
    menu.tableChanged(table);
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:shows the bets of one player")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table = sample();
    const Gui::TableLayout layout;
    const Gui::TableSpot&  field = *layout.find(BetName::Field);
    const auto chip = [&](std::size_t seat)
    {
        return chipAt(layout, table, Gui::TableLayout::chipCenter(field, seat)).has_value();
    };
    const auto choose = [&](std::size_t seat, char key)
    {
        maker.pressRight(table, Gui::seatArea(seat).getCenter());
        CHECK(maker.menuOpen());
        (void) maker.key(table, key);
        return maker.applyFocus(table);
    };
    CHECK_FALSE(maker.applyFocus(table));
    CHECK(chip(1));
    CHECK(choose(2, 'o'));
    CHECK(table.focus == 2u);
    CHECK_FALSE(chip(1));
    CHECK(chip(2));
    CHECK_FALSE(maker.applyFocus(table));                     // Nothing new

    // The user's own new bet shows, until a roll
    maker.ordered({What::Bet, {.name = BetName::Field, .total = 5}});
    CHECK(maker.applyFocus(table));
    CHECK(chip(1));
    ShownTable next = sample();
    next.rolls = 1;
    maker.tableChanged(table, next);
    table = next;
    CHECK(maker.applyFocus(table));                           // A new copy has it, too
    CHECK_FALSE(chip(1));
    CHECK(chip(2));

    // Another player instead, then all of them, in three ways
    CHECK(choose(1, 'o'));
    CHECK(table.focus == 1u);
    CHECK(choose(2, 'a'));
    CHECK_FALSE(table.focus);
    CHECK(choose(2, 'o'));
    (void) maker.press(table, Gui::focusButton().getCenter());
    CHECK(maker.applyFocus(table));
    CHECK_FALSE(table.focus);
    CHECK(choose(2, 'o'));
    (void) maker.key(table, 'v');
    (void) maker.key(table, Gui::MenuItem::escape);           // Only the window
    CHECK_FALSE(maker.applyFocus(table));
    (void) maker.key(table, Gui::MenuItem::escape);
    CHECK(maker.applyFocus(table));
    CHECK_FALSE(table.focus);

    // The player moves, then leaves
    CHECK(choose(2, 'o'));
    next = sample();
    std::swap(next.seats[2], next.seats[3]);
    maker.tableChanged(table, next);
    CHECK(maker.applyFocus(next));
    CHECK(next.focus == 3u);
    ShownTable gone = sample();
    gone.seats[2].reset();
    maker.tableChanged(next, gone);
    (void) maker.applyFocus(gone);
    CHECK_FALSE(gone.focus);
    maker.tableChanged(gone, sample());                       // Back, but not alone
    ShownTable back = sample();
    CHECK_FALSE(maker.applyFocus(back));

    maker.pressRight(table, Gui::seatArea(4).getCenter());    // Nobody there
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveLayout:a player shown alone has the only markers")
{
    using Kind = Craps::ProgressiveKind;
    ShownTable table = sample();
    table.ladders = {{.kind = Kind::FieldRun, .tiers = {{1, 100}, {2, 300}}}};
    table.seats[1]->progressives = {{.kind = Kind::FieldRun, .wager = 5}};
    table.seats[2]->progressives = {{.kind = Kind::FieldRun, .wager = 5}};
    CHECK(Gui::ProgressiveLayout(table).markers().size() == 2);
    table.focus = 2;
    REQUIRE(Gui::ProgressiveLayout(table).markers().size() == 1);
    CHECK(Gui::ProgressiveLayout(table).markers()[0].seat == 2);
    table.fresh = {{.progressive = Kind::FieldRun}};
    CHECK(Gui::ProgressiveLayout(table).markers().size() == 2);
}

//----------------------------------------------------------------

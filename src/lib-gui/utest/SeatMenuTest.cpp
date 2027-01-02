//----------------------------------------------------------------
//
// File: SeatMenuTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/Roster.h>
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
    REQUIRE(menu.menu(table).items.size() == 5);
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
    (void) maker.key(table, 'p');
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
    CHECK(maker.menuOpen());
    CHECK(maker.key(table, '1').what == What::Nothing);       // Nobody can come
    CHECK(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("SeatMenu:a buddy joins at an open seat, and leaves")
{
    ShownTable table = sample();
    table.buddies = {{"P-3", "Lenny", "Throws dice hard"}, {"P-4", "Winnifred", ""}};
    SeatMenu menu;
    menu.openEmpty({500.0f, 500.0f});
    menu.tableChanged(table);
    REQUIRE(menu.menu(table).items.size() == 3);
    CHECK(menu.menu(table).items[0].detail == "Throws dice hard");
    const Gui::TableAction joins = menu.key(table, '2').action;
    CHECK(joins.what == What::BuddyJoins);
    CHECK(joins.player.id == "P-4");
    CHECK_FALSE(menu.isOpen());

    table.buddies.clear();
    menu.openEmpty({500.0f, 500.0f});
    CHECK(menu.menu(table).items[0].key == 0);                // Says why
    (void) menu.key(table, Gui::MenuItem::escape);
    CHECK_FALSE(menu.isOpen());

    menu.open("P-2", {500.0f, 500.0f});                       // No bets, so at once
    CHECK(menu.menu(table).items[3].words == "Paige Leaves Table");
    const Gui::TableAction leaves = menu.key(table, 'l').action;
    CHECK(leaves.what == What::BuddyLeaves);
    CHECK(leaves.player.id == "P-2");

    table.seats[2]->numBets = 2;
    table.seats[2]->onTable = 61;
    menu.open("P-2", {500.0f, 500.0f});
    CHECK(menu.key(table, 'l').action.what == What::Nothing);
    CHECK(menu.menu(table).items[0].words ==
          "2 bets, $61, come down. The money goes back to Paige.");
    (void) menu.key(table, Gui::MenuItem::escape);            // No
    CHECK(menu.menu(table).title == "Paige");
    (void) menu.key(table, 'l');
    CHECK(menu.key(table, 'y').action.what == What::BuddyLeaves);
    CHECK_FALSE(menu.isOpen());

    menu.open("P-1", {500.0f, 500.0f});                       // Not the user
    CHECK(menu.key(table, 'l').action.what == What::Nothing);
}

//----------------------------------------------------------------

TEST_CASE("SeatMenu:the user switches to another player")
{
    ShownTable table = sample();
    SeatMenu   menu;
    menu.open("P-1", {500.0f, 500.0f});
    CHECK_FALSE(menu.key(table, 's').whyNot.empty());         // There is no other
    table.others = {{"P-5", "Nathan", "Primary player"}};
    (void) menu.key(table, 's');
    const Gui::TableAction action = menu.key(table, '1').action;
    CHECK(action.what == What::SwitchPlayer);
    CHECK(action.player.id == "P-5");
    CHECK_FALSE(menu.isOpen());

    table.seats[1]->numBets = 1;
    table.seats[1]->onTable = 5;
    menu.open("P-1", {500.0f, 500.0f});
    (void) menu.key(table, 's');
    CHECK(menu.key(table, '1').action.what == What::Nothing);
    CHECK(menu.menu(table).title == "Switch to Nathan?");
    CHECK(menu.menu(table).items[0].words ==
          "1 bet, $5, comes down. The money goes back to you.");
    const Gui::TableAction sure = menu.key(table, 'y').action;
    CHECK(sure.what == What::SwitchPlayer);
    CHECK(sure.player.id == "P-5");
}

//----------------------------------------------------------------

TEST_CASE("SeatMenu:the user types a new name")
{
    ShownTable table = sample();
    table.takenNames = {"Paige", "Lenny"};
    SeatMenu   menu;
    const auto enter = [&](const std::string& text)
    {
        for (char c : text) menu.type(static_cast<char32_t>(c));
        return menu.key(table, Gui::EntryWindow::enter).action;
    };
    menu.type('x');                                           // Not open
    menu.open("P-1", {500.0f, 500.0f});
    CHECK_FALSE(menu.isTyping());
    (void) menu.key(table, 'n');
    REQUIRE(menu.isTyping());
    CHECK(menu.window().text() == "Ivy");
    CHECK(enter("lenny").what == What::Nothing);              // Whatever the case
    CHECK(menu.window().whyNot() == "A player named Lenny already exists.");
    for (int i = 0; i < 5; ++i) (void) menu.key(table, Gui::EntryWindow::backspace);
    CHECK(enter("  ").what == What::Nothing);
    CHECK(menu.window().whyNot() == "A player needs a name.");
    const Gui::TableAction action = enter("Rose ");
    CHECK(action.what == What::RenamePlayer);
    CHECK(action.player.id   == "P-1");
    CHECK(action.player.name == "Rose");
    CHECK_FALSE(menu.isOpen());

    menu.open("P-1", {500.0f, 500.0f});
    (void) menu.key(table, 'n');
    (void) menu.press(table, {5.0f, 5.0f});                   // Outside is no answer
    CHECK(menu.isTyping());
    (void) menu.key(table, Gui::MenuItem::escape);
    CHECK(menu.isOpen());
    CHECK_FALSE(menu.isTyping());
    (void) menu.key(table, 'n');
    CHECK(enter("").what == What::Nothing);                   // The same name
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("Roster:who can come to the table")
{
    using Kind = Ctrl::PlayerKind;
    ShownTable table;
    Gui::copyRoster(table,
        {{.playerId = "1", .name = "Ivy",    .kind = Kind::User, .isUser = true, .atTable = true},
         {.playerId = "2", .name = "Nathan", .description = "Me too", .kind = Kind::User},
         {.playerId = "3", .name = "Paige",  .kind = Kind::Buddy, .atTable = true,
          .playing = true},
         {.playerId = "4", .name = "Lenny",  .kind = Kind::Buddy}});
    REQUIRE(table.others.size() == 1);
    CHECK(table.others[0].id == "2");
    CHECK(table.others[0].about == "Me too");
    REQUIRE(table.buddies.size() == 1);
    CHECK(table.buddies[0].name == "Lenny");
    REQUIRE(table.seated.size() == 1);
    CHECK(table.seated[0].id == "3");
    CHECK(table.seated[0].playing);
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy"};
    CHECK_FALSE(Gui::whyNotNewName(table, "ivy").empty());
    CHECK_FALSE(Gui::whyNotNewName(table, "Lenny").empty());
    CHECK(Gui::whyNotNewName(table, "Rose").empty());
    CHECK(Gui::whyNotName(table, "ivy").empty());             // The user's own
    CHECK_FALSE(Gui::whyNotName(table, "PAIGE").empty());
    CHECK_FALSE(Gui::whyNotName(table, std::string(17, 'x')).empty());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:another user starts with nothing chosen")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable before = sample();
    before.userId = "P-1";
    maker.pressRight(before, Gui::seatArea(1).getCenter());
    (void) maker.key(before, 'o');
    CHECK(maker.applyFocus(before));
    maker.pressRight(before, Gui::seatArea(1).getCenter());
    (void) maker.key(before, 'n');
    CHECK(maker.isTyping());

    ShownTable now = sample();
    now.seats[1]->id = now.userId = "P-5";
    maker.tableChanged(before, now);
    (void) maker.applyFocus(now);
    CHECK_FALSE(now.focus);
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

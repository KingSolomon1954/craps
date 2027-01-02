//----------------------------------------------------------------
//
// File: GamePagesTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/TopMenu.h>
#include <doctest/doctest.h>

using Ctrl::BuddyFollow;
using Gui::MenuItem;
using Gui::ShownPlayer;
using Gui::ShownTable;
using Gui::TableAction;
using Gui::TopMenu;
using What = Gui::TableAction::What;

namespace {

struct GameMenu
{
    GameMenu()
    {
        table.seats[1]   = ShownPlayer{.name = "Ivy", .id = "P-1", .isUser = true};
        table.seats[2]   = ShownPlayer{.name = "Arthur", .id = "B-1"};
        table.others     = {{"P-5", "Nathan", "Primary player"}};
        table.seated     = {{"B-1", "Arthur", "Likes the line", true}};
        table.buddies    = {{"B-2", "Paige", ""}};
        table.takenNames = {"Nathan", "Arthur", "Paige"};
        table.tables     = {{"T-1", "Strip", "Low limits", true}, {"T-2", "High Roller", ""}};
    }

    ShownTable table;
    TopMenu    menu;
    std::string whyNot{};

    TableAction keys(const std::string& all)
    {
        TopMenu::Choice choice;
        for (char key : all) choice = menu.key(table, key);
        whyNot = choice.whyNot;
        return choice.action;
    }
    TableAction game(const std::string& all)
    {
        menu.open(TopMenu::Name::Game);
        return keys(all);
    }
    TableAction type(const std::string& words)
    {
        for (char c : words) menu.type(static_cast<char32_t>(c));
        return menu.key(table, Gui::EntryWindow::enter).action;
    }
    std::string title() const { return menu.menu(table, {}).title; }
    void bet(std::size_t seat)
    {
        table.seats[seat]->numBets = 2;
        table.seats[seat]->onTable = 30;
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "PlayerPages:switches, and deletes")
{
    const TableAction to = game("ps1");
    CHECK(to.what == What::SwitchPlayer);
    CHECK(to.player.id == "P-5");
    CHECK_FALSE(menu.isOpen());

    bet(1);
    CHECK(game("ps1").what == What::Nothing);
    CHECK(title() == "Switch to Nathan?");
    CHECK(menu.menu(table, {}).items[0].words ==
          "2 bets, $30, come down. The money goes back to you.");
    (void) menu.key(table, MenuItem::escape);
    CHECK(title() == "Switch to Player");
    CHECK(keys("1y").what == What::SwitchPlayer);

    CHECK(game("pd1").what == What::Nothing);
    CHECK(title() == "Delete Nathan?");
    const TableAction gone = keys("y");
    CHECK(gone.what == What::DeletePlayer);
    CHECK(gone.player.id == "P-5");
    CHECK(title() == "Players");                              // It stays
    table.others.clear();
    CHECK(keys("d").what == What::Nothing);
    CHECK_FALSE(whyNot.empty());
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "PlayerPages:renames and creates")
{
    (void) game("pn");
    REQUIRE(menu.isTyping());
    const TableAction renamed = type("Rose");
    CHECK(renamed.what == What::RenamePlayer);
    CHECK(renamed.player.id == "P-1");
    CHECK(renamed.player.name == "Rose");
    (void) keys("n");
    CHECK(type("").what == What::Nothing);                    // The same name
    CHECK_FALSE(menu.isTyping());

    (void) keys("c");
    CHECK(type("ivy").what == What::Nothing);                 // The user's
    CHECK(menu.isTyping());
    (void) menu.key(table, MenuItem::escape);
    CHECK(title() == "Players");
    (void) keys("c");
    CHECK(type("Max").what == What::Nothing);                 // Asks for more
    REQUIRE(menu.isTyping());
    const TableAction created = type("Bets on 12");
    CHECK(created.what == What::CreatePlayer);
    CHECK(created.player.id.empty());
    CHECK(created.player.name == "Max");
    CHECK(created.player.about == "Bets on 12");
    (void) keys("c");
    (void) type("Max");
    CHECK(type("").what == What::CreatePlayer);               // Without a description
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "BuddyPages:join, leave, bet or watch")
{
    (void) game("b");
    const Gui::Menu list = menu.menu(table, {});
    CHECK(list.items[0].words == "Arthur");
    CHECK(list.items[0].detail == "at the table, bets");
    CHECK(list.items[1].words == "Paige");
    CHECK(list.items[1].detail == "not at the table");

    (void) keys("1");
    CHECK(title() == "Arthur");
    CHECK(keys("j").what == What::Nothing);
    CHECK(whyNot == "Arthur is at the table.");
    const TableAction watch = keys("w");
    CHECK(watch.what == What::BuddyWatches);
    CHECK(watch.player.id == "B-1");
    CHECK(keys("b").what == What::BuddyPlays);
    CHECK(keys("l").what == What::BuddyLeaves);               // No bets to bring down
    bet(2);
    CHECK(keys("l").what == What::Nothing);
    CHECK(title() == "Arthur Leaves Table?");
    CHECK(keys("y").what == What::BuddyLeaves);
    CHECK(title() == "Arthur");
    (void) menu.key(table, MenuItem::escape);

    (void) keys("2");
    CHECK(keys("w").what == What::Nothing);                   // Not at the table
    const TableAction join = keys("j");
    CHECK(join.what == What::BuddyJoins);
    CHECK(join.player.id == "B-2");
    for (auto& seat : table.seats) seat = ShownPlayer{.name = "Somebody"};
    CHECK(keys("j").what == What::Nothing);
    CHECK(whyNot == "The table is full.");
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "TablePages:goes to another table")
{
    CHECK(game("t1").what == What::Nothing);
    CHECK(whyNot == "You are at this table.");
    const TableAction go = keys("2");
    CHECK(go.what == What::SwitchTable);
    CHECK(go.table.id == "T-2");
    CHECK(go.table.buddiesFollow);
    CHECK_FALSE(menu.isOpen());

    table.buddyFollow = BuddyFollow::Stay;
    CHECK_FALSE(game("t2").table.buddiesFollow);

    bet(1);
    CHECK(game("t2").what == What::Nothing);
    CHECK(title() == "Switch to High Roller?");
    const TableAction sure = keys("y");
    CHECK(sure.what == What::SwitchTable);
    CHECK_FALSE(sure.table.buddiesFollow);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "BuddyPages:they can roll by themselves")
{
    (void) game("u");
    CHECK_FALSE(whyNot.empty());                              // Nothing to pause
    (void) menu.key(table, MenuItem::escape);

    const TableAction on = game("brb");
    CHECK(on.what == What::SetBuddyRolls);
    CHECK(on.buddyRolls.automation);
    CHECK(on.buddyRolls.rollDelay == 10.0);
    CHECK(title() == "Buddy Rolls");                          // It stays
    table.buddyRolls = on.buddyRolls;
    CHECK_FALSE(keys("s").buddyRolls.idleStop);

    (void) keys("d");
    CHECK(menu.isTyping());
    CHECK(type("1").what == What::Nothing);                   // Too short
    CHECK(menu.isTyping());
    (void) menu.key(table, Gui::EntryWindow::backspace);
    CHECK(type("4x").what == What::Nothing);
    (void) menu.key(table, Gui::EntryWindow::backspace);
    (void) menu.key(table, Gui::EntryWindow::backspace);
    const TableAction delay = type("4.5");
    CHECK(delay.what == What::SetBuddyRolls);
    CHECK(delay.buddyRolls.rollDelay == 4.5);
    CHECK(delay.buddyRolls.automation);
    CHECK_FALSE(menu.isTyping());
    (void) keys("i");
    CHECK(type("20").buddyRolls.idleMinutes == 20.0);
    (void) keys("m");
    (void) menu.key(table, Gui::EntryWindow::escape);
    CHECK(title() == "Buddy Rolls");
    (void) menu.key(table, MenuItem::escape);
    CHECK(title() == "Buddies");
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(GameMenu, "TablePages:what the buddies do")
{
    CHECK(game("tb").what == What::Nothing);
    CHECK(menu.menu(table, {}).items[0].marked);
    const TableAction set = keys("3");
    CHECK(set.what == What::SetBuddyFollow);
    CHECK((set.table.follow == BuddyFollow::Ask));             // No text for doctest
    CHECK(title() == "Switch Table");

    table.buddyFollow = BuddyFollow::Ask;
    CHECK(keys("2").what == What::Nothing);
    CHECK(keys("l").what == What::SwitchTable);
    CHECK_FALSE(menu.isOpen());
    CHECK_FALSE(game("t2l").table.buddiesFollow);
    CHECK(game("t2y").table.buddiesFollow);
    table.seated.clear();                                     // Nobody to ask about
    CHECK(game("t2").what == What::SwitchTable);
}

//----------------------------------------------------------------

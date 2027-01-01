//----------------------------------------------------------------
//
// File: RollMenuTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/DeepRolls.h>
#include <gui/table/RollHistory.h>
#include <gui/table/RollMenu.h>
#include <doctest/doctest.h>
#include <algorithm>

using Ctrl::RollHistoryFormat;
using Gui::RollMenu;
using Gui::ShownTable;
using What = Gui::TableAction::What;

//----------------------------------------------------------------

TEST_CASE("RollMenu:the formats are on a page of their own")
{
    RollMenu   menu;
    ShownTable table;
    table.rollFormat = RollHistoryFormat::DiceJoined;
    CHECK(menu.key(table, 'f').action.what == What::Nothing);
    CHECK_FALSE(menu.isOpen());

    menu.open({100.0f, 60.0f});
    CHECK(menu.menu(table, {RollMenu::Window::DeepRolls}).items[1].marked);           // The window is open
    CHECK_FALSE(menu.menu(table).items[1].marked);
    CHECK(menu.key(table, 'f').action.what == What::Nothing);
    const Gui::Menu formats = menu.menu(table);
    REQUIRE(formats.items.size() == 5);
    CHECK(formats.items[0].words == "7 8 6 10");
    CHECK(formats.items[1].words == "7,8,6,10");
    CHECK(formats.items[2].words == "7(34) 8(44) 6(51) 10(64)");
    CHECK(formats.items[3].words == "7(3,4) 8(4,4) 6(5,1) 10(6,4)");
    CHECK(std::ranges::count(formats.items, true, &Gui::MenuItem::marked) == 1);
    CHECK(formats.items[2].marked);

    (void) menu.key(table, Gui::MenuItem::escape);           // Back,
    CHECK(menu.isOpen());
    CHECK(menu.menu(table).title == "Roll History");
    (void) menu.key(table, 'f');
    const auto chosen = menu.key(table, '4');
    CHECK(chosen.action.what == What::SetRollFormat);
    CHECK(chosen.action.rollFormat == RollHistoryFormat::DiceComma);
    CHECK_FALSE(chosen.window);
    CHECK_FALSE(menu.isOpen());

    menu.open({100.0f, 60.0f});                              // On the first page again
    CHECK(menu.menu(table).title == "Roll History");
    (void) menu.key(table, Gui::MenuItem::escape);           // then closed
    CHECK_FALSE(menu.isOpen());
    menu.open({100.0f, 60.0f});
    (void) menu.press(table, {1500.0f, 900.0f});
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the roll history has a menu and a window")
{
    Gui::BetMaker maker(Gui::TableStyle::royalBlue());
    ShownTable    table;
    const sf::Vector2f bar = Gui::rollHistoryArea().getCenter();
    const auto& window = maker.deepRollsWindow();

    maker.pressRight(table, bar);
    CHECK(maker.menuOpen());
    CHECK(maker.key(table, 'r').what == What::Nothing);      // Does not roll
    (void) maker.key(table, 'd');
    CHECK_FALSE(maker.menuOpen());
    REQUIRE(window.isOpen());

    // It takes the clicks and stays open during a roll
    const sf::Vector2f inside = window.area().getCenter();
    CHECK(maker.press(table, inside).what == What::Nothing);
    maker.pressRight(table, inside);
    CHECK_FALSE(maker.menuOpen());
    ShownTable next = table;
    next.rolls = 1;
    maker.tableChanged(table, next);
    CHECK(window.isOpen());

    // Escape closes the front one first
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    REQUIRE(maker.progressiveWindow().isOpen());
    (void) maker.key(table, Gui::MenuItem::escape);
    CHECK_FALSE(maker.progressiveWindow().isOpen());
    CHECK(window.isOpen());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    (void) maker.key(table, 't');                            // The payouts, in front
    maker.pressRight(table, bar);
    (void) maker.key(table, 'd');                            // To the front again
    REQUIRE(window.isOpen());
    (void) maker.key(table, Gui::MenuItem::escape);
    CHECK_FALSE(window.isOpen());
    CHECK(maker.onPayouts());

    maker.pressRight(table, bar);                            // The menu closes it, too
    (void) maker.key(table, 'd');
    REQUIRE(window.isOpen());
    maker.pressRight(table, bar);
    (void) maker.key(table, 'd');
    CHECK_FALSE(window.isOpen());

    maker.pressRight(table, bar);
    (void) maker.key(table, 'h');
    CHECK(maker.takeStatistics());                           // In their own window
    CHECK_FALSE(window.isOpen());

    maker.pressRight(table, bar);
    maker.tableChanged(table, next);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("DeepRolls:the rolls go down each column, inside the window")
{
    namespace Deep = Gui::DeepRolls;
    CHECK(Deep::cell(1).position.x == Deep::cell(0).position.x);
    CHECK(Deep::cell(1).position.y >  Deep::cell(0).position.y);
    CHECK(Deep::cell(Deep::rows).position.y == Deep::cell(0).position.y);
    CHECK(Deep::cell(Deep::rows).position.x >  Deep::cell(0).position.x);
    const sf::FloatRect last = Deep::cell(Deep::rows * Deep::columns - 1);
    CHECK(last.position.x + last.size.x <= Deep::size.x);
    CHECK(last.position.y + last.size.y <= Deep::size.y - 40.0f);
}

//----------------------------------------------------------------

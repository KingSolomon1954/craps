//----------------------------------------------------------------
//
// File: BetMenuTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMenu.h>
#include <gui/table/TableLayout.h>
#include <doctest/doctest.h>
#include <algorithm>
#include <set>

using Gui::BetMenu;
using Gui::MenuItem;
using Gui::ShownTable;
using Ctrl::BetFlags::Change;
using What = Gui::TableAction::What;

namespace {

ShownTable
sample()
{
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 10};
    table.offers =
    {
        {.name = BetName::Place, .number = 6, .minimum = 6, .maximum = 600,
         .multiple = 6, .current = 24, .lastFill = 30, .betId = 7, .betNow = 24,
         .removable = true, .takesFlags = true, .flags = {Change::NotWorking}},
        {.name = BetName::PassLine, .odds = true, .minimum = 5, .maximum = 50,
         .multiple = 5, .current = 20, .betId = 8, .betNow = 10, .oddsNow = 20,
         .takesFlags = true},
        {.name = BetName::Field, .minimum = 5, .maximum = 500, .lastFill = 25}
    };
    return table;
}

std::string
whyNot(const Gui::Menu& menu, char key)
{
    const auto item = menu.itemFor(key);
    REQUIRE(item);
    return menu.items[*item].whyNot;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("BetMenu:keys choose, and most choices close it")
{
    const ShownTable table = sample();
    BetMenu menu;
    CHECK(menu.key(table, 'x').action.what == What::Nothing);   // Not open

    menu.open(table.offers[0], {100.0f, 100.0f});
    CHECK(menu.isAbout(table.offers[0]));
    CHECK(menu.key(table, 'z').action.what == What::Nothing);
    CHECK(menu.isOpen());
    const Gui::TableAction fill = menu.key(table, 'f').action;
    CHECK(fill.what       == What::Bet);
    CHECK(fill.bet.total  == 30);                               // $6 more, of $10
    CHECK_FALSE(menu.isOpen());

    menu.open(table.offers[0], {});
    const Gui::TableAction remove = menu.key(table, 'x').action;
    CHECK(remove.what      == What::RemoveBet);
    CHECK(remove.bet.betId == 7);

    menu.open(table.offers[1], {});
    const Gui::TableAction odds = menu.key(table, 'o').action;
    CHECK(odds.what      == What::Bet);
    CHECK(odds.bet.odds);
    CHECK(odds.bet.betId == 8);
    CHECK(odds.bet.total == 0);

    menu.open(table.offers[0], {});
    const Gui::TableAction flag = menu.key(table, '4').action;
    CHECK(flag.what         == What::SetFlags);
    CHECK(flag.bet.betId    == 7);
    CHECK(flag.flags.change == Change::WorkingNextRoll);
    CHECK_FALSE(flag.flags.allBets);

    menu.open(table.offers[0], {});
    CHECK(menu.key(table, MenuItem::escape).action.what == What::Nothing);
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMenu:the page for all bets")
{
    const ShownTable table = sample();
    BetMenu menu;
    menu.open(table.offers[2], {});                    // Works from any location
    (void) menu.key(table, 'g');
    CHECK(menu.menu(table).title == "All Bets");
    (void) menu.key(table, MenuItem::escape);          // Back, not closed
    REQUIRE(menu.isOpen());
    CHECK(menu.menu(table).title == "Field");
    (void) menu.key(table, 'g');
    const Gui::TableAction all = menu.key(table, '1').action;
    CHECK(all.what == What::SetFlags);
    CHECK(all.flags.allBets);
    CHECK(all.flags.change == Change::NotWorking);
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMenu:what does not apply is grey and says why")
{
    ShownTable table = sample();
    BetMenu menu;
    menu.open(table.offers[2], {});                    // Field, no bet
    CHECK(menu.key(table, 'x').whyNot == "You have no bet here.");
    CHECK(menu.isOpen());                              // A grey item leaves it open
    const Gui::Menu field = menu.menu(table);
    CHECK(whyNot(field, 'f') == "Your balance is only $10.");
    CHECK_FALSE(whyNot(field, 'o').empty());
    CHECK_FALSE(whyNot(field, '1').empty());
    CHECK(whyNot(field, 'g').empty());

    menu.open(table.offers[1], {});                    // Pass Line with its number
    const Gui::Menu line = menu.menu(table);
    CHECK(line.title == "Pass Line odds");
    CHECK(whyNot(line, 'f') == "There is no last fill for this bet yet.");
    CHECK(whyNot(line, 'x') == "This bet has to stay until it wins or loses.");
    CHECK(whyNot(line, 'o').empty());
    CHECK(whyNot(line, '1').empty());

    menu.open(table.offers[0], {});
    const Gui::Menu place = menu.menu(table);
    CHECK(place.items[*place.itemFor('1')].marked);
    CHECK_FALSE(place.items[*place.itemFor('5')].marked);
    CHECK_FALSE(whyNot(place, 'o').empty());

    CHECK_FALSE(whyNot(place, 'u').empty());                // No odds, so no AutoOdds
    CHECK_FALSE(whyNot(line, 'u').empty());                 // No point yet
    CHECK(whyNot(place, 'q').empty());
    CHECK_FALSE(whyNot(field, 'q').empty());
    CHECK(whyNot(field, 'a').empty());
    const BetMenu::Choice ask = menu.key(table, 'a');
    CHECK(ask.ask == Gui::BetEntry::Kind::Amount);
    CHECK_FALSE(menu.isOpen());
    menu.open(table.offers[0], {});

    table.offers[0].current = 30;
    CHECK_FALSE(whyNot(menu.menu(table), 'f').empty());    // Already there
}

//----------------------------------------------------------------

TEST_CASE("Menu:the mouse, and staying on the screen")
{
    const ShownTable table = sample();
    BetMenu menu;
    const sf::Vector2f corner{1900.0f, 1070.0f};
    menu.open(table.offers[0], corner);
    const Gui::Menu shown = menu.menu(table);
    const sf::FloatRect area = shown.area(corner);
    CHECK(area.position.x + area.size.x <= Gui::TableLayout::screen.x);
    CHECK(area.position.y + area.size.y <= Gui::TableLayout::screen.y);

    // Every item once, from the top down, and no key twice
    std::set<char> keys;
    std::size_t    found = 0;
    for (const MenuItem& item : shown.items)
    {
        if (item.key == 0) continue;
        ++found;
        CHECK(keys.insert(item.key).second);
    }
    std::set<std::size_t> hit;
    for (float y = area.position.y; y < area.position.y + area.size.y; y += 4.0f)
    {
        if (const auto i = shown.itemAt(corner, {area.getCenter().x, y})) hit.insert(*i);
    }
    CHECK(hit.size() == found);

    CHECK(menu.press(table, area.position + sf::Vector2f{5.0f, 5.0f}).action.what ==
          What::Nothing);                              // The title
    CHECK(menu.isOpen());
    CHECK(menu.press(table, {5.0f, 5.0f}).action.what == What::Nothing);
    CHECK_FALSE(menu.isOpen());                        // Outside
}

//----------------------------------------------------------------

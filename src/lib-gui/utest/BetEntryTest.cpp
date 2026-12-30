//----------------------------------------------------------------
//
// File: BetEntryTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetEntry.h>
#include <doctest/doctest.h>
#include <string>

using Gui::BetEntry;
using Gui::EntryWindow;
using Gui::MenuItem;
using Gui::ShownTable;
using Gui::TableAction;
using Kind = Gui::BetEntry::Kind;
using What = Gui::TableAction::What;

namespace {

ShownTable
sample()
{
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 100};
    table.offers =
    {
        {.name = BetName::Place, .number = 6, .minimum = 12, .maximum = 600,
         .multiple = 6, .current = 24, .betId = 7, .betNow = 24},
        {.name = BetName::PassLine, .odds = true, .minimum = 5, .maximum = 50,
         .multiple = 5, .current = 20, .betId = 8, .betNow = 10, .oddsNow = 20,
         .autoPoint = 8, .autoOdds = "3x"},
        {.name = BetName::Come, .number = 5, .odds = true, .minimum = 5, .maximum = 50,
         .current = 20, .betId = 9, .betNow = 10, .oddsNow = 20, .autoPoint = 5}
    };
    return table;
}

TableAction
enter(BetEntry& entry, const ShownTable& table, const std::string& text)
{
    for (char c : text) entry.type(static_cast<char32_t>(c));
    return entry.key(table, EntryWindow::enter);
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("BetEntry:an amount is what the bet becomes")
{
    const ShownTable table = sample();
    BetEntry entry;
    CHECK(entry.key(table, EntryWindow::enter).what == What::Nothing);   // Not open

    entry.open(Kind::Amount, table, table.offers[0], {});
    CHECK(entry.isTyping());
    CHECK(entry.isAbout(table.offers[0]));
    CHECK(entry.window().text() == "24");
    CHECK(enter(entry, table, "31").what == What::Nothing);
    CHECK(entry.window().whyNot() == "$31 is not a multiple of $6.");
    REQUIRE(entry.isOpen());
    CHECK(enter(entry, table, "2").what == What::Nothing);               // 312
    CHECK(entry.window().whyNot() == "Your balance is only $100.");
    (void) entry.key(table, EntryWindow::backspace);
    (void) entry.key(table, EntryWindow::backspace);
    (void) entry.key(table, EntryWindow::backspace);
    CHECK(enter(entry, table, "").what == What::Nothing);
    CHECK(entry.window().whyNot() == "Type an amount.");
    const TableAction less = enter(entry, table, "18");                  // Less is fine
    CHECK(less.what      == What::Bet);
    CHECK(less.bet.total == 18);
    CHECK_FALSE(less.bet.odds);
    CHECK_FALSE(entry.isOpen());

    entry.open(Kind::Amount, table, table.offers[1], {});
    const TableAction odds = enter(entry, table, "45");
    CHECK(odds.bet.odds);
    CHECK(odds.bet.betId == 8);
    CHECK(odds.bet.total == 45);

    entry.open(Kind::Amount, table, table.offers[0], {});
    CHECK(enter(entry, table, "").what == What::Nothing);                // As it was
    CHECK_FALSE(entry.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetEntry:AutoOdds as a multiple, dollars, the most or none")
{
    const ShownTable table = sample();
    BetEntry entry;
    const auto set = [&](const std::string& text)
    {
        entry.open(Kind::AutoOdds, table, table.offers[1], {});
        CHECK(entry.window().text() == "3x");
        return enter(entry, table, text);
    };
    const TableAction times = set("5x");
    CHECK(times.what              == What::SetAutoOdds);
    CHECK(times.bet.name          == BetName::PassLine);
    CHECK(times.autoOdds.point    == 8);
    CHECK(times.autoOdds.multiple == 5);
    CHECK(set("$40").autoOdds.amount == 40);
    CHECK(set("max").autoOdds.most);

    const TableAction none = set("0");
    CHECK(none.what == What::SetAutoOdds);
    CHECK(none.autoOdds.multiple + none.autoOdds.amount == 0);
    CHECK_FALSE(none.autoOdds.most);

    CHECK(set("lots").what == What::Nothing);
    CHECK(entry.isOpen());
    CHECK_FALSE(entry.window().whyNot().empty());
}

//----------------------------------------------------------------

TEST_CASE("BetEntry:a QuickBet, new or one there is")
{
    ShownTable table = sample();
    BetEntry entry;
    entry.open(Kind::QuickBet, table, table.offers[1], {});              // None yet
    CHECK(entry.isTyping());
    CHECK(enter(entry, table, "  ").what == What::Nothing);
    CHECK(entry.isOpen());
    const TableAction made = enter(entry, table, "My line ");
    CHECK(made.what           == What::SaveQuickBet);
    CHECK(made.quickBet.entry == "My line");
    CHECK(made.quickBet.isNew);
    CHECK(made.quickBet.odds  == 20);
    CHECK(made.bet.total      == 10);

    table.quickBets = {{"My line", "PassLine $10"}, {"Inside", "Place 6 $12"}};
    entry.open(Kind::QuickBet, table, table.offers[0], {});
    CHECK_FALSE(entry.isTyping());
    const TableAction added = entry.key(table, '2');
    CHECK(added.what           == What::SaveQuickBet);
    CHECK(added.quickBet.entry == "Inside");
    CHECK_FALSE(added.quickBet.isNew);
    CHECK(added.quickBet.odds  == 0);
    CHECK(added.bet.number     == 6);
    CHECK(added.bet.total      == 24);
    CHECK_FALSE(entry.isOpen());

    // A Come bet starts without its number, and its odds cannot be saved
    entry.open(Kind::QuickBet, table, table.offers[2], {});
    const TableAction come = entry.key(table, '1');
    CHECK(come.bet.number    == 0);
    CHECK(come.quickBet.odds == 0);

    entry.open(Kind::QuickBet, table, table.offers[0], {});
    (void) entry.key(table, 'n');
    CHECK(entry.isTyping());
    CHECK(enter(entry, table, "INSIDE").what == What::Nothing);
    CHECK(entry.window().whyNot() == "There already is a QuickBet named Inside.");
    (void) entry.key(table, EntryWindow::escape);                        // To the list
    CHECK(entry.isOpen());
    CHECK_FALSE(entry.isTyping());
    (void) entry.key(table, MenuItem::escape);
    CHECK_FALSE(entry.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetEntry:there is a key for each QuickBet there can be")
{
    ShownTable table = sample();
    for (int i = 0; i < 20; ++i) table.quickBets.push_back({"Q" + std::to_string(i), ""});
    BetEntry entry;
    entry.open(Kind::QuickBet, table, table.offers[0], {1900.0f, 1070.0f});
    const Gui::Menu menu = entry.quickBets(table);
    CHECK(menu.items.size() == 22);
    CHECK(menu.area({1900.0f, 1070.0f}).position.y >= 0.0f);
    CHECK_FALSE(menu.items[*menu.itemFor('n')].whyNot.empty());          // Full
    CHECK(entry.key(table, 'n').what == What::Nothing);
    CHECK_FALSE(entry.isTyping());
    CHECK(entry.key(table, 'k').quickBet.entry == "Q19");
}

//----------------------------------------------------------------

TEST_CASE("BetEntry:the statistics close with Escape or a click")
{
    const ShownTable table = sample();
    BetEntry entry;
    entry.open(Kind::Stats, table, table.offers[0], {});
    CHECK_FALSE(entry.isTyping());
    CHECK(entry.key(table, 'x').what == What::Nothing);
    CHECK(entry.isOpen());
    (void) entry.key(table, MenuItem::escape);
    CHECK_FALSE(entry.isOpen());
    entry.open(Kind::Stats, table, table.offers[0], {});
    CHECK(entry.press(table, {900.0f, 900.0f}).what == What::Nothing);
    CHECK_FALSE(entry.isOpen());
}

//----------------------------------------------------------------

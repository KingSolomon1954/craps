//----------------------------------------------------------------
//
// File: TopMenuTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/TopMenu.h>
#include <doctest/doctest.h>

using Gui::BetMaker;
using Gui::MenuItem;
using Gui::ShownTable;
using Gui::TopMenu;
using Does = Gui::TopMenu::Does;
using Name = Gui::TopMenu::Name;
using What = Gui::TableAction::What;

namespace {

ShownTable
sample()
{
    ShownTable table;
    table.userId = "P-1";
    table.seats[ShownTable::userSeat] =
        Gui::ShownPlayer{.name = "Ivy", .id = "P-1", .balance = 500, .isUser = true};
    table.offers =
    {
        {.name = BetName::PassLine, .minimum = 10, .maximum = 2000, .lastFill = 25},
        {.name = BetName::Come, .whyNot = "There is no point yet."},
        {.name = BetName::DontPass, .minimum = 10, .maximum = 2000},
        {.name = BetName::DontCome, .minimum = 10, .maximum = 2000, .lastFill = 900}
    };
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("TopMenu:the names open their menus")
{
    const ShownTable table = sample();
    TopMenu menu;
    CHECK(TopMenu::nameFor('v') == Name::View);
    CHECK_FALSE(TopMenu::nameFor('x'));
    CHECK_FALSE(TopMenu::nameAt({960.0f, 20.0f}));            // The table's name
    menu.hover(TopMenu::area(Name::View).getCenter());
    CHECK_FALSE(menu.isOpen());                               // Only with one open

    menu.open(Name::Game);
    CHECK(menu.menu(table, {}).title == "Game");
    menu.hover(TopMenu::area(Name::View).getCenter());
    CHECK(menu.menu(table, {}).title == "View");
    (void) menu.press(table, TopMenu::area(Name::Betting).getCenter());
    CHECK(menu.menu(table, {}).title == "Betting");
    (void) menu.press(table, TopMenu::area(Name::Betting).getCenter());
    CHECK_FALSE(menu.isOpen());
    menu.open(Name::Stats);
    (void) menu.press(table, {900.0f, 900.0f});
    CHECK_FALSE(menu.isOpen());
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:what the items do")
{
    ShownTable table = sample();
    TopMenu menu;
    const auto choose = [&](Name name, const std::string& keys)
    {
        menu.open(name);
        TopMenu::Choice choice;
        for (char key : keys) choice = menu.key(table, key);
        return choice;
    };
    CHECK(choose(Name::View, "p").does == Does::Progressive);
    CHECK(choose(Name::View, "d").does == Does::DeepRolls);
    CHECK(choose(Name::Stats, "h").does == Does::ShooterHands);
    CHECK(choose(Name::View, "o").does == Does::OnlyMyBets);
    CHECK(choose(Name::View, "a").does == Does::AllBets);
    CHECK(choose(Name::Stats, "d").does == Does::DiceStats);
    CHECK(choose(Name::View, "t").does == Does::BetTips);
    CHECK(choose(Name::Game, "k").does == Does::HotKeys);
    CHECK(choose(Name::Help, "q").does == Does::QuickStart);
    CHECK(choose(Name::Help, "b").does == Does::BasicRules);
    CHECK(choose(Name::Help, "u").does == Does::UserGuide);
    CHECK(choose(Name::Help, "a").does == Does::About);
    CHECK(choose(Name::Game, "r").action.what == What::Roll);
    CHECK_FALSE(menu.isOpen());

    CHECK_FALSE(choose(Name::Betting, "u").whyNot.empty());   // Grey, and it stays
    CHECK(menu.isOpen());
    table.canUndo = true;
    CHECK(choose(Name::Betting, "u").action.what == What::Undo);
    table.offers[0].takesFlags = true;
    const Gui::TableAction flags = choose(Name::Betting, "g3").action;
    CHECK(flags.what == What::SetFlags);
    CHECK(flags.flags.allBets);
    CHECK(flags.flags.change == Ctrl::BetFlags::Change::Working);

    const Gui::TableAction speed = choose(Name::Game, "ao").action;
    CHECK(speed.what == What::SetAnimationSpeed);
    CHECK((speed.animationSpeed == Ctrl::AnimationSpeed::Off));
    CHECK_FALSE(menu.isOpen());
    const TopMenu::Choice stay = choose(Name::Game, "d4");
    CHECK(stay.diceStay == 4.0f);
    CHECK(stay.action.what == What::Nothing);
    CHECK_FALSE(menu.isOpen());
    CHECK((choose(Name::Game, "hb").hand.style == Gui::ThrowStyle::Backhand));
    CHECK(menu.isOpen());                                     // The skin tone may be next
    CHECK((menu.key(table, '3').hand.skin == Gui::SkinTone::Dark));
    CHECK(menu.menu(table, {.hand = {Gui::ThrowStyle::Lob, Gui::SkinTone::Dark}}).items[4].marked);
    (void) menu.key(table, MenuItem::escape);
    CHECK(menu.menu(table, {}).title == "Game");
    (void) choose(Name::Game, "f");
    CHECK(menu.menu(table, {}).title == "Format Roll History");
    (void) menu.key(table, MenuItem::escape);
    CHECK(menu.menu(table, {}).title == "Game");
    (void) menu.key(table, 'f');
    const char key = menu.menu(table, {}).items[1].key;
    CHECK(menu.key(table, key).action.what == What::SetRollFormat);
    CHECK_FALSE(menu.isOpen());

    menu.open(Name::View);
    table.focus = ShownTable::userSeat;
    const Gui::Menu view = menu.menu(table, {.deepRolls = true});
    CHECK_FALSE(view.items[0].marked);
    CHECK(view.items[1].marked);
    CHECK(view.items[2].marked);
    CHECK_FALSE(view.items[3].marked);
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:the list of QuickBets")
{
    ShownTable table = sample();
    BetMaker   maker(Gui::TableStyle::royalBlue());
    (void) maker.key(table, 'q');                             // There are none
    CHECK_FALSE(maker.menuOpen());
    REQUIRE(maker.notice());
    CHECK_FALSE(maker.notice()->good);

    table.quickBets = {{"Inside", "Place 6 $12", {{{BetName::Place, 6}, "Place 6 $12", 12}}},
                       {"Line", "PassLine $10", {{{BetName::PassLine, 0}, "PassLine $10", 10}}}};
    (void) maker.key(table, 'q');
    CHECK(maker.menuOpen());
    (void) maker.key(table, MenuItem::escape);                // At once, no Betting menu
    CHECK_FALSE(maker.menuOpen());
    (void) maker.key(table, 'q');
    const Gui::TableAction apply = maker.key(table, '2');
    CHECK(apply.what == What::ApplyQuickBet);
    CHECK(apply.quickBet.entry == "Line");
    CHECK_FALSE(maker.menuOpen());

    (void) maker.key(table, 'b');
    (void) maker.key(table, 'q');
    (void) maker.key(table, MenuItem::escape);                // Back to Betting
    CHECK(maker.menuOpen());
    (void) maker.key(table, MenuItem::escape);

    // Its bets show when those of another player are shown alone
    table.seats[2] = Gui::ShownPlayer{.name = "Arthur", .id = "P-2"};
    (void) maker.applyFocus(table);
    CHECK(table.fresh.empty());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'o');
    (void) maker.key(table, 'q');
    (void) maker.key(table, '1');
    (void) maker.applyFocus(table);
    REQUIRE(table.fresh.size() == 1);
    CHECK(table.fresh[0] == Gui::BetPlace{BetName::Place, 6});
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:edits the QuickBets")
{
    ShownTable table = sample();
    table.quickBets =
        {{"Inside", "Place 6 $12, Place 8 $12",
          {{{BetName::Place, 6}, "Place 6 $12", 12}, {{BetName::Place, 8}, "Place 8 $12", 12}}},
         {"Line", "PassLine $10", {{{BetName::PassLine, 0}, "PassLine $10", 10}}}};
    BetMaker maker(Gui::TableStyle::royalBlue());
    const auto keys = [&](const std::string& all)
    {
        Gui::TableAction last;
        for (char key : all) last = maker.key(table, key);
        return last;
    };
    const auto type = [&](const std::string& words)
    {
        for (char c : words) maker.type(static_cast<char32_t>(c));
        return maker.key(table, Gui::EntryWindow::enter);
    };
    CHECK(keys("be1").what == What::Nothing);                 // Betting, Edit, Inside
    (void) keys("2a");                                        // Place 8, its amount
    REQUIRE(maker.isTyping());
    CHECK(type("0").what == What::Nothing);
    CHECK(maker.isTyping());
    const Gui::TableAction amount = type("30");
    CHECK(amount.what == What::SetQuickBetAmount);
    CHECK(amount.quickBet.entry == "Inside");
    CHECK(amount.quickBet.index == 1);
    CHECK(amount.quickBet.amount == 30);
    CHECK_FALSE(maker.isTyping());

    const Gui::TableAction out = keys("1x");                  // Still at Inside
    CHECK(out.what == What::RemoveFromQuickBet);
    CHECK(out.quickBet.index == 0);

    (void) keys("n");
    REQUIRE(maker.isTyping());
    CHECK(type("LINE").what == What::Nothing);                // Another one's name
    (void) maker.key(table, MenuItem::escape);
    (void) keys("n");
    const Gui::TableAction renamed = type("inside");          // Only the capital is new
    CHECK(renamed.what == What::RenameQuickBet);
    CHECK(renamed.quickBet.entry == "Inside");
    CHECK(renamed.quickBet.newName == "inside");

    (void) keys("2");                                         // Line, from the list
    CHECK(keys("1x").what == What::Nothing);                  // Its only bet
    REQUIRE(maker.notice());
    CHECK_FALSE(maker.notice()->good);
    (void) maker.key(table, MenuItem::escape);
    CHECK(keys("x").what == What::Nothing);                   // Asks
    const Gui::TableAction gone = keys("y");
    CHECK(gone.what == What::DeleteQuickBet);
    CHECK(gone.quickBet.entry == "Line");

    (void) maker.key(table, MenuItem::escape);                // The list, then Betting
    CHECK(maker.menuOpen());
    (void) maker.key(table, MenuItem::escape);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:takes down a bet")
{
    ShownTable table = sample();
    BetMaker   maker(Gui::TableStyle::royalBlue());
    (void) maker.key(table, 'b');
    (void) maker.key(table, 'x');
    CHECK_FALSE(maker.notice()->good);                        // There are none
    table.offers[0].betId     = 4;
    table.offers[0].betNow    = 10;
    table.offers[0].removable = true;
    (void) maker.key(table, 'x');
    const Gui::TableAction down = maker.key(table, '1');
    CHECK(down.what == What::RemoveBet);
    CHECK(down.bet.betId == 4);
    CHECK_FALSE(maker.menuOpen());

    (void) maker.key(table, 'b');                             // All of them asks first
    (void) maker.key(table, 'x');
    CHECK(maker.key(table, 'x').what == What::Nothing);
    CHECK(maker.key(table, 'x').what == What::Nothing);
    CHECK(maker.menuOpen());
    CHECK(maker.key(table, 'y').what == What::TakeDownAll);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:the AutoOdds")
{
    ShownTable table = sample();
    table.autoOdds = {.on = true, .anySet = false,
                      .bets = {{BetName::PassLine, "6:5x",
                                {"none", "none", "5x", "none", "none", "none"}}}};
    BetMaker maker(Gui::TableStyle::royalBlue());
    (void) maker.key(table, 'b');
    (void) maker.key(table, 'a');
    const Gui::TableAction off = maker.key(table, 't');
    CHECK(off.what == What::SwitchAutoOdds);
    CHECK_FALSE(off.autoOdds.on);
    CHECK(maker.menuOpen());                                  // Shows what became of it
    CHECK(maker.key(table, '3').what == What::PresetAutoOdds);

    (void) maker.key(table, 'x');                             // Nothing to clear
    CHECK(maker.key(table, 'y').what == What::Nothing);
    table.autoOdds.anySet = true;
    (void) maker.key(table, 'x');
    CHECK(maker.key(table, 'y').what == What::ClearAutoOdds);

    (void) maker.key(table, 'p');
    (void) maker.key(table, '6');
    REQUIRE(maker.isTyping());
    const Gui::TableAction same = maker.key(table, Gui::EntryWindow::enter);
    CHECK(same.what == What::SetAutoOdds);
    CHECK(same.bet.name == BetName::PassLine);
    CHECK(same.autoOdds.point == 6);
    CHECK(same.autoOdds.multiple == 5);                       // It starts with what is set
    CHECK_FALSE(maker.isTyping());

    (void) maker.key(table, '0');                             // Point 10
    for (char32_t c : U"nonsense") if (c) maker.type(c);
    CHECK(maker.key(table, Gui::EntryWindow::enter).what == What::Nothing);
    CHECK(maker.isTyping());
    (void) maker.key(table, MenuItem::escape);
    (void) maker.key(table, 'a');
    for (char32_t c : U"max") if (c) maker.type(c);
    const Gui::TableAction all = maker.key(table, Gui::EntryWindow::enter);
    CHECK(all.autoOdds.point == 0);
    CHECK(all.autoOdds.most);

    (void) maker.key(table, MenuItem::escape);                // Points, AutoOdds, Betting
    (void) maker.key(table, MenuItem::escape);
    (void) maker.key(table, MenuItem::escape);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("TopMenu:asks before it quits")
{
    const ShownTable table = sample();
    BetMaker maker(Gui::TableStyle::royalBlue());
    (void) maker.key(table, 'g');
    (void) maker.key(table, 'q');
    CHECK(maker.menuOpen());
    (void) maker.key(table, MenuItem::escape);
    CHECK_FALSE(maker.menuOpen());
    (void) maker.key(table, 'g');
    (void) maker.key(table, 'q');
    CHECK(maker.key(table, 'y').what == What::Quit);

    // The window is closed, and closed again without an answer
    maker.pressRight(table, Gui::TableLayout().find(BetName::PassLine)->area.getCenter());
    CHECK(maker.closeGame().what == What::Nothing);
    CHECK(maker.menuOpen());
    ShownTable next = table;
    next.rolls = 1;
    maker.tableChanged(table, next);
    CHECK(maker.menuOpen());                                  // Still asks
    CHECK(maker.closeGame().what == What::Quit);
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:a key bets as a click does")
{
    ShownTable table = sample();
    BetMaker   maker(Gui::TableStyle::royalBlue());
    const Gui::TableAction pass = maker.key(table, 'p');      // The last fill
    CHECK(pass.what      == What::Bet);
    CHECK(pass.bet.name  == BetName::PassLine);
    CHECK(pass.bet.total == 25);

    CHECK(maker.key(table, 'c').what == What::Nothing);       // Not allowed
    REQUIRE(maker.notice());
    CHECK(maker.notice()->words == "There is no point yet.");

    CHECK(maker.key(table, 'd').what == What::Nothing);       // No last fill, so ask
    REQUIRE(maker.isTyping());
    maker.type(U'1');
    maker.type(U'5');
    const Gui::TableAction typed = maker.key(table, Gui::EntryWindow::enter);
    CHECK(typed.what      == What::Bet);
    CHECK(typed.bet.name  == BetName::DontPass);
    CHECK(typed.bet.total == 15);

    CHECK(maker.key(table, 'k').what == What::Nothing);       // More than there is
    CHECK_FALSE(maker.menuOpen());
    CHECK_FALSE(maker.notice()->good);

    table.offers[0].current = 25;                             // Twice does not double it
    CHECK(maker.key(table, 'p').what == What::Nothing);
    CHECK_FALSE(maker.menuOpen());
    (void) maker.press(table, Gui::ChipStrip::chipCenter(1));
    CHECK(maker.key(table, 'p').bet.total == 30);             // Chips add to it
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the View menu and what it opens")
{
    ShownTable table = sample();
    BetMaker   maker(Gui::TableStyle::royalBlue());
    (void) maker.press(table, TopMenu::area(Name::View).getCenter());
    CHECK(maker.key(table, 'r').what == What::Nothing);       // The menu has the keys
    maker.moveMouse(TopMenu::area(Name::Stats).getCenter());
    (void) maker.key(table, 'd');
    CHECK(maker.takeStatistics() == Gui::StatsRequest{{}, Gui::StatsPage::Dice});
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'o');
    CHECK(maker.applyFocus(table));
    CHECK(table.focus == ShownTable::userSeat);
    const bool tips = maker.tipsOn();
    (void) maker.key(table, 'v');
    (void) maker.key(table, 't');
    CHECK(maker.tipsOn() != tips);

    (void) maker.key(table, 'h');
    (void) maker.key(table, 'b');
    CHECK(maker.takeHelp() == Gui::HelpPage::Rules);
    CHECK_FALSE(maker.takeHelp());
    (void) maker.key(table, 'g');
    (void) maker.key(table, 'k');
    CHECK(maker.hotKeysWindow().isOpen());
    CHECK(maker.key(table, 'p').what == What::Bet);           // The keys work beside it
    (void) maker.key(table, MenuItem::escape);
    CHECK_FALSE(maker.hotKeysWindow().isOpen());
}

//----------------------------------------------------------------

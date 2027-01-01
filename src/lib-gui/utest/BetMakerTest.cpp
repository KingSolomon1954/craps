//----------------------------------------------------------------
//
// File: BetMakerTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/Bets.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/RollButton.h>
#include <gui/table/Seats.h>
#include <gui/table/TipsSwitch.h>
#include <doctest/doctest.h>

using Gui::BetMaker;
using Gui::ChipStrip;
using Gui::ShownTable;

//----------------------------------------------------------------

TEST_CASE("BetMaker:chips make an amount, until Clear or a roll")
{
    BetMaker maker(Gui::TableStyle::royalBlue());
    const ShownTable table;
    CHECK(maker.chips() == 0);
    (void) maker.press(table, ChipStrip::chipCenter(1));
    (void) maker.press(table, ChipStrip::chipCenter(1));
    (void) maker.press(table, ChipStrip::chipCenter(2));
    CHECK(maker.chips() == 35);
    (void) maker.press(table, {960.0f, 400.0f});              // The felt
    CHECK(maker.chips() == 35);
    (void) maker.press(table, ChipStrip::clearButton().getCenter());
    CHECK(maker.chips() == 0);

    ShownTable before, now;
    (void) maker.press(table, ChipStrip::chipCenter(3));
    now.point = 6;                               // Not a roll
    maker.tableChanged(before, now);
    CHECK(maker.chips() == 100);
    now.rolls = 1;
    maker.tableChanged(before, now);
    CHECK(maker.chips() == 0);

    for (int i = 0; i < 10'001; ++i) (void) maker.press(table, ChipStrip::chipCenter(3));
    CHECK(maker.chips() == ChipStrip::most);
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:finds what is under the mouse, and plans with the balance")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 40};
    table.offers = {{.name = BetName::PassLine, .minimum = 10, .maximum = 2000}};

    const Gui::TableLayout layout;
    const sf::Vector2f line = layout.find(BetName::PassLine)->area.getCenter();
    const sf::Vector2f dont = layout.find(BetName::DontPass)->area.getCenter();
    const Gui::ShownOffer* offer = maker.offerAt(table, line);
    REQUIRE(offer);
    CHECK(offer->name == BetName::PassLine);
    CHECK(maker.offerAt(table, dont) == nullptr);          // No offer for it
    CHECK(maker.offerAt(table, {5.0f, 5.0f}) == nullptr);  // Not on the felt

    (void) maker.press(table, ChipStrip::chipCenter(2));
    CHECK(maker.plan(table, *offer).total == 25);
    (void) maker.press(table, ChipStrip::chipCenter(2));
    CHECK(maker.plan(table, *offer).click == Gui::BetPlan::Click::WrongAmount);             // More than $40
}

//----------------------------------------------------------------

TEST_CASE("Bets:finds the chip under the mouse")
{
    const Gui::TableLayout layout;
    const Gui::TableSpot&  line = *layout.find(BetName::PassLine);
    ShownTable table;
    table.seats[0] = Gui::ShownPlayer{.name = "Ivy", .bets = {{BetName::PassLine, 0, 5}}};
    table.seats[4] = Gui::ShownPlayer{.name = "Max",
                                      .bets = {{BetName::PassLine, 0, 10, 20}}};

    const auto plain = Gui::chipAt(layout, table, layout.chipCenter(line, 0));
    REQUIRE(plain);
    CHECK(plain->seat == 0);
    CHECK(plain->bet->amount == 5);

    const sf::Vector2f edge{13.0f, 0.0f};
    for (sf::Vector2f point : {layout.betCenter(line, 4) - edge,
                               layout.oddsCenter(line, 4) + edge})
    {
        const auto odds = Gui::chipAt(layout, table, point);
        REQUIRE(odds);
        CHECK(odds->seat == 4);
        CHECK(odds->bet->odds == 20);
    }
    CHECK_FALSE(Gui::chipAt(layout, table, layout.chipCenter(line, 2)));  // No player
    CHECK_FALSE(Gui::chipAt(layout, table, line.area.position + edge));   // Felt
    CHECK_FALSE(Gui::chipAt(layout, table, {5.0f, 5.0f}));
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:a click asks for a bet, an undo or a roll")
{
    using What = Gui::TableAction::What;
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 100};
    table.offers = {{.name = BetName::Come, .number = 6, .odds = true, .minimum = 5,
                     .maximum = 50, .multiple = 5, .lastFill = 30, .betId = 7},
                    {.name = BetName::Field, .whyNot = "Betting is closed.",
                     .minimum = 5, .maximum = 50, .lastFill = 5}};

    const Gui::TableLayout layout;
    const sf::Vector2f come  = layout.find(BetName::Come, 6)->area.getCenter();
    const sf::Vector2f field = layout.find(BetName::Field)->area.getCenter();

    const Gui::TableAction fill = maker.press(table, come);
    REQUIRE(fill.what == What::Bet);
    CHECK(fill.bet.name   == BetName::Come);
    CHECK(fill.bet.number == 6);
    CHECK(fill.bet.odds);
    CHECK(fill.bet.betId  == 7);
    CHECK(fill.bet.total  == 30);

    CHECK(maker.press(table, {5.0f, 5.0f}).what == What::Nothing);
    CHECK_FALSE(maker.notice());
    CHECK(maker.press(table, field).what == What::Nothing);

    REQUIRE(maker.notice());                                        // And says why
    CHECK(maker.notice()->words == "Betting is closed.");

    CHECK(maker.press(table, ChipStrip::chipCenter(0)).what == What::Nothing);
    CHECK_FALSE(maker.notice());
    CHECK(maker.press(table, come).what == What::Nothing);          // $1 of $5
    REQUIRE(maker.notice());
    CHECK(maker.notice()->words == "$1 is under the minimum.");
    CHECK_FALSE(maker.notice()->good);
    (void) maker.press(table, ChipStrip::clearButton().getCenter());

    // A second click before the table is copied again adds to the first
    CHECK(maker.press(table, ChipStrip::chipCenter(1)).what == What::Nothing);
    for (Gen::Money total : {5u, 10u})
    {
        const Gui::TableAction add = maker.press(table, come);
        CHECK(add.bet.total == total);
        Gui::countOrder(table, add.bet);
        CHECK(table.seats[ShownTable::userSeat]->balance == 100 - total);
    }
    CHECK(maker.chips() == 5);                                      // They stay

    const sf::Vector2f undo = ChipStrip::undoButton().getCenter();
    CHECK(maker.press(table, undo).what == What::Nothing);
    table.canUndo = true;
    CHECK(maker.press(table, undo).what == What::Undo);
    CHECK(maker.press(table, Gui::rollButton().getCenter()).what == What::Roll);
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:a notice stays until the next click or roll")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable before, now;
    maker.tell({"No", false});
    maker.tableChanged(before, now);
    REQUIRE(maker.notice());
    CHECK(maker.notice()->words == "No");
    now.rolls = 1;
    maker.tableChanged(before, now);
    CHECK_FALSE(maker.notice());

    maker.tell({"Done"});
    (void) maker.press(now, {5.0f, 5.0f});
    CHECK_FALSE(maker.notice());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the check box turns the betting tips off and on")
{
    BetMaker maker(Gui::TableStyle::royalBlue());
    const sf::Vector2f box = Gui::tipsSwitch().getCenter();
    CHECK(maker.tipsOn());
    CHECK(maker.press({}, box).what == Gui::TableAction::What::Nothing);
    CHECK_FALSE(maker.tipsOn());
    (void) maker.press({}, {960.0f, 400.0f});
    CHECK_FALSE(maker.tipsOn());
    (void) maker.press({}, box);
    CHECK(maker.tipsOn());
}

//----------------------------------------------------------------

TEST_CASE("Seats:finds the seat under the mouse")
{
    for (std::size_t seat = 0; seat < ShownTable::numSeats; ++seat)
    {
        CHECK(Gui::seatAt(Gui::seatArea(seat).getCenter()) == seat);
        CHECK_FALSE(Gui::seatArea(seat).findIntersection(Gui::tipsSwitch()));
    }
    CHECK_FALSE(Gui::seatAt({960.0f, 400.0f}));
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:an open menu takes the clicks and keys")
{
    using What = Gui::TableAction::What;
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.offers = {{.name = BetName::Place, .number = 6, .betId = 7, .betNow = 12,
                     .removable = true}};
    const Gui::TableLayout layout;
    const sf::Vector2f six = layout.find(BetName::Place, 6)->area.getCenter();

    CHECK(maker.key(table, 'r').what == What::Roll);
    CHECK(maker.key(table, 'x').what == What::Nothing);
    maker.pressRight(table, {5.0f, 5.0f});                     // Not a place to bet
    CHECK_FALSE(maker.menuOpen());

    maker.pressRight(table, six);
    CHECK(maker.menuOpen());
    CHECK(maker.key(table, 'r').what == What::Nothing);        // No roll by accident
    CHECK(maker.key(table, 'o').what == What::Nothing);        // Grey
    CHECK(maker.notice());
    const Gui::TableAction remove = maker.key(table, 'x');
    CHECK(remove.what      == What::RemoveBet);
    CHECK(remove.bet.betId == 7);
    CHECK_FALSE(maker.menuOpen());

    maker.pressRight(table, six);
    CHECK(maker.press(table, Gui::rollButton().getCenter()).what == What::Nothing);
    CHECK_FALSE(maker.menuOpen());                             // Only closed it

    maker.pressRight(table, six);
    ShownTable rolled = table;
    rolled.rolls = 1;
    maker.tableChanged(table, rolled);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:an item of the menu opens the window to type in")
{
    using What = Gui::TableAction::What;
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 100};
    table.offers = {{.name = BetName::Place, .number = 6, .minimum = 12, .maximum = 600,
                     .multiple = 6}};
    const Gui::TableLayout layout;
    const sf::Vector2f six = layout.find(BetName::Place, 6)->area.getCenter();

    maker.type(U'9');                                          // Nothing to type in
    maker.pressRight(table, six);
    CHECK_FALSE(maker.isTyping());
    CHECK(maker.key(table, 'a').what == What::Nothing);
    CHECK(maker.isTyping());
    CHECK(maker.menuOpen());                                   // Holds the countdown too
    maker.type(U'1');
    maker.type(U'8');
    CHECK(maker.key(table, 'r').what == What::Nothing);        // No roll
    maker.pressRight(table, six);
    CHECK(maker.press(table, Gui::rollButton().getCenter()).what == What::Nothing);
    CHECK(maker.isTyping());
    const Gui::TableAction bet = maker.key(table, Gui::EntryWindow::enter);
    CHECK(bet.what      == What::Bet);
    CHECK(bet.bet.total == 18);
    CHECK_FALSE(maker.menuOpen());

    maker.pressRight(table, six);
    (void) maker.key(table, 'a');
    ShownTable rolled = table;
    rolled.rolls = 1;
    maker.tableChanged(table, rolled);
    CHECK_FALSE(maker.menuOpen());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the progressive window opens over the table")
{
    BetMaker maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    const sf::Vector2f title = Gui::TableLayout::progressiveTitle.getCenter();
    const Gui::FloatingWindow& window = maker.progressiveWindow();

    CHECK_FALSE(window.isOpen());
    (void) maker.press(table, title);
    CHECK(window.isOpen());
    (void) maker.press(table, window.cross().getCenter());
    CHECK_FALSE(window.isOpen());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');
    CHECK(window.isOpen());
    (void) maker.key(table, Gui::MenuItem::escape);
    CHECK_FALSE(window.isOpen());
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');

    // It takes the clicks for what is under it, and the rest can be used
    table.offers = {{.name = BetName::PassLine, .minimum = 10, .maximum = 2000,
                     .lastFill = 10}};
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 100};
    const Gui::TableLayout layout;
    const sf::Vector2f line = layout.find(BetName::PassLine)->area.getCenter();
    REQUIRE(window.covers(line));
    CHECK(maker.press(table, line).what == Gui::TableAction::What::Nothing);
    maker.pressRight(table, line);
    CHECK_FALSE(maker.menuOpen());
    CHECK(maker.press(table, Gui::rollButton().getCenter()).what ==
          Gui::TableAction::What::Roll);
    (void) maker.press(table, ChipStrip::chipCenter(1));
    CHECK(maker.chips() == 5);

    // Moves with the mouse until the button is up
    const sf::Vector2f corner = window.area().position;
    (void) maker.press(table, corner + sf::Vector2f{100.0f, 10.0f});
    maker.moveMouse(corner + sf::Vector2f{90.0f, 40.0f});
    CHECK(window.area().position == corner + sf::Vector2f{-10.0f, 30.0f});
    maker.release();
    maker.moveMouse(corner);
    CHECK(window.area().position == corner + sf::Vector2f{-10.0f, 30.0f});
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:bets in the progressive window")
{
    using What = Gui::TableAction::What;
    using Craps::ProgressiveKind;
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.seats[ShownTable::userSeat] = Gui::ShownPlayer{.name = "Ivy", .balance = 500};
    table.ladders = {{.kind = ProgressiveKind::PlaceRun, .number = 6,
                      .tiers = {{1, 29}, {2, 94}}}};
    table.offers  = {{.number = 6, .progressive = ProgressiveKind::PlaceRun,
                      .minimum = 5, .maximum = 99, .lastFill = 20}};
    (void) maker.key(table, 'v');
    (void) maker.key(table, 'p');

    const Gui::ProgressiveLayout layout(table);
    const auto box = [&](unsigned count)
    {
        return maker.progressiveWindow().area().position +
               layout.rows()[0].box(count).getCenter();
    };

    Gui::TableAction action = maker.press(table, box(0));   // The last fill
    CHECK(action.what            == What::Bet);
    CHECK(action.bet.progressive == ProgressiveKind::PlaceRun);
    CHECK(action.bet.number      == 6);
    CHECK(action.bet.total       == 20);
    Gui::countOrder(table, action.bet);
    CHECK(table.offers[0].current == 20);
    CHECK(table.seats[ShownTable::userSeat]->balance == 480);

    (void) maker.press(table, ChipStrip::chipCenter(1));
    CHECK(maker.press(table, box(0)).bet.total == 25);      // Adds the chips
    CHECK(maker.press(table, box(1)).what == What::Nothing);
    (void) maker.press(table, ChipStrip::chipCenter(3));
    CHECK(maker.press(table, box(0)).what == What::Nothing);
    REQUIRE(maker.notice());                                // Over the $99
    CHECK_FALSE(maker.notice()->good);

    // The menu opens on every box, and has no odds or flags
    table.offers[0].betId     = 3;
    table.offers[0].betNow    = 20;
    table.offers[0].returns   = 25;
    table.offers[0].removable = true;
    maker.pressRight(table, box(2));
    REQUIRE(maker.menuOpen());
    CHECK(maker.key(table, 'o').what == What::Nothing);
    CHECK(maker.key(table, '1').what == What::Nothing);
    REQUIRE(maker.menuOpen());
    action = maker.key(table, 'x');
    CHECK(action.what      == What::RemoveBet);
    CHECK(action.bet.betId == 3);
    CHECK_FALSE(maker.menuOpen());

    maker.pressRight(table, box(0));
    (void) maker.key(table, 'a');
    CHECK(maker.isTyping());
    maker.type(U'3');
    maker.type(U'5');
    action = maker.key(table, Gui::EntryWindow::enter);
    CHECK(action.what            == What::Bet);
    CHECK(action.bet.progressive == ProgressiveKind::PlaceRun);
    CHECK(action.bet.total       == 35);
}

//----------------------------------------------------------------

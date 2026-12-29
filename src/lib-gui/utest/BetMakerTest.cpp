//----------------------------------------------------------------
//
// File: BetMakerTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/Bets.h>
#include <doctest/doctest.h>

using Gui::BetMaker;
using Gui::ChipStrip;
using Gui::ShownTable;

//----------------------------------------------------------------

TEST_CASE("BetMaker:chips make an amount, until Clear or a roll")
{
    BetMaker maker(Gui::TableStyle::royalBlue());
    CHECK(maker.chips() == 0);
    maker.press(ChipStrip::chipCenter(1));
    maker.press(ChipStrip::chipCenter(1));
    maker.press(ChipStrip::chipCenter(2));
    CHECK(maker.chips() == 35);
    maker.press({960.0f, 400.0f});              // The felt
    CHECK(maker.chips() == 35);
    maker.press(ChipStrip::clearButton().getCenter());
    CHECK(maker.chips() == 0);

    ShownTable before, now;
    maker.press(ChipStrip::chipCenter(3));
    now.point = 6;                               // Not a roll
    maker.tableChanged(before, now);
    CHECK(maker.chips() == 100);
    now.rolls = 1;
    maker.tableChanged(before, now);
    CHECK(maker.chips() == 0);

    for (int i = 0; i < 10'001; ++i) maker.press(ChipStrip::chipCenter(3));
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

    maker.press(ChipStrip::chipCenter(2));
    CHECK(maker.plan(table, *offer).total == 25);
    maker.press(ChipStrip::chipCenter(2));
    CHECK_FALSE(maker.plan(table, *offer).ok);             // More than $40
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

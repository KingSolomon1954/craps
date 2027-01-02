//----------------------------------------------------------------
//
// File: DiceThrowTest.cpp
//
//----------------------------------------------------------------

#include <gui/animation/DiceShow.h>
#include <gui/table/BetMaker.h>
#include <gui/table/RollButton.h>
#include <doctest/doctest.h>
#include <ranges>

using Ctrl::AnimationSpeed;
using Gui::BetMaker;
using Gui::DiceShow;
using Gui::DiceThrow;
using Gui::HandMotion;
using Gui::ShownTable;
using What = Gui::TableAction::What;

namespace {

//----------------------------------------------------------------

ShownTable
before()
{
    ShownTable table;
    table.name  = "Strip";
    table.rolls = 7;
    table.point = 6;
    table.seats[3] = Gui::ShownPlayer{.name = "Arthur", .id = "arthur", .isShooter = true};
    return table;
}

//----------------------------------------------------------------

ShownTable
after()
{
    ShownTable table = before();
    table.rolls = 8;
    table.point = 0;
    table.history.push_back({5, 1, Gui::ShownRoll::What::Winner});
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("DiceThrow:ends on the dice of the engine, whoever throws")
{
    for (const auto& [style, seat] : std::views::cartesian_product(Gui::throwStyles,
                                                                   std::views::iota(0u, 6u)))
    {
        const HandMotion hand(style, seat);
        for (unsigned die = 1; die <= 6; ++die)
        {
            const DiceThrow dice(style, hand.diceAt(hand.release()), {die, 7 - die}, die * 31);
            CHECK(dice.length() > 1.0f);
            CHECK(dice.length() < 2.2f);
            const auto end = dice.at(dice.length() + 1.0f);
            CHECK(end[0].turn(DiceThrow::normal(die)).z     == doctest::Approx(1.0f));
            CHECK(end[1].turn(DiceThrow::normal(7 - die)).z == doctest::Approx(1.0f));
            CHECK(end[0].middle.z == doctest::Approx(0.5f));
            CHECK((end[1].middle - end[0].middle).length() > 1.42f);    // Not in each other

            for (float t = 0.0f; t < dice.length(); t += 0.01f)
            {
                for (const Gui::DiePose& pose : dice.at(t))
                {
                    REQUIRE(pose.middle.z >= 0.49f);
                    REQUIRE(pose.middle.y < DiceThrow::wall - 0.5f);
                }
            }
        }
    }
}

//----------------------------------------------------------------

TEST_CASE("DiceThrow:opposite sides of a die are seven")
{
    for (unsigned face = 1; face <= 6; ++face)
    {
        CHECK(DiceThrow::faceUp(face)(DiceThrow::normal(face)).z == doctest::Approx(1.0f));
        CHECK((DiceThrow::normal(face) == -DiceThrow::normal(7 - face)));
    }
}

//----------------------------------------------------------------

TEST_CASE("DiceShow:nothing of a roll is seen before the dice land")
{
    DiceShow   show;
    ShownTable shown = before();
    ShownTable newer = before();
    CHECK_FALSE(show.hold(shown, newer, {}));                   // Only a bet, or so
    newer = after();
    CHECK(show.hold(shown, newer, {}));
    CHECK(show.inAir());
    CHECK(show.title() == "Arthur is rolling  ·  Point 6");
    CHECK_FALSE(show.takeLanded());

    newer = after();
    newer.point = 9;
    CHECK(show.hold(shown, newer, {}));                         // What comes later waits too
    show.skip();
    const auto landed = show.takeLanded();
    REQUIRE(landed);
    CHECK(landed->point == 9);
    CHECK_FALSE(show.inAir());
    CHECK_FALSE(show.takeLanded());                         // Once
    CHECK(show.landed());
    CHECK_FALSE(show.isOver());                             // They stay in sight
    CHECK_FALSE(show.isOverAfter(1.9f));
    CHECK(show.isOverAfter(2.1f));
    show.setStay(4.0f);
    CHECK_FALSE(show.isOverAfter(3.9f));
    show.setStay(-1.0f);
    CHECK(show.stay() == DiceShow::leastStay);
}

//----------------------------------------------------------------

TEST_CASE("DiceShow:what it says about the roll")
{
    using What = Gui::ShownRoll::What;
    CHECK(DiceShow::resultOf({3, 4}, true).words                  == "7, Winner");
    CHECK(DiceShow::resultOf({6, 6}, true).words                  == "12, Craps");
    CHECK(DiceShow::resultOf({6, 6}, false).words                 == "12");
    CHECK(DiceShow::resultOf({4, 2, What::Point}, true).words     == "Point 6");
    CHECK(DiceShow::resultOf({4, 2, What::Winner}, false).words   == "6, Winner");
    CHECK(DiceShow::resultOf({4, 3, What::SevenOut}, false).words == "Seven Out");
}

//----------------------------------------------------------------

TEST_CASE("DiceShow:no throw when it is off, or at another table")
{
    DiceShow   show;
    ShownTable shown = before();
    ShownTable newer = after();
    newer.animationSpeed = AnimationSpeed::Off;
    CHECK_FALSE(show.hold(shown, newer, {}));
    newer = after();
    newer.name = "High Roller";
    CHECK_FALSE(show.hold(shown, newer, {}));
    CHECK_FALSE(show.current());
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:while the dice are in the air")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable shown = before();
    ShownTable newer = after();
    const sf::Vector2f button = Gui::rollButton().getCenter();
    CHECK(maker.press(shown, button).what == What::Roll);
    CHECK(maker.press(shown, button).what == What::Nothing);    // A double click
    CHECK(maker.holdRoll(shown, newer));
    CHECK(maker.diceWindow().isOpen());

    // The window can be moved
    const sf::Vector2f title = maker.diceWindow().area().position + sf::Vector2f{200.0f, 20.0f};
    (void) maker.press(shown, title);
    maker.moveMouse(title + sf::Vector2f{30.0f, 0.0f});
    maker.release();
    CHECK(maker.diceWindow().area().position.x == doctest::Approx(480.0f));
    CHECK_FALSE(maker.takeLanded());

    CHECK(maker.key(shown, 'p').what == What::Nothing);         // No bet, they only land
    CHECK(maker.takeLanded());
    CHECK_FALSE(maker.diceInAir());
    CHECK(maker.diceWindow().isOpen());
    CHECK(maker.press(shown, button).what == What::Roll);       // At once if the user likes
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: HandsTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/Hands.h>
#include <gui/table/ShooterHands.h>
#include <doctest/doctest.h>
#include <algorithm>

using Gui::Hand;
using Gui::ShownRoll;
using Gui::ShownTable;
using Kind = Gui::HandPart::Kind;
using What = ShownRoll::What;

namespace {

// Rolls in the order they were rolled
ShownTable
after(std::vector<ShownRoll> rolls)
{
    ShownTable table;
    table.rolls = static_cast<unsigned>(rolls.size());
    std::ranges::reverse(rolls);
    table.history = std::move(rolls);
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("Hands:a seven out ends a hand, and milestones split it")
{
    CHECK(Gui::handsOf({}).empty());

    ShownTable table = after({{5, 6}, {4, 3}, {6, 2, What::Point}, {1, 1}, {5, 4}, {3, 2},
                              {4, 4, What::Winner}, {5, 1, What::Point},
                              {4, 3, What::SevenOut},
                              {5, 5, What::Point}, {2, 1}});
    table.point = 10;
    const std::vector<Hand> hands = Gui::handsOf(table);
    REQUIRE(hands.size() == 2);

    const Hand& now = hands[0];
    CHECK_FALSE(now.isOver);
    CHECK(now.rolls == 2);
    REQUIRE(now.parts.size() == 2);
    CHECK(now.parts[0].kind == Kind::Point);
    CHECK(now.parts[1].kind == Kind::PointOn);        // The point is on

    const Hand& first = hands[1];
    CHECK(first.isOver);
    CHECK_FALSE(first.isCut);
    CHECK(first.rolls == 9);
    CHECK(first.made  == 1);
    REQUIRE(first.parts.size() == 6);
    CHECK(first.parts[0].kind == Kind::ComeOut);
    REQUIRE(first.parts[0].rolls.size() == 2);
    CHECK(first.parts[0].rolls[0].die2 == 6);         // As they were rolled
    CHECK(first.parts[1].kind == Kind::Point);
    CHECK(first.parts[2].kind == Kind::PointOn);
    CHECK(first.parts[2].rolls.size() == 3);
    CHECK(first.parts[3].kind == Kind::Made);
    CHECK(first.parts[4].kind == Kind::Point);        // Nothing between them
    CHECK(first.parts[5].kind == Kind::SevenOut);
    CHECK(Gui::longestHand(hands) == 1u);
}

//----------------------------------------------------------------

TEST_CASE("Hands:rolls before the first milestone are told by it")
{
    ShownTable table = after({{1, 1}, {4, 3, What::SevenOut}});
    table.rolls = 130;                                // The history is full
    std::vector<Hand> hands = Gui::handsOf(table);
    REQUIRE(hands.size() == 1);
    CHECK(hands[0].isCut);
    CHECK(hands[0].parts[0].kind == Kind::PointOn);
    CHECK_FALSE(Gui::longestHand(hands));             // Nothing to compare it with

    hands = Gui::handsOf(after({{6, 5}, {4, 3}}));
    REQUIRE(hands.size() == 1);
    CHECK(hands[0].parts.size() == 1);
    CHECK(hands[0].parts[0].kind == Kind::ComeOut);

    // The older one of two keeps the crown
    hands = Gui::handsOf(after({{3, 3, What::Point}, {4, 3, What::SevenOut},
                                {3, 3, What::Point}, {4, 3, What::SevenOut}}));
    CHECK(Gui::longestHand(hands) == 1u);
}

//----------------------------------------------------------------

TEST_CASE("ShooterHands:all hands fit, at one scale")
{
    namespace Shooter = Gui::ShooterHands;
    const auto check = [](const ShownTable& table)
    {
        const auto hands = Gui::handsOf(table);
        const auto marks = Shooter::marks(hands);
        REQUIRE_FALSE(marks.empty());
        for (const Shooter::Mark& mark : marks)
        {
            CHECK(mark.hand < Shooter::rows);
            CHECK(mark.area.size.x > 0.0f);
            CHECK(mark.area.position.x + mark.area.size.x <= 901.0f);
            CHECK(mark.area.position.y + mark.area.size.y <= Shooter::size.y - 40.0f);
            const auto part = Shooter::partAt(table, mark.area.getCenter());
            REQUIRE(part);
            CHECK(part->kind == hands[mark.hand].parts[mark.part].kind);
        }
    };

    std::vector<ShownRoll> one(119, {1, 1});          // One hand of 120 rolls
    one.insert(one.begin(), {3, 3, What::Point});
    ShownTable table = after(one);
    table.point = 6;
    check(table);

    std::vector<ShownRoll> points, sevens;            // Nothing but milestones
    for (int i = 0; i < 60; ++i)
    {
        points.push_back({3, 3, What::Point});
        points.push_back({3, 3, What::Winner});
        sevens.push_back({3, 3, What::Point});
        sevens.push_back({4, 3, What::SevenOut});
    }
    check(after(points));
    check(after(sevens));
    CHECK_FALSE(Shooter::partAt(table, {5.0f, 5.0f}));
}

//----------------------------------------------------------------

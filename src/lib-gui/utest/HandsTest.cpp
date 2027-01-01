//----------------------------------------------------------------
//
// File: HandsTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/Hands.h>
#include <gui/stats/HandsPage.h>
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

TEST_CASE("HandsPage:all hands fit, at one scale")
{
    namespace Page = Gui::HandsPage;
    const auto check = [](const ShownTable& table)
    {
        const auto hands = Gui::handsOf(table);
        const auto marks = Page::marks(hands, 3);
        REQUIRE_FALSE(marks.empty());
        for (const Page::Mark& mark : marks)
        {
            CHECK(mark.hand < hands.size());
            CHECK(mark.area.size.x > 0.0f);
            CHECK(mark.area.position.x + mark.area.size.x <= 1601.0f);
            CHECK(mark.area.position.y + mark.area.size.y <= Page::handsCard.position.y +
                                                                Page::handsCard.size.y - 40.0f);
            const auto part = Page::partAt(table, 3, mark.area.getCenter());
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
    const auto many = Gui::handsOf(after(sevens));
    CHECK(Page::lastFirst(many) == many.size() - Page::rows);
    CHECK(Page::marks(many, 1000).back().hand == many.size() - 1);
    CHECK_FALSE(Page::partAt(table, 0, {5.0f, 5.0f}));
}

//----------------------------------------------------------------

TEST_CASE("HandsPage:the come out rolls fit, and none gets lost")
{
    namespace Page = Gui::HandsPage;
    const auto check = [](const Gui::ShownDice& dice)
    {
        const Page::Flow flow = Page::flowOf(dice);
        float sum = 0.0f, last = 0.0f;
        for (const sf::FloatRect& node : flow.middle)
        {
            CHECK(node.position.y >= last);                 // One below the other
            last = node.position.y + node.size.y;
            sum += node.size.y;
        }
        CHECK(last <= 563.0f);
        CHECK(flow.start.size.y == doctest::Approx(sum));
        CHECK(flow.made.position.y + flow.made.size.y < flow.lost.position.y);
        CHECK(flow.made.position.y >= 150.0f);
        CHECK(flow.lost.position.y + flow.lost.size.y <= 563.0f);
    };
    Gui::ShownDice dice;
    check(dice);
    dice.comeOuts  = 1;
    dice.naturals  = 1;
    check(dice);
    dice.comeOuts  = 134;
    dice.naturals  = 25;
    dice.craps     = 21;
    dice.points[6] = {80, 30, 50};
    dice.points[9] = {8, 3, 5};
    dice.made      = 33;
    check(dice);
    dice.comeOuts  = 9000;
    dice.points[6] = {8954, 8950, 4};
    dice.made      = 8953;
    check(dice);

    const Page::Flow flow = Page::flowOf(dice);
    CHECK(Page::tipAt(dice, flow.middle[5].getCenter()) == std::vector<std::string>{
        "Point 9", "8 of 9000 come out rolls, 0.09%", "Expected 11.11%",
        "Made 3 of 8, 37.50%", "Expected 40.00%"});
}

//----------------------------------------------------------------

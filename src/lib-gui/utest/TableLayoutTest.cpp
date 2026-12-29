//----------------------------------------------------------------
//
// File: TableLayoutTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/TableLayout.h>
#include <doctest/doctest.h>
#include <algorithm>

using Gui::TableLayout;
using Gui::TableSpot;

namespace {

// Whether a whole chip is inside the location
bool holdsChip(const TableSpot& spot, sf::Vector2f center)
{
    const float r = TableLayout::chipDiameter / 2.0f;
    return center.x - r >= spot.area.position.x &&
           center.y - r >= spot.area.position.y &&
           center.x + r <= spot.area.position.x + spot.area.size.x &&
           center.y + r <= spot.area.position.y + spot.area.size.y;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("TableLayout:every bet on the table has one location")
{
    const TableLayout layout;
    const auto resting = std::ranges::count_if(
        layout.spots(), [](const TableSpot& s) { return s.isResting(); });
    CHECK(resting == 12);
    CHECK(layout.spots().size() - 12 == 33);

    for (const TableSpot& spot : layout.spots())
    {
        CHECK(layout.find(spot.bet, spot.number) == &spot);  // No duplicates
    }
    for (BetName bet : EnumBetName::enumerators)
    {
        CAPTURE(EnumBetName::toString(bet));
        CHECK(std::ranges::any_of(layout.spots(), [&](const TableSpot& s)
              { return s.bet == bet && !s.isResting(); }));
    }
    CHECK(layout.find(BetName::Place, 7) == nullptr);
    CHECK(layout.find(BetName::Place)    == nullptr);
}

//----------------------------------------------------------------

TEST_CASE("TableLayout:locations are on the felt and do not overlap")
{
    const TableLayout layout;
    const auto& spots = layout.spots();
    for (std::size_t i = 0; i < spots.size(); ++i)
    {
        CAPTURE(i);
        CHECK(TableLayout::felt.findIntersection(spots[i].area) ==
              spots[i].area);
        for (std::size_t k = i + 1; k < spots.size(); ++k)
        {
            CAPTURE(k);
            CHECK_FALSE(spots[i].area.findIntersection(spots[k].area));
        }
    }
}

//----------------------------------------------------------------

TEST_CASE("TableLayout:the location under a point")
{
    const TableLayout layout;
    for (const TableSpot& spot : layout.spots())
    {
        CHECK(layout.spotAt(spot.area.getCenter()) == &spot);
        CHECK(layout.spotAt(spot.area.position)    == &spot);
    }

    // On the line between Place 6 and Place 8
    const TableSpot* place8 = layout.find(BetName::Place, 8);
    REQUIRE(place8 != nullptr);
    const sf::Vector2f onLine{place8->area.position.x, 450.0f};
    CHECK(layout.spotAt(onLine) == place8);
    CHECK(layout.spotAt(onLine - sf::Vector2f{1.0f, 0.0f}) ==
          layout.find(BetName::Place, 6));

    CHECK(layout.spotAt({  10.0f,  10.0f}) == nullptr);  // Menus
    CHECK(layout.spotAt({ 150.0f, 450.0f}) == nullptr);  // The word PLACE
    CHECK(layout.spotAt({ 500.0f, 340.0f}) == nullptr);  // The numbers
    CHECK(layout.spotAt({1500.0f, 750.0f}) == nullptr);  // Progressive strip
}

//----------------------------------------------------------------

TEST_CASE("TableLayout:each seat's chip has room of its own")
{
    const TableLayout layout;
    for (const TableSpot& spot : layout.spots())
    {
        CAPTURE(EnumBetName::toString(spot.bet));
        CAPTURE(spot.number);
        for (std::size_t a = 0; a < TableLayout::numSeats; ++a)
        {
            const sf::Vector2f chip = TableLayout::chipCenter(spot, a);
            CHECK(holdsChip(spot, chip));
            for (std::size_t b = a + 1; b < TableLayout::numSeats; ++b)
            {
                CHECK((TableLayout::chipCenter(spot, b) - chip).length() >=
                      TableLayout::chipDiameter);
            }
        }
    }
}

//----------------------------------------------------------------

TEST_CASE("TableLayout:odds do not cover another seat's bet")
{
    const TableLayout layout;
    for (const TableSpot& spot : layout.spots())
    {
        if (!spot.isResting() && spot.bet != BetName::PassLine &&
            spot.bet != BetName::DontPass) continue;  // Takes no odds

        CAPTURE(EnumBetName::toString(spot.bet));
        CAPTURE(spot.number);
        for (std::size_t a = 0; a < TableLayout::numSeats; ++a)
        {
            const sf::Vector2f odds = TableLayout::oddsCenter(spot, a);
            CHECK(holdsChip(spot, odds));
            CHECK(holdsChip(spot, TableLayout::betCenter(spot, a)));
            for (std::size_t b = 0; b < TableLayout::numSeats; ++b)
            {
                if (a == b) continue;
                CHECK((TableLayout::betCenter(spot, b) - odds).length() >=
                      TableLayout::chipDiameter);
            }
        }
    }
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: ProgressiveLayoutTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/ProgressiveLayout.h>
#include <gui/windows/FloatingWindow.h>
#include <craps/CrapsTable.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>

using Craps::ProgressiveKind;
using Gui::ProgressiveLayout;
using Gui::ShownTable;

namespace {

ShownTable
standard()
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    return Gui::copyTable(Craps::CrapsTable("Table-1", config), "");
}

// Every row inside the window, and none over another
void
checkRoom(const ShownTable& table)
{
    const ProgressiveLayout layout(table);
    REQUIRE(layout.rows().size() == table.ladders.size());
    std::vector<sf::FloatRect> areas;
    for (const Gui::ProgressiveRow& row : layout.rows())
    {
        const sf::FloatRect last = row.box(row.ladder->tiers.back().count);
        const sf::FloatRect area{row.corner, last.position + last.size - row.corner};
        CHECK(area.position.y > Gui::FloatingWindow::titleHigh);
        CHECK(area.position.x + area.size.x < ProgressiveLayout::size.x);
        CHECK(area.position.y + area.size.y < 680.0f);     // The players are below
        for (const sf::FloatRect& other : areas)
        {
            const auto both = area.findIntersection(other);
            CHECK((!both || both->size.x < 0.1f || both->size.y < 0.1f));
        }
        areas.push_back(area);
    }
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("ProgressiveLayout:every bet has room")
{
    ShownTable table = standard();
    checkRoom(table);
    for (Gui::ShownLadder& ladder : table.ladders) ladder.tiers.push_back({14, 100000});
    checkRoom(table);                                      // A table with long ladders
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveLayout:finds the box and the marker under the mouse")
{
    ShownTable table = standard();
    table.seats[0] = Gui::ShownPlayer{.name = "Ivy", .progressives =
        {{.kind = ProgressiveKind::PlaceRun, .number = 8, .wager = 5, .count = 2}}};
    table.seats[4] = Gui::ShownPlayer{.name = "Max", .progressives =
        {{.kind = ProgressiveKind::PlaceRun, .number = 8, .wager = 7, .count = 2},
         {.kind = ProgressiveKind::FieldRun, .wager = 9}}};

    const ProgressiveLayout layout(table);
    const auto all = layout.markers();
    REQUIRE(all.size() == 3);
    for (const auto& marker : all)
    {
        const sf::Vector2f at = marker.row->marker(marker.bet->count, marker.seat);
        const auto found = layout.markerAt(at);
        REQUIRE(found);
        CHECK(found->seat == marker.seat);
        CHECK(found->bet  == marker.bet);
        const auto box = layout.boxAt(at);
        REQUIRE(box);
        CHECK(box->row->ladder->kind   == marker.bet->kind);
        CHECK(box->row->ladder->number == marker.bet->number);
        CHECK(box->count               == marker.bet->count);
    }
    CHECK_FALSE(layout.markerAt({5.0f, 5.0f}));
    CHECK_FALSE(layout.boxAt({5.0f, 5.0f}));
}

//----------------------------------------------------------------

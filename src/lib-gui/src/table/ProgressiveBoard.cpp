//----------------------------------------------------------------
//
// File: ProgressiveBoard.cpp
//
//----------------------------------------------------------------

#include <gui/table/ProgressiveBoard.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/Words.h>
#include <craps/ProgressiveKind.h>
#include <algorithm>
#include <string>
#include <vector>

using namespace Gui;

namespace {

//----------------------------------------------------------------

void
drawMarker(Canvas& canvas, const TableStyle& style, std::size_t seat, sf::Vector2f center,
           float radius)
{
    canvas.disc(center, radius + 2.0f, sf::Color{8, 12, 32});
    canvas.disc(center, radius, style.seats[seat]);
}

//----------------------------------------------------------------

void
drawRow(Canvas& canvas, const TableStyle& style, const ProgressiveRow& row,
        const std::vector<ProgressiveLayout::Marker>& markers)
{
    const ShownLadder& ladder = *row.ladder;
    const unsigned     lowest = ladder.tiers.front().count;
    if (row.first)
    {
        canvas.text(Craps::EnumProgressiveKind::displayName(ladder.kind),
                    row.corner - sf::Vector2f{0.0f, 7.0f},
                    {Face::Heading, 20.0f, style.gold, Align::Left});
    }
    if (row.inGrid)
    {
        canvas.text(std::to_string(ladder.number), row.corner + sf::Vector2f{-20.0f, 26.0f},
                    {Face::TextBold, 20.0f, style.white});
    }
    for (unsigned count = 0; count <= ladder.tiers.back().count; ++count)
    {
        const sf::FloatRect box = row.box(count);
        canvas.box(box, count == 0 ? style.betBox :
                        count < lowest ? style.countBox : style.payBox);
        canvas.frame(box, style.white, 2.0f);
        const bool taken = std::ranges::any_of(markers, [&](const auto& marker)
        {
            return marker.row == &row && marker.bet->count == count;
        });
        if (count == 0 || taken) continue;
        canvas.text(std::to_string(count), box.getCenter() + sf::Vector2f{0.0f, 7.0f},
                    {Face::Text, 18.0f, count < lowest ? style.off : style.gold});
    }
}

} // namespace

//----------------------------------------------------------------

void
Gui::drawProgressiveBoard(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                          const std::optional<BetPlace>& lit)
{
    const ProgressiveLayout layout(table);
    const auto markers = layout.markers();
    for (const ProgressiveRow& row : layout.rows()) drawRow(canvas, style, row, markers);
    for (const ProgressiveRow& row : layout.rows())
    {
        if (!lit || row.place() != *lit) continue;
        canvas.tint(row.box(0), style.glint);
        canvas.frame(row.box(0), style.gold, 4.0f);
    }
    for (const auto& marker : markers)
    {
        drawMarker(canvas, style, marker.seat,
                   marker.row->marker(marker.bet->count, marker.seat),
                   ProgressiveLayout::markerRadius);
    }

    // The players, in the order of the strip on the felt
    constexpr float each = 195.0f;
    for (std::size_t seat = 0; seat < table.seats.size(); ++seat)
    {
        if (!table.seats[seat]) continue;
        const ShownPlayer& player = *table.seats[seat];
        const float x = 40.0f + static_cast<float>(seat) * each;
        const TextLook name{Face::TextBold, 18.0f, style.seats[seat], Align::Left};
        drawMarker(canvas, style, seat, {x, 700.0f}, 10.0f);
        canvas.text(canvas.cutToFit(player.name, name, each - 40.0f), {x + 20.0f, 698.0f},
                    name);
        canvas.row({{betsOnTable(player.numProgressive, player.progressive), style.white}},
                   {x + 20.0f, 721.0f}, {Face::Text, 18.0f, style.white, Align::Left},
                   each - 40.0f);
    }
}

//----------------------------------------------------------------

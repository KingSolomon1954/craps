//----------------------------------------------------------------
//
// File: Bets.cpp
//
//----------------------------------------------------------------

#include <gui/table/Bets.h>
#include <gui/draw/Chip.h>

//----------------------------------------------------------------

void
Gui::drawBets(Canvas& canvas, const TableStyle& style, const TableLayout& layout,
              const ShownTable& table)
{
    for (const TableSpot& spot : layout.spots()) drawBetsAt(canvas, style, spot, table);
}

//----------------------------------------------------------------

void
Gui::drawBetsAt(Canvas& canvas, const TableStyle& style, const TableSpot& spot,
                const ShownTable& table)
{
    for (std::size_t seat = 0; seat < TableLayout::numSeats; ++seat)
    {
        if (!table.seats[seat]) continue;

        auto chip = [&](sf::Vector2f center, Gen::Money amount, bool off)
        {
            drawChip(canvas, style, center, TableLayout::chipDiameter, amount,
                     style.seats[seat]);
            if (off) drawOffButton(canvas, style, center, TableLayout::chipDiameter);
        };
        for (const ShownBet& bet : table.seats[seat]->bets)
        {
            if (bet.name != spot.bet || bet.number != spot.number) continue;
            if (!table.shows(seat, {bet.name, bet.number})) continue;
            if (bet.odds == 0)
            {
                chip(TableLayout::chipCenter(spot, seat), bet.amount, bet.off);
                continue;
            }
            chip(TableLayout::oddsCenter(spot, seat), bet.odds, bet.off);
            chip(TableLayout::betCenter (spot, seat), bet.amount, false);
        }
    }
}

//----------------------------------------------------------------
//
// Chips that touch are searched from the top one down.
//
std::optional<Gui::ChipAt>
Gui::chipAt(const TableLayout& layout, const ShownTable& table, sf::Vector2f point)
{
    const TableSpot* spot = layout.spotAt(point);
    if (!spot) return std::nullopt;

    auto on = [&](sf::Vector2f center)
    {
        constexpr float radius = TableLayout::chipDiameter / 2.0f;
        return (point - center).lengthSquared() <= radius * radius;
    };
    for (std::size_t seat = TableLayout::numSeats; seat-- > 0; )
    {
        if (!table.seats[seat]) continue;
        for (const ShownBet& bet : table.seats[seat]->bets)
        {
            if (bet.name != spot->bet || bet.number != spot->number) continue;
            if (!table.shows(seat, {bet.name, bet.number})) continue;
            const bool hit = bet.odds == 0
                ? on(TableLayout::chipCenter(*spot, seat))
                : on(TableLayout::betCenter(*spot, seat)) ||
                  on(TableLayout::oddsCenter(*spot, seat));
            if (hit) return ChipAt{seat, &bet};
        }
    }
    return std::nullopt;
}

//----------------------------------------------------------------

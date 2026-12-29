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
    for (std::size_t seat = 0; seat < TableLayout::numSeats; ++seat)
    {
        if (!table.seats[seat]) continue;

        auto chip = [&](sf::Vector2f center, Gen::Money amount)
        {
            drawChip(canvas, style, center, TableLayout::chipDiameter, amount,
                     style.seats[seat]);
        };
        for (const ShownBet& bet : table.seats[seat]->bets)
        {
            const TableSpot* spot = layout.find(bet.name, bet.number);
            if (!spot) continue;
            if (bet.odds == 0)
            {
                chip(TableLayout::chipCenter(*spot, seat), bet.amount);
                continue;
            }
            chip(TableLayout::oddsCenter(*spot, seat), bet.odds);
            chip(TableLayout::betCenter (*spot, seat), bet.amount);
        }
    }
}

//----------------------------------------------------------------

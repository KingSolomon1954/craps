//----------------------------------------------------------------
//
// File: Bets.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <gui/table/TableLayout.h>
#include <cstddef>
#include <optional>

namespace Gui {

/// Draws every player's bets on the felt, one chip for each bet, with
/// another half behind it for the odds. Progressive bets are not here.
void drawBets(Canvas& canvas, const TableStyle& style, const TableLayout& layout,
              const ShownTable& table);

/// The same for one location
void drawBetsAt(Canvas& canvas, const TableStyle& style, const TableSpot& spot,
                const ShownTable& table);

/// The bet whose chip, or odds, is under a point
struct ChipAt
{
    std::size_t     seat;
    const ShownBet* bet;      ///< In the table that was searched
};
std::optional<ChipAt> chipAt(const TableLayout& layout, const ShownTable& table,
                             sf::Vector2f point);

} // namespace Gui

//----------------------------------------------------------------

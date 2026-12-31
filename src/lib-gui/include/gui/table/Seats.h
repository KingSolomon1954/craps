//----------------------------------------------------------------
//
// File: Seats.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <cstddef>
#include <optional>

namespace Gui {

/// Draws the six seats: name, balance, net, and bets on the table. The
/// first and last are at the ends and the others along the near rail.
void drawSeats(Canvas& canvas, const TableStyle& style, const ShownTable& table);

/// The seat whose box is under the point, open or not
std::optional<std::size_t> seatAt(sf::Vector2f point);

/// Where the box of a seat is, in design units
sf::FloatRect seatArea(std::size_t seat);

} // namespace Gui

//----------------------------------------------------------------

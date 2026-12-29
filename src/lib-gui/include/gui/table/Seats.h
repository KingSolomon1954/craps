//----------------------------------------------------------------
//
// File: Seats.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws the six seats: name, balance, net, and bets on the table. The
/// first and last are at the ends and the others along the near rail.
void drawSeats(Canvas& canvas, const TableStyle& style, const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

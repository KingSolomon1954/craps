//----------------------------------------------------------------
//
// File: ProgressiveBoard.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws what is in the progressive bets window: a row of boxes for each bet,
/// every player's bets as markers in the color of the seat, and the players'
/// totals. The canvas starts at the corner of the window.
void drawProgressiveBoard(Canvas& canvas, const TableStyle& style,
                          const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

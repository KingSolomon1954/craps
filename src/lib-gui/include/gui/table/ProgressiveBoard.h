//----------------------------------------------------------------
//
// File: ProgressiveBoard.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <optional>

namespace Gui {

/// Draws what is in the progressive bets window: a row of boxes for each bet,
/// every player's bets as markers in the color of the seat, and the players'
/// totals. The box that takes the bet lights up for one of them, if it is
/// lit. The canvas starts at the corner of the window.
void drawProgressiveBoard(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                          const std::optional<BetPlace>& lit);

} // namespace Gui

//----------------------------------------------------------------

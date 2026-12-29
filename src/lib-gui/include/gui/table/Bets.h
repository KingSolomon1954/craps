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

namespace Gui {

/// Draws every player's bets on the felt, one chip for each bet, with
/// another half behind it for the odds. Progressive bets are not here.
void drawBets(Canvas& canvas, const TableStyle& style, const TableLayout& layout,
              const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

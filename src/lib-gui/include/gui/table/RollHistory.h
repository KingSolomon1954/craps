//----------------------------------------------------------------
//
// File: RollHistory.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws the last rolls, newest first, colored as in the console.
void drawRollHistory(Canvas& canvas, const TableStyle& style, const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

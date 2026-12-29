//----------------------------------------------------------------
//
// File: HousePanel.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws the house's numbers, the same as in the console's House area.
void drawHousePanel(Canvas& canvas, const TableStyle& style, const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

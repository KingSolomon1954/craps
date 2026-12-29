//----------------------------------------------------------------
//
// File: PointPanel.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws the point, the roll number, the shooter and the last roll.
void drawPointPanel(Canvas& canvas, const TableStyle& style,
                    const ShownTable& table);

} // namespace Gui

//----------------------------------------------------------------

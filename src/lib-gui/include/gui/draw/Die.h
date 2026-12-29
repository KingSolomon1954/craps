//----------------------------------------------------------------
//
// File: Die.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws a die, 1 to 6, seen from above.
void drawDie(Canvas& canvas, const TableStyle& style, sf::Vector2f topLeft,
             float size, unsigned value);

} // namespace Gui

//----------------------------------------------------------------

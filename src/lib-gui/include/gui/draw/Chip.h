//----------------------------------------------------------------
//
// File: Chip.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws one chip, seen from above. Its middle shows the value, as the
/// largest chip that is not more than the amount, and its rim the owner.
void drawChip(Canvas& canvas, const TableStyle& style, sf::Vector2f center,
              float diameter, unsigned amount, const Gradient& rim);

} // namespace Gui

//----------------------------------------------------------------

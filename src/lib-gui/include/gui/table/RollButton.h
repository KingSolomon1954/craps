//----------------------------------------------------------------
//
// File: RollButton.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>

namespace Gui {

/// Where the button that rolls the dice is, in design units
sf::FloatRect rollButton();

/// Draws it. It is lit when the mouse is over it.
void drawRollButton(Canvas& canvas, const TableStyle& style, bool lit);

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: TipsSwitch.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>

namespace Gui {

/// Where the check box for the betting tips is, in design units
sf::FloatRect tipsSwitch();

/// Draws it, filled when the tips are on. It is lit when the mouse is over it.
void drawTipsSwitch(Canvas& canvas, const TableStyle& style, bool on, bool lit);

} // namespace Gui

//----------------------------------------------------------------

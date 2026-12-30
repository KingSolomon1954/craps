//----------------------------------------------------------------
//
// File: RollHistory.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>

namespace Gui {

/// Draws the last rolls, newest first, colored as in the console.
void drawRollHistory(Canvas& canvas, const TableStyle& style, const ShownTable& table);

/// Where they are, in design units
sf::FloatRect rollHistoryArea();

/// The color of a roll in the history
const Gradient& rollColor(const TableStyle& style, ShownRoll::What what);

} // namespace Gui

//----------------------------------------------------------------

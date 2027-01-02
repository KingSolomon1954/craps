//----------------------------------------------------------------
//
// File: DiceScene.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/DiceShow.h>
#include <gui/animation/ThrowView.h>
#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// The contents of the dice window: the end of the table with its rubber wall, seen from
/// above the shooter, the hand that throws, and the dice on their way. All points are from
/// the window's corner, title bar included.
namespace DiceScene {

constexpr sf::Vector2f size = ThrowView::size;

void draw(Canvas& canvas, const TableStyle& style, const DiceShow& show);

} // namespace DiceScene

} // namespace Gui

//----------------------------------------------------------------

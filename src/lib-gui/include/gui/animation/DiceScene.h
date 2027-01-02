//----------------------------------------------------------------
//
// File: DiceScene.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/DiceShow.h>
#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// The contents of the dice window: the end of the table with its rubber wall, seen from
/// above the shooter, and the dice on their way. All points are from the window's corner,
/// title bar included.
namespace DiceScene {

constexpr sf::Vector2f size{1020.0f, 645.0f};

void draw(Canvas& canvas, const TableStyle& style, const DiceShow& show);

} // namespace DiceScene

} // namespace Gui

//----------------------------------------------------------------

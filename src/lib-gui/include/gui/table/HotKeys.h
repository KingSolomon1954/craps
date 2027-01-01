//----------------------------------------------------------------
//
// File: HotKeys.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// The contents of the Hot Keys window: the keys that work without a menu. All
/// points are from the window's corner, title bar included.
namespace HotKeys {

constexpr sf::Vector2f size{760.0f, 372.0f};

void draw(Canvas& canvas, const TableStyle& style);

} // namespace HotKeys

} // namespace Gui

//----------------------------------------------------------------

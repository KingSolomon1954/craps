//----------------------------------------------------------------
//
// File: DeepRolls.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <craps/RollRecorder.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>

namespace Gui {

/// The contents of the Deep Roll History window: the last 120 rolls with their
/// dice. The newest is at the top left and the rest follow down each column, as
/// in the console. All points are from the window's corner, title bar included.
namespace DeepRolls {

constexpr std::size_t  rows    = 20;
constexpr std::size_t  columns = 6;
constexpr sf::Vector2f size{744.0f, 636.0f};
static_assert(rows * columns == Craps::RollRecorder::Capacity);

/// Where a roll is. 0 is the newest.
sf::FloatRect cell(std::size_t roll);

void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table);

} // namespace DeepRolls

} // namespace Gui

//----------------------------------------------------------------

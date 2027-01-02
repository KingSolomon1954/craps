//----------------------------------------------------------------
//
// File: NumbersPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownStats.h>
#include <gui/style/TableStyle.h>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// A square for each kind of bet on each number, colored by what it won or cost
namespace NumbersPage {

/// The columns: the come out roll, then the numbers. 0 is the come out roll.
constexpr std::array<unsigned, 7> columns{0, 4, 5, 6, 8, 9, 10};

/// The row is that of Gui::numberBets
sf::FloatRect square(std::size_t row, std::size_t column);

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const BetResults& results, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const BetResults& results, bool house,
          std::optional<sf::Vector2f> mouse);

} // namespace NumbersPage

} // namespace Gui

//----------------------------------------------------------------

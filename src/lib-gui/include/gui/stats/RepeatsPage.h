//----------------------------------------------------------------
//
// File: RepeatsPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownRepeats.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// A chart for each number: how often it came once, twice and so on before a seven.
/// Below 4, 5 and 6 are 10, 9 and 8, which fair dice roll as often.
namespace RepeatsPage {

/// The button of a way to count
sf::FloatRect wayArea(std::size_t way, std::size_t count);
std::optional<std::size_t> wayAt(std::size_t count, sf::Vector2f point);

sf::FloatRect card(unsigned number);
sf::FloatRect column(unsigned number, unsigned times);      ///< From 1

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const ShownRepeats& repeats, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const std::vector<ShownRepeats>& ways,
          std::size_t way, std::optional<sf::Vector2f> mouse);

} // namespace RepeatsPage

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: StreaksPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownDice.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// The longest streaks and those that go on now, next to the longest to expect from
/// fair dice: of one shooter, of bets won or lost, and of the same number.
namespace StreaksPage {

sf::FloatRect shooterArea(std::size_t row);     ///< Rolls, rolls with one point, points made
sf::FloatRect betArea(std::size_t row);         ///< Of ShownDice::bets
sf::FloatRect numberArea(unsigned total);       ///< 2 to 12

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const ShownDice& dice, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const ShownDice& dice,
          std::optional<sf::Vector2f> mouse);

} // namespace StreaksPage

} // namespace Gui

//----------------------------------------------------------------

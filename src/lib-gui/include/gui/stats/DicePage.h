//----------------------------------------------------------------
//
// File: DicePage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownDice.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// How often each total was rolled, how long ago, and how often the hardways were made,
/// against what fair dice give in the long run.
namespace DicePage {

/// Counts only the rolls with the point on in the first chart, or all of them
constexpr sf::FloatRect pointOnArea{{1690.0f, 102.0f}, {186.0f, 40.0f}};

sf::FloatRect countArea(unsigned total);     ///< The column of a total, 2 to 12
sf::FloatRect waitArea(unsigned total);
sf::FloatRect hardArea(unsigned number);     ///< 4, 6, 8 or 10

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const ShownDice& dice, bool pointOn, sf::Vector2f point);

/// A sentence that says what the two bars of a wait mean, with real numbers
std::string example(const ShownDice& dice);

void draw(Canvas& canvas, const TableStyle& style, const ShownDice& dice, bool pointOn,
          std::optional<sf::Vector2f> mouse);

} // namespace DicePage

} // namespace Gui

//----------------------------------------------------------------

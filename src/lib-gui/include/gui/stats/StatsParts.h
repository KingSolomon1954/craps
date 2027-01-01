//----------------------------------------------------------------
//
// File: StatsParts.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownStats.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <string>
#include <vector>

namespace Gui {

/// What the pages of the statistics window have in common. All points are in
/// the design units of the table, so menus and tips are the same as there.
namespace StatsParts {

/// Where a page draws, right of the names and below the tabs
constexpr sf::FloatRect body{{342.0f, 92.0f}, {1548.0f, 936.0f}};

/// A panel with a title, and more about it in small letters
void drawCard(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
              const std::string& title, const std::string& about);

void drawButton(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
                const std::string& words, bool on, bool lit);

/// A sentence in the middle of a page that has nothing else to show
void drawNothing(Canvas& canvas, const TableStyle& style, const std::string& words);

/// Green for a gain and red for a loss
const Gradient& toneOf(const TableStyle& style, int net);

std::string betName(const BetResult& result);      ///< "Place 6", "Hardways"
std::string dollars(double amount);                ///< "-$18.95"

/// For the tip: won and lost, the money, and what to expect
std::vector<std::string> resultWords(const BetResult& result);

} // namespace StatsParts

} // namespace Gui

//----------------------------------------------------------------

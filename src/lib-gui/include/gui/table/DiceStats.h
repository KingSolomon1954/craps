//----------------------------------------------------------------
//
// File: DiceStats.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// The contents of the Dice Stats window: how often each total was rolled and
/// the hardways were made, against what fair dice give in the long run. All
/// points are from the window's corner, title bar included.
namespace DiceStats {

constexpr sf::Vector2f size{1160.0f, 680.0f};

/// Which rolls it is about
struct View
{
    bool allTime = false;       ///< Or this session
    bool pointOn = false;       ///< Only those, in the chart of the totals

    bool operator==(const View&) const = default;
};

/// The view after a click or a key, the same one when it was for neither switch
View pressed(View view, sf::Vector2f point);
View typed(View view, char key);

/// Where the column of a total is, 2 to 12, with its numbers below
sf::FloatRect column(unsigned total);

/// The way two dice can make a total, of 36
unsigned waysToRoll(unsigned total);

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const ShownTable& table, View view, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table, View view,
          std::optional<sf::Vector2f> mouse);

} // namespace DiceStats

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: MoneyPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownStats.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// How it went: the net and a few other figures, and a line of what was won or lost
/// after every roll. For all time it is after every session.
namespace MoneyPage {

/// Of the chart, without its scales
constexpr sf::FloatRect plot{{450.0f, 350.0f}, {1250.0f, 570.0f}};

/// Shows or hides the lines of the others
constexpr sf::FloatRect othersArea{{1690.0f, 274.0f}, {186.0f, 40.0f}};

/// The lines on the chart that are marked at the left
struct Scale
{
    int low  = 0;
    int high = 0;
    int step = 1;
};
Scale scaleFor(int least, int most);        ///< Round numbers, with 0 among them
std::size_t rollStep(std::size_t count);    ///< From one marked roll to the next

/// The roll or session nearest to the point, counted from 0
std::optional<std::size_t> momentAt(const MoneyStory& story, sf::Vector2f point);

/// "started with $1,000, now $715"
std::string balanceWords(const MoneyStory& story);

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const MoneyStory& story, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
          MoneyStory story, const BetResults& results, bool house, bool others,
          std::optional<sf::Vector2f> mouse);

} // namespace MoneyPage

} // namespace Gui

//----------------------------------------------------------------

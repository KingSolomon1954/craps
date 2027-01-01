//----------------------------------------------------------------
//
// File: HandsPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/Hands.h>
#include <gui/model/ShownDice.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// What became of every come out roll, and below it a line for each shooter's hand,
/// newest on top. In those a milestone is a puck, and the rolls between two of them are
/// a bar as long as there were rolls, or dots on the come out.
namespace HandsPage {

constexpr std::size_t   rows = 9;            ///< The wheel brings up the older hands
constexpr sf::FloatRect handsCard{{342.0f, 598.0f}, {1548.0f, 430.0f}};

/// Where the come out rolls go, from left to right
struct Flow
{
    /// The naturals, the points 4 to 10, and the craps
    static constexpr std::size_t outcomes = 8;

    float unit = 0.0f;                       ///< High, for one roll
    sf::FloatRect start;
    std::array<sf::FloatRect, outcomes> middle;
    sf::FloatRect made;
    sf::FloatRect lost;
};
Flow flowOf(const ShownDice& dice);

/// Where a part of a hand is
struct Mark
{
    std::size_t   hand = 0;                  ///< Of handsOf()
    std::size_t   part = 0;
    sf::FloatRect area;
};

/// Pucks have one width, and so do all other rolls, so that lengths compare.
std::vector<Mark> marks(const std::vector<Hand>& hands, std::size_t first);

/// The last hand that can be on top
std::size_t lastFirst(const std::vector<Hand>& hands);

/// The part of a hand under a point
std::optional<HandPart> partAt(const ShownTable& table, std::size_t first, sf::Vector2f point);

/// The tip for a point in the upper half, title first. Nothing when it has none.
std::vector<std::string> tipAt(const ShownDice& dice, sf::Vector2f point);

/// The hands are only known for the table in play.
void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
          const ShownDice& dice, bool inPlay, std::size_t first);

} // namespace HandsPage

} // namespace Gui

//----------------------------------------------------------------

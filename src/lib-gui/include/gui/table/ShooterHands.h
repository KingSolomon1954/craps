//----------------------------------------------------------------
//
// File: ShooterHands.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/Hands.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <vector>

namespace Gui {

/// The contents of the Shooter Hands window: a line for each shooter's hand,
/// newest on top. A milestone is a puck, and the rolls between two of them are
/// a bar as long as there were rolls, or dots on the come out. All points are from
/// the window's corner, title bar included.
namespace ShooterHands {

constexpr std::size_t  rows = 15;            ///< Older hands are not shown
constexpr sf::Vector2f size{1160.0f, 626.0f};

/// Where a part of a hand is
struct Mark
{
    std::size_t   hand = 0;                  ///< Of handsOf()
    std::size_t   part = 0;
    sf::FloatRect area;
};

/// Pucks have one width, and so do all other rolls, so that lengths compare.
std::vector<Mark> marks(const std::vector<Hand>& hands);

/// The part of a hand under a point
std::optional<HandPart> partAt(const ShownTable& table, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table);

} // namespace ShooterHands

} // namespace Gui

//----------------------------------------------------------------

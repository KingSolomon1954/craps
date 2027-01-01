//----------------------------------------------------------------
//
// File: BetsPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownStats.h>
#include <gui/style/TableStyle.h>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// A bar for each kind of bet that was made: what it won or cost, next to what
/// to expect. Every kind there is fits, so the bars are always the same height.
namespace BetsPage {

sf::FloatRect rowArea(std::size_t row);

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const BetResults& results, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const BetResults& results, bool house,
          std::optional<sf::Vector2f> mouse);

} // namespace BetsPage

} // namespace Gui

//----------------------------------------------------------------

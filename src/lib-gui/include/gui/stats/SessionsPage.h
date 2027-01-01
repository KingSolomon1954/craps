//----------------------------------------------------------------
//
// File: SessionsPage.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownStats.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// The last sessions: a bar for what each one won or lost, and below it one for the bets
/// that were made.
namespace SessionsPage {

/// Of the charts, without their scales
constexpr sf::FloatRect netPlot {{470.0f, 340.0f}, {1390.0f, 334.0f}};
constexpr sf::FloatRect betsPlot{{470.0f, 800.0f}, {1390.0f, 154.0f}};

/// The whole height of both charts
sf::FloatRect column(std::size_t session, std::size_t count);

std::string durationWords(long long seconds);      ///< "2 h 05 min", "4 min"

/// The tip for a point, title first. Nothing when it has none.
std::vector<std::string> tipAt(const SessionStory& story, sf::Vector2f point);

void draw(Canvas& canvas, const TableStyle& style, const SessionStory& story, bool house,
          std::optional<sf::Vector2f> mouse);

} // namespace SessionsPage

} // namespace Gui

//----------------------------------------------------------------

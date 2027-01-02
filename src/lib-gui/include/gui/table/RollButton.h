//----------------------------------------------------------------
//
// File: RollButton.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <string>

namespace Gui {

/// What the button that rolls the dice shows
struct RollFace
{
    bool        rolling = false;   ///< The dice are in the air
    std::string who{};             ///< The buddy who rolls by themselves, or empty
    float       seconds = 0.0f;    ///< Until then
    float       part    = 0.0f;    ///< Of the wait that is left, 1 to 0
    bool        paused  = false;
};

/// Where the buttons are, in design units
sf::FloatRect rollButton();
sf::FloatRect pauseButton();       ///< To the left of it

/// They are lit when the mouse is over them.
void drawRollButton (Canvas& canvas, const TableStyle& style, const RollFace& face, bool lit);
void drawPauseButton(Canvas& canvas, const TableStyle& style, bool paused, bool lit);

} // namespace Gui

//----------------------------------------------------------------

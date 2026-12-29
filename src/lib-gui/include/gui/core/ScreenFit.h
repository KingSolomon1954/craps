//----------------------------------------------------------------
//
// File: ScreenFit.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>

namespace Gui {

/// How the design fits in a window.
struct ScreenFit
{
    float    scale;  ///< Pixels for one design unit
    sf::View view;   ///< Shows the whole design, centered, never stretched

    ScreenFit(sf::Vector2f design, sf::Vector2u window);
};

} // namespace Gui

//----------------------------------------------------------------

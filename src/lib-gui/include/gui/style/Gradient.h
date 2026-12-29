//----------------------------------------------------------------
//
// File: Gradient.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

namespace Gui {

/// The color part of the way from one color to another, 0 to 1
sf::Color mix(sf::Color from, sf::Color to, float part);

/// Shades from top to bottom.
struct Gradient
{
    sf::Color top;
    sf::Color middle;
    sf::Color bottom;

    Gradient(sf::Color color);
    Gradient(sf::Color top, sf::Color bottom);
    Gradient(sf::Color top, sf::Color middle, sf::Color bottom);

    sf::Color at(float part) const;  ///< 0 is the top and 1 the bottom
};

/// Shades outward from one point of the screen, like a lamp over the table.
struct Glow
{
    sf::Vector2f center;
    float        radius;
    sf::Color    inner;
    sf::Color    outer;
    float        start = 0.0f;  ///< Part of the radius that is all inner

    sf::Color at(sf::Vector2f point) const;
};

} // namespace Gui

//----------------------------------------------------------------

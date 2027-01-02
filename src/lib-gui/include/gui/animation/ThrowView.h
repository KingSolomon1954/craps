//----------------------------------------------------------------
//
// File: ThrowView.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include <vector>

namespace Gui {

/// How a place on the table looks in the dice window, and the flat shapes to draw it with.
/// The eye is above and behind the shooter, and looks at the middle of the felt.
namespace ThrowView {

using Mesh   = std::vector<sf::Vertex>;      ///< Triangles
using Points = std::vector<sf::Vector2f>;

constexpr sf::Vector2f size{1020.0f, 645.0f};            ///< Of the window, with its title

sf::FloatRect scene();                                   ///< The window without its title
sf::Vector3f  eye();
sf::Vector2f  seen(sf::Vector3f point);
float         sizeAt(sf::Vector3f point);                ///< How long 1 is there
sf::Color     shaded(sf::Color color, float light);

void   add(Mesh& mesh, const Points& points, sf::Color color);   ///< A shape without dents
Points around(Points points);                            ///< The smallest such shape
void   addCircle(Points& points, sf::Vector2f middle, float radius, int corners);

} // namespace ThrowView

} // namespace Gui

//----------------------------------------------------------------

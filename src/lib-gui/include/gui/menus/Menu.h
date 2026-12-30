//----------------------------------------------------------------
//
// File: Menu.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// One line of a menu
struct MenuItem
{
    static constexpr char escape = 27;

    char        key = 0;          ///< Its hot key, in lower case. 0 for a heading.
    std::string words;
    std::string whyNot{};         ///< Grey, and the reason, when not empty
    bool        marked = false;   ///< The choice that is in effect
    std::string detail{};         ///< After the words, cut short when too long
};

class Menu
{
public:
    std::string           title;
    std::vector<MenuItem> items;
    float                 width = 400.0f;

    /// @name Observers
    /// @{
    sf::FloatRect area(sf::Vector2f corner) const;
    std::optional<std::size_t> itemAt(sf::Vector2f corner, sf::Vector2f point) const;
    std::optional<std::size_t> itemFor(char key) const;
    void draw(Canvas& canvas, const TableStyle& style, sf::Vector2f corner,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    sf::FloatRect row(sf::Vector2f corner, std::size_t item) const;
};

/*-----------------------------------------------------------*//**

@class Menu

@brief A list of choices, each with a hot key.

@li Every item that can be chosen has a key, shown in front of it. An item
    without one is a heading.
@li An item that does not apply is grey but keeps its place and its key, and
    says why when it is chosen.
@li The corner is where the menu is asked to be, usually at the mouse. area()
    moves it as needed to stay on the screen.

It knows nothing about what the items do. All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

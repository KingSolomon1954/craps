//----------------------------------------------------------------
//
// File: FloatingWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <functional>
#include <optional>
#include <string>

namespace Gui {

class FloatingWindow
{
public:
    static constexpr float titleHigh = 40.0f;

    /// @name Lifecycle
    /// @{
    FloatingWindow(std::string title, const sf::FloatRect& area);
    /// @}

    /// @name Modifiers
    /// @{
    void toggle() { isOpen_ = !isOpen_; grip_.reset(); }
    void close()  { isOpen_ = false;    grip_.reset(); }
    bool press(sf::Vector2f point);
    void drag(sf::Vector2f point);
    void release() { grip_.reset(); }
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return isOpen_; }
    bool isMoving() const { return grip_.has_value(); }
    bool covers(sf::Vector2f point) const { return isOpen_ && area_.contains(point); }
    const sf::FloatRect& area() const { return area_; }
    sf::FloatRect cross() const;
    sf::Vector2f inside(sf::Vector2f point) const { return point - area_.position; }
    void draw(Canvas& canvas, const TableStyle& style, std::optional<sf::Vector2f> mouse,
              const std::function<void(Canvas&)>& contents) const;
    /// @}

private:
    std::string   title_;
    sf::FloatRect area_;
    bool          isOpen_ = false;
    std::optional<sf::Vector2f> grip_;  ///< Where the title is held, while moving
};

/*-----------------------------------------------------------*//**

@class FloatingWindow

@brief A window over the table that the user can move and close.

@li press() tells whether the window took the click, which it does for all of
    its area, so what is under it gets none. The cross closes it, and the title
    bar takes hold of it.
@li drag() moves it while it is held, and never off the screen.
@li What is in it is drawn by a function, in coordinates from its upper left
    corner, the title bar included. inside() turns a point into those.

It knows nothing about what it shows. All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

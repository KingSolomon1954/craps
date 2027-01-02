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

/// Where the user left a window
struct WindowPlace
{
    sf::Vector2f corner;
    float        scale = 1.0f;   ///< 1 is the size it was designed in
};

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
    void toggle() { isOpen_ = !isOpen_; release(); }
    void open()   { isOpen_ = true;     release(); }
    void close()  { isOpen_ = false;    release(); }
    void put(const WindowPlace& place);
    void rename(const std::string& title) { title_ = title; }
    void setSmallest(float scale) { smallest_ = scale; }
    bool press(sf::Vector2f point);
    void drag(sf::Vector2f point);
    void release() { held_ = Held::Nothing; }
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return isOpen_; }
    bool isHeld() const { return held_ != Held::Nothing; }
    bool covers(sf::Vector2f point) const { return isOpen() && area().contains(point); }
    const WindowPlace& place() const { return place_; }
    float         scale() const;
    sf::FloatRect area() const;
    sf::FloatRect cross() const;
    sf::FloatRect grip() const;
    sf::Vector2f  inside(sf::Vector2f point) const;
    void draw(Canvas& canvas, const TableStyle& style, std::optional<sf::Vector2f> mouse,
              const std::function<void(Canvas&)>& contents) const;
    /// @}

private:
    enum class Held { Nothing, Title, Grip };

    std::string  title_;
    sf::Vector2f size_;               ///< At a scale of 1
    WindowPlace  place_;              ///< As the user wants it
    bool         isOpen_ = false;
    float        smallest_ = 0.5f;
    Held         held_ = Held::Nothing;
    sf::Vector2f offset_;             ///< From the mouse to the corner that is held

    sf::Vector2f onTable(sf::Vector2f inside) const;
};

/*-----------------------------------------------------------*//**

@class FloatingWindow

@brief A window over the table that the user can move, resize and close.

@li press() tells whether the window took the click, which it does for all of
    its area, so what is under it gets none. The cross closes it, and the title
    bar and the grip in the lower right corner take hold of it.
@li drag() moves or resizes it while it is held, and never off the screen. Its
    shape stays the same, and all that is in it grows and shrinks with it.
@li setSmallest() is the least scale that can be read, which depends on the size
    of the game's window. place() keeps the size the user chose, so a window
    that had to be larger for a while goes back to it.
@li What is in it is drawn by a function, in coordinates from its upper left
    corner at a scale of 1, the title bar included. inside() turns a point into
    those.

It knows nothing about what it shows. All other points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

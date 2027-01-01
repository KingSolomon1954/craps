//----------------------------------------------------------------
//
// File: DesktopWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/core/GuiMemory.h>
#include <gui/draw/Canvas.h>
#include <gui/style/Fonts.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <functional>
#include <optional>
#include <string>

namespace Gui {

class DesktopWindow
{
public:
    /// @name Lifecycle
    /// @{
    DesktopWindow(const Fonts& fonts, const TableStyle& style, std::string title,
                  sf::Vector2i offset);
    /// @}

    /// @name Modifiers
    /// @{
    void recall(const std::optional<DesktopPlace>& place) { place_ = place; }
    bool open(sf::Vector2i game);       ///< Where the game's window is. True when it is new.
    void close();
    void expire() { stale_ = true; }    ///< What it shows has changed
    void update(const std::function<void(const sf::Event&)>& handle,
                const std::function<void(Canvas&)>& draw);   ///< Once in each frame
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return window_.isOpen(); }
    std::optional<DesktopPlace> place() const;    ///< Nothing when it was never open
    sf::Vector2f toDesign(sf::Vector2i pixel) const;
    /// @}

private:
    const Fonts&                fonts_;
    const TableStyle&           style_;
    std::string                 title_;
    sf::Vector2i                offset_;
    sf::RenderWindow            window_;
    std::optional<DesktopPlace> place_;    ///< Where it was when it was last closed
    bool                        stale_ = false;
    sf::Clock                   drawn_;    ///< Since the last time
};

/*-----------------------------------------------------------*//**

@class DesktopWindow

@brief A window of the desktop, next to that of the game.

The user can put it anywhere, also on another monitor, while the game goes on. What is in
it is up to the owner.

@li It belongs to the same thread as the window of the game, which calls update()
    in each frame. It draws only when something changed, and now and then in case
    the desktop lost the picture.
@li The first time it opens a little below and right of the window of the game, by the
    offset, and then where it was last.
@li Opening it while it is open brings it to the front.
@li It closes itself when the user closes it. handle gets all other events.
@li It draws in the design units of the table.

*/

} // namespace Gui

//----------------------------------------------------------------

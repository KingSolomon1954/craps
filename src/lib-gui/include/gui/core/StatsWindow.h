//----------------------------------------------------------------
//
// File: StatsWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/core/GuiMemory.h>
#include <gui/model/ShownTable.h>
#include <gui/stats/StatsScreen.h>
#include <gui/style/Fonts.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <optional>

namespace Gui {

class StatsWindow
{
public:
    /// @name Lifecycle
    /// @{
    StatsWindow(const Fonts& fonts, const TableStyle& style);
    /// @}

    /// @name Modifiers
    /// @{
    void recall(const std::optional<DesktopPlace>& place) { place_ = place; }
    void open(const StatsSubject& subject, sf::Vector2i game);  ///< And where the game's window is
    void expire() { stale_ = true; }              ///< There is a new copy of the table
    void update(const ShownTable& table);         ///< Once in each frame
    /// @}

    /// @name Observers
    /// @{
    std::optional<StatsSubject> subject() const;  ///< Nothing while it is closed
    std::optional<DesktopPlace> place() const;    ///< Nothing when it was never open
    /// @}

private:
    const Fonts&                fonts_;
    const TableStyle&           style_;
    sf::RenderWindow            window_;
    StatsScreen                 screen_;
    std::optional<DesktopPlace> place_;    ///< Where it was when it was last closed
    bool                        stale_ = false;
    sf::Clock                   drawn_;    ///< Since the last time

    void handle(const sf::Event& event, const ShownTable& table);
    void close();
    void draw(const ShownTable& table);
};

/*-----------------------------------------------------------*//**

@class StatsWindow

@brief The statistics in a window of the desktop, next to that of the game.

The user can put it anywhere, also on another monitor. The game goes on, and the
numbers follow it.

@li It belongs to the same thread as the window of the game, which calls update()
    in each frame. It draws only when something changed, and now and then in case
    the desktop lost the picture.
@li The first time it opens a little below and right of the window of the game, and
    then where it was last.
@li Opening it while it is open brings it to the front.
@li It has keys of its own: the arrows, a, and Escape to close it. The keys that
    bet and roll work only in the window of the game.

*/

} // namespace Gui

//----------------------------------------------------------------

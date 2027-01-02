//----------------------------------------------------------------
//
// File: StatsWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/core/DesktopWindow.h>
#include <gui/model/ShownTable.h>
#include <gui/stats/StatsScreen.h>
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
    void recall(const std::optional<DesktopPlace>& place) { window_.recall(place); }
    void open(const StatsRequest& request, sf::Vector2i game);  ///< And where the game's window is
    void expire() { window_.expire(); }           ///< There is a new copy of the table
    void update(const ShownTable& table);         ///< Once in each frame
    /// @}

    /// @name Observers
    /// @{
    std::optional<StatsSubject> subject() const;  ///< Nothing while it is closed
    std::optional<DesktopPlace> place() const { return window_.place(); }
    /// @}

private:
    const TableStyle& style_;
    DesktopWindow     window_;
    StatsScreen       screen_;

    void handle(const sf::Event& event, const ShownTable& table);
};

/*-----------------------------------------------------------*//**

@class StatsWindow

@brief The statistics, in a DesktopWindow. The game goes on, and the numbers follow it.

@li It has keys of its own: the arrows, a, and Escape to close it. The keys that
    bet and roll work only in the window of the game.

*/

} // namespace Gui

//----------------------------------------------------------------

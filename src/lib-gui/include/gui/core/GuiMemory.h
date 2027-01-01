//----------------------------------------------------------------
//
// File: GuiMemory.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/windows/FloatingWindow.h>
#include <filesystem>
#include <optional>

namespace Gui {

/// A window of the desktop, in pixels
struct DesktopPlace
{
    sf::Vector2i corner;
    sf::Vector2u size;
};

struct GuiMemory
{
    static constexpr auto fileName = "gui-state.yaml";

    bool                       betTips = true;
    std::optional<WindowPlace> progressive;   ///< Nothing when it was never kept
    std::optional<WindowPlace> deepRolls;     ///< The same
    std::optional<WindowPlace> shooterHands;
    std::optional<WindowPlace> diceStats;
    std::optional<WindowPlace> hotKeys;
    std::optional<DesktopPlace> statistics{};

    static GuiMemory load(const std::filesystem::path& stateDir);
    void save(const std::filesystem::path& stateDir) const;  // throws std::runtime_error
};

/*-----------------------------------------------------------*//**

@struct GuiMemory

@brief What the GUI remembers between games: where its windows go, and settings.

@code
settings:
  betTips: true
windows:
  progressive:  { x: 236, y: 100, scale: 1 }
  deepRolls:    { x: 588, y: 120, scale: 1 }
  shooterHands: { x: 380, y: 120, scale: 1 }
  diceStats:    { x: 380, y: 110, scale: 1 }
  hotKeys:      { x: 580, y: 300, scale: 1 }
  statistics:   { x: 1400, y: 90, width: 1280, height: 720 }   # Pixels
@endcode

It is in the user's state directory. It is apart from state.yaml, which the
console writes too, and which says who plays where.

Whether a window was open is not kept. A game is a new session and starts with
only the table.

load() never throws. A file that is missing or cannot be read is the same as
none, and so is a part of it that makes no sense. The game can always start.

*/

} // namespace Gui

//----------------------------------------------------------------

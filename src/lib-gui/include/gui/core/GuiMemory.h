//----------------------------------------------------------------
//
// File: GuiMemory.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/DiceShow.h>
#include <gui/animation/PlayerHands.h>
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
    float                      diceStay = DiceShow::usualStay;  ///< In seconds, after landing
    std::optional<WindowPlace> progressive;   ///< Nothing when it was never kept
    std::optional<WindowPlace> deepRolls;     ///< The same
    std::optional<WindowPlace> hotKeys;
    std::optional<WindowPlace> dice{};
    std::optional<DesktopPlace> statistics{};
    std::optional<DesktopPlace> help{};
    PlayerHands::Looks hands{};               ///< How each player throws the dice

    static GuiMemory load(const std::filesystem::path& stateDir);
    void save(const std::filesystem::path& stateDir) const;  // throws std::runtime_error
};

/*-----------------------------------------------------------*//**

@struct GuiMemory

@brief What the GUI remembers between games: where its windows go, and settings.

@code
settings:
  betTips: true
  diceStay: 2        # Seconds the dice window stays after the dice land
windows:
  progressive:  { x: 236, y: 100, scale: 1 }
  deepRolls:    { x: 588, y: 120, scale: 1 }
  hotKeys:      { x: 580, y: 300, scale: 1 }
  dice:         { x: 450, y: 180, scale: 1 }
  statistics:   { x: 1400, y: 90, width: 1280, height: 720 }   # Pixels
  help:         { x: 1400, y: 90, width: 1280, height: 720 }
hands:               # By the player's id
  e7fcde92-7a5a-4e8e-a565-5a42bcb40c14: { style: Wall Smacker, skin: Medium }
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

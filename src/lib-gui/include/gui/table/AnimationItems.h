//----------------------------------------------------------------
//
// File: AnimationItems.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/AnimationSpeed.h>
#include <gui/menus/Menu.h>
#include <optional>

namespace Gui {

/// How fast the dice fly, or not at all. A dot marks the speed in effect.
Menu animationMenu(Ctrl::AnimationSpeed now);

/// The one with that key, or nothing
std::optional<Ctrl::AnimationSpeed> animationFor(char key);

/// How long the dice window stays after the dice land, in seconds
Menu diceStayMenu(float now);
std::optional<float> diceStayFor(char key);

} // namespace Gui

//----------------------------------------------------------------

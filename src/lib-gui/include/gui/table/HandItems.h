//----------------------------------------------------------------
//
// File: HandItems.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/PlayerHands.h>
#include <gui/menus/Menu.h>
#include <optional>

namespace Gui {

/// One of the two changes, or none
struct HandChange
{
    std::optional<ThrowStyle> style{};
    std::optional<SkinTone>   skin{};

    explicit operator bool() const { return style || skin; }
};

/// How the user throws the dice, and the skin tone of the hand. Dots mark those in effect.
Menu handMenu(HandLook now);

/// What the item with that key changes
HandChange handChangeFor(char key);

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: HotKey.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Window/Keyboard.hpp>

namespace Gui {

/// The character of a hot key, or 0. Not from typed text, which repeats while a
/// key is down.
char hotKey(sf::Keyboard::Key key);

} // namespace Gui

//----------------------------------------------------------------

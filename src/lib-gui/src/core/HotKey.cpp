//----------------------------------------------------------------
//
// File: HotKey.cpp
//
//----------------------------------------------------------------

#include <gui/core/HotKey.h>
#include <gui/menus/Menu.h>
#include <gui/windows/EntryWindow.h>

//----------------------------------------------------------------

char
Gui::hotKey(sf::Keyboard::Key key)
{
    using Key = sf::Keyboard::Key;
    const auto from = [key](Key first, char character)
    {
        return static_cast<char>(character + static_cast<int>(key) -
                                 static_cast<int>(first));
    };
    if (key >= Key::A       && key <= Key::Z)       return from(Key::A, 'a');
    if (key >= Key::Num0    && key <= Key::Num9)    return from(Key::Num0, '0');
    if (key >= Key::Numpad0 && key <= Key::Numpad9) return from(Key::Numpad0, '0');
    switch (key)
    {
        case Key::Escape:    return MenuItem::escape;
        case Key::Enter:     return EntryWindow::enter;  // The number pad's too
        case Key::Backspace: return EntryWindow::backspace;
        default:             return '\0';
    }
}

//----------------------------------------------------------------

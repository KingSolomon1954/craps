//----------------------------------------------------------------
//
// File: EntryWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// What an EntryWindow asks for
struct EntryForm
{
    std::string title;
    std::vector<std::string> lines;   ///< Above the box
    std::string text;                 ///< In the box at first
    std::size_t longest    = 10;      ///< Characters
    bool        digitsOnly = false;
};

class EntryWindow
{
public:
    static constexpr char enter     = '\r';
    static constexpr char backspace = '\b';
    static constexpr char escape    = 27;

    enum class Answer { None, Done, Cancelled };

    /// @name Modifiers
    /// @{
    void open(EntryForm form);
    void type(char32_t character);
    Answer key(char key);
    Answer press(sf::Vector2f corner, sf::Vector2f point) const;
    void refuse(const std::string& why) { whyNot_ = why; }
    /// @}

    /// @name Observers
    /// @{
    const std::string& text() const { return form_.text; }
    const std::string& whyNot() const { return whyNot_; }
    sf::FloatRect area(sf::Vector2f corner) const;
    sf::FloatRect okButton(sf::Vector2f corner) const;
    sf::FloatRect cancelButton(sf::Vector2f corner) const;
    void draw(Canvas& canvas, const TableStyle& style, sf::Vector2f corner,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    EntryForm   form_;
    std::string whyNot_;
    bool        untouched_ = true;  ///< The first character replaces the text
};

/*-----------------------------------------------------------*//**

@class EntryWindow

@brief A small window to type one thing, such as an amount or a name.

@li The text it starts with is lit, and is replaced by the first character
    typed or taken away with one Backspace. Enter keeps it.
@li It takes the characters of plain ASCII, or only digits.
@li Whoever opened it decides whether the text will do. refuse() shows why not,
    until the next key.
@li The corner is where the window is asked to be. area() moves it as needed to
    stay on the screen.

It knows nothing about what the text is for. All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: Fonts.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Graphics/Font.hpp>
#include <filesystem>

namespace Gui {

enum class Face
{
    Heading,   ///< Cinzel. Its small letters are small capitals.
    Text,      ///< Libre Baskerville
    TextBold
};

class Fonts
{
public:
    /// @name Lifecycle
    /// @{
    explicit Fonts(const std::filesystem::path& dir);
    /// @}

    /// @name Observers
    /// @{
    const sf::Font& get(Face face) const;
    /// @}

private:
    sf::Font heading_;
    sf::Font text_;
    sf::Font textBold_;
};

/*-----------------------------------------------------------*//**

@class Fonts

@brief The fonts that come with the game, in assets/fonts.

The constructor throws std::runtime_error when a file is missing or is
not a font.

*/

} // namespace Gui

//----------------------------------------------------------------

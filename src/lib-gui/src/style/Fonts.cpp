//----------------------------------------------------------------
//
// File: Fonts.cpp
//
//----------------------------------------------------------------

#include <gui/style/Fonts.h>
#include <stdexcept>

using namespace Gui;

namespace {

sf::Font
load(const std::filesystem::path& file)
{
    sf::Font font;
    if (!std::filesystem::exists(file) || !font.openFromFile(file))
    {
        throw std::runtime_error("Unable to load the font " + file.string());
    }
    return font;
}

} // namespace

//----------------------------------------------------------------

Fonts::Fonts(const std::filesystem::path& dir)
    : heading_ (load(dir / "Cinzel-Bold.ttf"))
    , text_    (load(dir / "LibreBaskerville-Regular.ttf"))
    , textBold_(load(dir / "LibreBaskerville-Bold.ttf"))
{
}

//----------------------------------------------------------------

const sf::Font&
Fonts::get(Face face) const
{
    switch (face)
    {
        case Face::Heading:  return heading_;
        case Face::Text:     return text_;
        case Face::TextBold: return textBold_;
    }
    return text_;
}

//----------------------------------------------------------------

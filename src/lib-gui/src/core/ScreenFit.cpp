//----------------------------------------------------------------
//
// File: ScreenFit.cpp
//
//----------------------------------------------------------------

#include <gui/core/ScreenFit.h>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

ScreenFit::ScreenFit(sf::Vector2f design, sf::Vector2u window)
    : scale(1.0f)
    , view(design / 2.0f, design)
{
    if (window.x == 0 || window.y == 0) return;  // Nothing to see

    const sf::Vector2f size(window);
    scale = std::min(size.x / design.x, size.y / design.y);
    const sf::Vector2f part{design.x * scale / size.x, design.y * scale / size.y};
    view.setViewport({{(1.0f - part.x) / 2.0f, (1.0f - part.y) / 2.0f}, part});
}

//----------------------------------------------------------------

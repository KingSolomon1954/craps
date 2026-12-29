//----------------------------------------------------------------
//
// File: Die.cpp
//
//----------------------------------------------------------------

#include <gui/draw/Die.h>

//----------------------------------------------------------------

void
Gui::drawDie(Canvas& canvas, const TableStyle& style, sf::Vector2f topLeft,
             float size, unsigned value)
{
    const sf::FloatRect area{topLeft, {size, size}};
    const float         corner = size * 0.2f;
    canvas.box(area, style.die, corner);
    canvas.frame(area, style.dieEdge, size * 0.05f, corner);

    auto spot = [&](float x, float y)
    {
        canvas.disc(topLeft + sf::Vector2f{x, y} * size, size * 0.095f, style.white);
    };
    if (value % 2 == 1) spot(0.50f, 0.50f);
    if (value >= 2)   { spot(0.25f, 0.25f); spot(0.75f, 0.75f); }
    if (value >= 4)   { spot(0.75f, 0.25f); spot(0.25f, 0.75f); }
    if (value == 6)   { spot(0.25f, 0.50f); spot(0.75f, 0.50f); }
}

//----------------------------------------------------------------

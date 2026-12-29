//----------------------------------------------------------------
//
// File: Chip.cpp
//
//----------------------------------------------------------------

#include <gui/draw/Chip.h>

//----------------------------------------------------------------

void
Gui::drawChip(Canvas& canvas, const TableStyle& style, sf::Vector2f center,
              float diameter, unsigned amount, const Gradient& rim)
{
    const float    radius = diameter / 2.0f;
    const float    width  = diameter * 0.125f;
    const Gradient shadow{sf::Color{0, 0, 0, 100}};

    canvas.disc(center + sf::Vector2f{0.0f, diameter * 0.08f}, radius, shadow);
    canvas.disc(center, radius, style.chipFor(amount).color);
    canvas.ring(center, radius - width / 2.0f, rim, width);
    canvas.ring(center, radius * 0.45f, Gradient{sf::Color{255, 255, 255, 180}},
                diameter * 0.045f);
}

//----------------------------------------------------------------

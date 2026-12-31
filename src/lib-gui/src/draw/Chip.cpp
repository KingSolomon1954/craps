//----------------------------------------------------------------
//
// File: Chip.cpp
//
//----------------------------------------------------------------

#include <gui/draw/Chip.h>
#include <string>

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

void
Gui::drawOffButton(Canvas& canvas, const TableStyle& style, sf::Vector2f center,
                   float diameter)
{
    const float        radius = diameter / 2.0f;
    const sf::Vector2f at     = center + sf::Vector2f{0.55f, -0.55f} * radius;
    canvas.disc(center, radius, Gradient{sf::Color{0, 0, 0, 120}});
    canvas.disc(at, diameter * 0.24f, Gradient{sf::Color{16, 16, 16}});
    canvas.ring(at, diameter * 0.24f, style.white, diameter * 0.07f);
}

//----------------------------------------------------------------

void
Gui::drawBankChip(Canvas& canvas, const TableStyle& style, sf::Vector2f center,
                  float diameter, std::size_t chip, bool lit)
{
    const float      radius = diameter / 2.0f;
    const ChipStyle& look   = style.chips[chip];
    const Gradient   dark{sf::Color{17, 17, 17}};
    const Gradient&  ink    = chip == 0 ? dark : style.white;
    const std::string value = "$" + std::to_string(look.value);

    canvas.disc(center + sf::Vector2f{0.0f, 5.0f}, radius, Gradient{sf::Color{0, 0, 0, 120}});
    canvas.disc(center, radius, look.color);
    canvas.dashes(center, radius * 0.86f, chip == 0 ? style.feltTitle : style.white,
                  radius * 0.24f, 8);
    canvas.ring(center, radius, lit ? style.white : style.gold, lit ? 5.0f : 3.0f);
    canvas.ring(center, radius * 0.68f, style.gold, 2.0f);
    canvas.text(value, center + sf::Vector2f{0.0f, radius * 0.19f},
                {Face::TextBold, value.size() > 3 ? 19.0f : 25.0f, ink});
}

//----------------------------------------------------------------

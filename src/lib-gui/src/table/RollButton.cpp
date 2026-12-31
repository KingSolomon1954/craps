//----------------------------------------------------------------
//
// File: RollButton.cpp
//
//----------------------------------------------------------------

#include <gui/table/RollButton.h>

//----------------------------------------------------------------

sf::FloatRect
Gui::rollButton()
{
    return {{1602.0f, 989.0f}, {300.0f, 82.0f}};
}

//----------------------------------------------------------------

void
Gui::drawRollButton(Canvas& canvas, const TableStyle& style, bool lit)
{
    const sf::FloatRect area = rollButton();
    canvas.box(area, lit ? style.rollHot : style.roll, 16.0f);
    canvas.frame(area, style.gold, 5.0f, 16.0f);
    canvas.text("ROLL DICE", area.getCenter() + sf::Vector2f{0.0f, 13.0f},
                {Face::Heading, 36.0f, style.gold});
}

//----------------------------------------------------------------

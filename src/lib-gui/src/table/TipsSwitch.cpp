//----------------------------------------------------------------
//
// File: TipsSwitch.cpp
//
//----------------------------------------------------------------

#include <gui/table/TipsSwitch.h>

//----------------------------------------------------------------
//
// In the lower right corner of the rail, beside the last seat.
//
sf::FloatRect
Gui::tipsSwitch()
{
    return {{1728.0f, 894.0f}, {136.0f, 40.0f}};
}

//----------------------------------------------------------------

void
Gui::drawTipsSwitch(Canvas& canvas, const TableStyle& style, bool on, bool lit)
{
    constexpr float side  = 24.0f;
    constexpr float inset = 6.0f;
    const sf::FloatRect area = tipsSwitch();
    const sf::Vector2f  at{area.position.x + 8.0f, area.getCenter().y - side / 2.0f};
    const sf::Vector2f  in{inset, inset};

    canvas.box({at, {side, side}}, lit ? style.hot : style.bar, 4.0f);
    canvas.frame({at, {side, side}}, style.gold, 2.5f, 4.0f);
    if (on)
    {
        canvas.box({at + in, sf::Vector2f{side, side} - 2.0f * in}, style.gold, 2.0f);
    }
    canvas.text("Bet tips", {at.x + side + 10.0f, area.getCenter().y + 7.0f},
                {Face::Text, 20.0f, style.white, Align::Left});
}

//----------------------------------------------------------------

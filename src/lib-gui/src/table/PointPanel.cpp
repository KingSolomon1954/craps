//----------------------------------------------------------------
//
// File: PointPanel.cpp
//
//----------------------------------------------------------------

#include <gui/table/PointPanel.h>
#include <gui/draw/Die.h>
#include <algorithm>
#include <string>

//----------------------------------------------------------------

void
Gui::drawPointPanel(Canvas& canvas, const TableStyle& style,
                    const ShownTable& table)
{
    const sf::FloatRect area{{128.0f, 104.0f}, {620.0f, 74.0f}};
    const auto at = [&](float x, float y) { return area.position + sf::Vector2f{x, y}; };
    const TextLook label{Face::Text, 18.0f, style.gold, Align::Left};

    canvas.box(area, style.bar, 8.0f);
    canvas.frame(area, style.gold, 2.0f, 8.0f);

    const bool comeOut = table.point == 0;
    canvas.text(comeOut ? "COME OUT" : "Point " + std::to_string(table.point),
                at(16.0f, 32.0f),
                {Face::Heading, 26.0f, comeOut ? style.point : style.gold, Align::Left});
    canvas.text("Roll #" + std::to_string(table.rolls), at(16.0f, 60.0f),
                {Face::Text, 20.0f, style.white, Align::Left});

    canvas.text("Shooter", at(190.0f, 30.0f), label);
    const auto shooter = std::ranges::find_if(table.seats, [](const auto& player)
    {
        return player && player->isShooter;
    });
    if (shooter != table.seats.end())
    {
        const auto seat = static_cast<std::size_t>(shooter - table.seats.begin());
        const TextLook look{Face::TextBold, 22.0f,
                            style.seats[seat], Align::Left};
        canvas.text(canvas.cutToFit((*shooter)->name, look, 215.0f),
                    at(190.0f, 60.0f), look);
    }

    canvas.text("Last roll", at(422.0f, 45.0f), label);
    if (table.rolls > 0)
    {
        drawDie(canvas, style, at(518.0f, 17.0f), 40.0f, table.die1);
        drawDie(canvas, style, at(566.0f, 17.0f), 40.0f, table.die2);
    }
}

//----------------------------------------------------------------

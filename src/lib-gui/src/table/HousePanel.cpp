//----------------------------------------------------------------
//
// File: HousePanel.cpp
//
//----------------------------------------------------------------

#include <gui/table/HousePanel.h>
#include <gui/table/Words.h>
#include <array>
#include <string>

//----------------------------------------------------------------

void
Gui::drawHousePanel(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    const sf::FloatRect area{{1182.0f, 104.0f}, {610.0f, 74.0f}};
    const ShownHouse&   house = table.house;
    const auto at = [&](float x, float y) { return area.position + sf::Vector2f{x, y}; };
    const auto colorOf = [&](int amount) -> const Gradient&
    {
        return amount > 0 ? style.win : amount < 0 ? style.lose : style.white;
    };

    canvas.box(area, style.bar, 8.0f);
    canvas.frame(area, style.gold, 2.0f, 8.0f);
    canvas.text("HOUSE", at(55.0f, 23.0f), {Face::Heading, 20.0f, style.gold});
    canvas.castle(at(55.0f, 49.0f), 38.0f, style.gold);

    const int      last  = static_cast<int>(house.lastIn) - static_cast<int>(house.lastOut);
    const unsigned total = house.won + house.lost;

    struct Line { std::string label; std::string words; Gradient color; };
    struct Column { float left; float tab; float width; std::array<Line, 3> lines; };
    const std::array<Column, 2> columns
    {{
        { 114.0f, 88.0f, 200.0f,
          {{ { "Net", signedMoney(house.net), colorOf(house.net) },
             { "On table", betsOnTable(house.numBets, house.onTable), style.white },
             { "Last roll", signedMoney(last) + "  " + std::to_string(house.lastIn) +
                       "W, " + std::to_string(house.lastOut) + "L", colorOf(last) } }} },
        { 418.0f, 52.0f, 132.0f,
          {{ { "Bets", std::to_string(total), style.white },
             { "Won",  std::to_string(house.won)  + ", " + percent(house.won, total),
               style.white },
             { "Lost", std::to_string(house.lost) + ", " + percent(house.lost, total),
               style.white } }} }
    }};

    const TextLook look{Face::Text, 18.0f, style.white, Align::Left};
    for (const Column& column : columns)
    {
        float y = 21.0f;
        for (const Line& line : column.lines)
        {
            canvas.row({{line.label, style.gold}}, at(column.left, y), look, column.tab);
            canvas.row({{line.words, line.color}}, at(column.left + column.tab, y),
                       look, column.width);
            y += 23.0f;
        }
    }
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: DeepRolls.cpp
//
//----------------------------------------------------------------

#include <gui/table/DeepRolls.h>
#include <gui/draw/Die.h>
#include <gui/table/RollHistory.h>
#include <algorithm>
#include <string>

using namespace Gui;

namespace {

constexpr sf::Vector2f first{12.0f, 50.0f};
constexpr sf::Vector2f cellSize{120.0f, 27.0f};

} // namespace

//----------------------------------------------------------------

sf::FloatRect
DeepRolls::cell(std::size_t roll)
{
    return {first + sf::Vector2f{cellSize.x * static_cast<float>(roll / rows),
                                 cellSize.y * static_cast<float>(roll % rows)},
            cellSize};
}

//----------------------------------------------------------------

void
DeepRolls::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    using What = ShownRoll::What;
    constexpr float dieSize = 21.0f;
    constexpr float high    = cellSize.y * static_cast<float>(rows);
    const TextLook  plain{Face::Text, 18.0f, style.white, Align::Left};
    const float     foot = size.y - 18.0f;

    for (std::size_t column = 1; column < columns; ++column)
    {
        const sf::Vector2f top = cell(column * rows).position;
        canvas.box({top - sf::Vector2f{0.75f, 0.0f}, {1.5f, high}}, style.off);
    }
    if (table.history.empty())
    {
        canvas.text("No rolls yet", cell(0).position + sf::Vector2f{10.0f, 20.0f}, plain);
        return;
    }

    const std::size_t count = std::min(table.history.size(), rows * columns);
    for (std::size_t i = 0; i < count; ++i)
    {
        const ShownRoll&   roll = table.history[i];
        const sf::Vector2f at   = cell(i).position;
        const bool         bold = roll.what != What::Plain;
        canvas.text(std::to_string(roll.die1 + roll.die2), at + sf::Vector2f{42.0f, 20.0f},
                    {bold ? Face::TextBold : Face::Text, 20.0f,
                     rollColor(style, roll.what), Align::Right});
        drawDie(canvas, style, at + sf::Vector2f{56.0f, 3.0f}, dieSize, roll.die1);
        drawDie(canvas, style, at + sf::Vector2f{82.0f, 3.0f}, dieSize, roll.die2);
    }

    canvas.box({{first.x, first.y + high + 6.0f}, {size.x - 2.0f * first.x, 1.5f}},
               style.off);
    TextLook legend = plain;
    legend.face = Face::TextBold;
    canvas.row({{"Point established    ", rollColor(style, What::Point)},
                {"Point made    ",        rollColor(style, What::Winner)},
                {"Seven out",             rollColor(style, What::SevenOut)}},
               {22.0f, foot}, legend, 440.0f);
    canvas.text(std::to_string(count) + (count == 1 ? " roll" : " rolls, newest at the top left"),
                {size.x - 40.0f, foot},
                {Face::Text, 16.0f, style.white, Align::Right});
}

//----------------------------------------------------------------

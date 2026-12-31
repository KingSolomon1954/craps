//----------------------------------------------------------------
//
// File: RollHistory.cpp
//
//----------------------------------------------------------------

#include <gui/table/RollHistory.h>
#include <gui/table/Words.h>
#include <string>

using namespace Gui;

//----------------------------------------------------------------

const Gradient&
Gui::rollColor(const TableStyle& style, ShownRoll::What what)
{
    switch (what)
    {
        case ShownRoll::What::Plain:    return style.white;
        case ShownRoll::What::Point:    return style.point;
        case ShownRoll::What::Winner:   return style.gold;
        case ShownRoll::What::SevenOut: return style.lose;
    }
    return style.white;
}

//----------------------------------------------------------------

sf::FloatRect
Gui::rollHistoryArea()
{
    return {{0.0f, 46.0f}, {1920.0f, 44.0f}};
}

//----------------------------------------------------------------

void
Gui::drawRollHistory(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    constexpr float baseline = 76.0f;
    constexpr float right    = 1900.0f;
    const float     gap =
        table.rollFormat == Ctrl::RollHistoryFormat::Commas ? 6.0f : 16.0f;

    canvas.text("ROLLS", {20.0f, baseline - 1.0f},
                {Face::Heading, 20.0f, style.gold, Align::Left});

    float x = 112.0f;
    for (const ShownRoll& roll : table.history)
    {
        const bool plain = roll.what == ShownRoll::What::Plain;
        const TextLook look{plain ? Face::Text : Face::TextBold, 22.0f,
                            rollColor(style, roll.what), Align::Left};
        const std::string words = rollWords(roll, table.rollFormat);
        const float       wide  = canvas.textWidth(words, look);
        if (x + wide > right) break;
        canvas.text(words, {x, baseline}, look);
        x += wide + gap;
    }
}

//----------------------------------------------------------------

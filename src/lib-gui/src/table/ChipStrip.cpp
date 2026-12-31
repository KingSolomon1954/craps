//----------------------------------------------------------------
//
// File: ChipStrip.cpp
//
//----------------------------------------------------------------

#include <gui/table/ChipStrip.h>
#include <gui/draw/Chip.h>
#include <algorithm>
#include <string>

using namespace Gui;

namespace {

constexpr float radius = 41.0f;
constexpr sf::FloatRect amountBox{{1106.0f, 995.0f}, {160.0f, 70.0f}};

bool
onChip(std::size_t chip, sf::Vector2f point)
{
    return (point - ChipStrip::chipCenter(chip)).lengthSquared() <= radius * radius;
}

} // namespace

//----------------------------------------------------------------

sf::Vector2f
ChipStrip::chipCenter(std::size_t chip)
{
    return {740.0f + static_cast<float>(chip) * 98.0f, 1030.0f};
}

//----------------------------------------------------------------

sf::FloatRect
ChipStrip::clearButton()
{
    return {{1284.0f, 995.0f}, {110.0f, 70.0f}};
}

//----------------------------------------------------------------

sf::FloatRect
ChipStrip::undoButton()
{
    return {{1406.0f, 995.0f}, {110.0f, 70.0f}};
}

//----------------------------------------------------------------

bool
ChipStrip::press(sf::Vector2f point, const TableStyle& style)
{
    if (clearButton().contains(point))
    {
        clear();
        return true;
    }
    for (std::size_t i = 0; i < style.chips.size(); ++i)
    {
        if (!onChip(i, point)) continue;
        amount_ = std::min(most, amount_ + style.chips[i].value);
        return true;
    }
    return false;
}

//----------------------------------------------------------------

void
ChipStrip::draw(Canvas& canvas, const TableStyle& style,
                std::optional<sf::Vector2f> mouse, bool canUndo,
                bool alarm) const
{
    for (std::size_t i = 0; i < style.chips.size(); ++i)
    {
        const bool lit = mouse && onChip(i, *mouse);
        drawBankChip(canvas, style, chipCenter(i), 2.0f * radius, i, lit);
    }

    canvas.box(amountBox, alarm ? style.rollHot : Gradient{sf::Color::Black}, 10.0f);
    canvas.frame(amountBox, style.gold, 3.0f, 10.0f);
    const sf::Vector2f middle = amountBox.getCenter();
    if (amount_ > 0)
    {
        canvas.row({{Gen::MoneyUtils::toString(amount_), style.gold}},
                   middle + sf::Vector2f{0.0f, 12.0f},
                   {Face::TextBold, 34.0f, style.gold}, amountBox.size.x - 20.0f);
    }
    else
    {
        canvas.text("Last fill", middle + sf::Vector2f{0.0f, 8.0f},
                    {Face::Text, 24.0f, style.gold});
    }

    auto button = [&](const sf::FloatRect& area, const std::string& words, bool on)
    {
        const bool lit = on && mouse && area.contains(*mouse);
        canvas.box(area, lit ? style.hot : style.feltTitle, 10.0f);
        canvas.frame(area, on ? style.gold : style.off, 2.0f, 10.0f);
        canvas.text(words, area.getCenter() + sf::Vector2f{0.0f, 8.0f},
                    {Face::TextBold, 24.0f, on ? style.white : style.off});
    };
    button(clearButton(), "Clear", true);
    button(undoButton(),  "Undo",  canUndo);
}

//----------------------------------------------------------------

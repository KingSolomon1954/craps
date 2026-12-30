//----------------------------------------------------------------
//
// File: Seats.cpp
//
//----------------------------------------------------------------

#include <gui/table/Seats.h>
#include <gui/draw/Die.h>
#include <gui/table/TableLayout.h>
#include <gui/table/Words.h>
#include <string>

using namespace Gui;

namespace {

static_assert(ShownTable::numSeats == TableLayout::numSeats);

constexpr float corner  = 8.0f;
constexpr float dieSize = 18.0f;
constexpr float margin  = 8.0f;

//----------------------------------------------------------------

struct Seat
{
    sf::FloatRect area;
    bool          atEnd;   ///< Narrow, with one thing on a line
};

Seat
place(std::size_t seat)
{
    const bool atEnd = seat == 0 || seat == TableLayout::numSeats - 1;
    const sf::Vector2f size = atEnd ? sf::Vector2f{104.0f, 104.0f}
                                    : sf::Vector2f{212.0f,  84.0f};
    const sf::Vector2f middle =
        seat == 0 ? sf::Vector2f{64.0f, 518.0f} :
        atEnd     ? sf::Vector2f{1856.0f, 518.0f} :
                    sf::Vector2f{336.0f + static_cast<float>(seat - 1) * 416.0f, 914.0f};
    return {{middle - size / 2.0f, size}, atEnd};
}

//----------------------------------------------------------------
//
// The name, cut short when it is long, and a die for the shooter.
//
void
drawName(Canvas& canvas, const TableStyle& style, const ShownPlayer& player,
         sf::Vector2f baseline, float width, const Gradient& color)
{
    TextLook look{Face::TextBold, 20.0f, color, Align::Left};
    const float die  = player.isShooter ? dieSize + 6.0f : 0.0f;
    const std::string name = canvas.cutToFit(player.name, look, width - die);
    const float wide = canvas.textWidth(name, look);
    const float left = baseline.x - (wide + die) / 2.0f;
    canvas.text(name, {left, baseline.y}, look);
    if (player.isShooter)
    {
        drawDie(canvas, style, {left + wide + 6.0f, baseline.y - dieSize + 2.0f},
                dieSize, 5);
    }
}

//----------------------------------------------------------------

void
drawPlayer(Canvas& canvas, const TableStyle& style, const ShownPlayer& player,
           const Seat& seat, const Gradient& color)
{
    const float  width = seat.area.size.x - 2.0f * margin;
    const float  x     = seat.area.getCenter().x;
    const float  top   = seat.area.position.y;
    const std::string balance = Gen::MoneyUtils::toString(player.balance);
    const std::string net     = signedMoney(player.net);
    const Gradient& netColor  = player.net > 0 ? style.win
                              : player.net < 0 ? style.lose : style.white;
    const TextLook bold {Face::TextBold, 18.0f, style.white};
    const TextLook plain{Face::Text,     18.0f, style.white};

    canvas.box(seat.area, style.bar, corner);
    canvas.frame(seat.area, color, player.isUser ? 5.0f : 3.0f, corner);
    drawName(canvas, style, player, {x, top + 25.0f}, width, color);

    if (seat.atEnd)
    {
        canvas.row({{balance, style.white}}, {x, top + 48.0f}, bold, width);
        canvas.row({{net, netColor}},        {x, top + 71.0f}, bold, width);
        canvas.row({{std::to_string(player.numBets) + ": " +
                     Gen::MoneyUtils::toString(player.onTable), style.white}},
                   {x, top + 94.0f}, plain, width);
        return;
    }
    canvas.row({{balance + " (", style.white}, {net, netColor}, {")", style.white}},
               {x, top + 49.0f}, bold, width);
    canvas.row({{betsOnTable(player.numBets, player.onTable), style.white}},
               {x, top + 73.0f}, plain, width);
}

} // namespace

//----------------------------------------------------------------

void
Gui::drawSeats(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    for (std::size_t i = 0; i < TableLayout::numSeats; ++i)
    {
        const Seat seat = place(i);
        if (table.seats[i])
        {
            drawPlayer(canvas, style, *table.seats[i], seat, style.seats[i]);
            continue;
        }
        canvas.frame(seat.area, style.openSeat, 2.0f, corner);
        canvas.text("Open", seat.area.getCenter() + sf::Vector2f{0.0f, 7.0f},
                    {Face::Text, 20.0f, style.openSeat});
    }
}

//----------------------------------------------------------------

sf::FloatRect
Gui::seatArea(std::size_t seat)
{
    return place(seat).area;
}

//----------------------------------------------------------------

std::optional<std::size_t>
Gui::seatAt(sf::Vector2f point)
{
    for (std::size_t i = 0; i < TableLayout::numSeats; ++i)
    {
        if (seatArea(i).contains(point)) return i;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

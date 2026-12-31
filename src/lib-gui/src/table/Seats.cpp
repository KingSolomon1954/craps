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
            if (table.focus == i)
            {
                constexpr float more = 7.0f;
                canvas.frame({seat.area.position - sf::Vector2f{more, more},
                              seat.area.size + sf::Vector2f{2.0f * more, 2.0f * more}},
                             style.white, 5.0f, corner + more);
            }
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
//
// Between the panels of the point and the house.
//
sf::FloatRect
Gui::focusButton()
{
    return {{766.0f, 110.0f}, {398.0f, 60.0f}};
}

//----------------------------------------------------------------

void
Gui::drawFocusButton(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                     bool lit)
{
    if (!table.focus || !table.seats[*table.focus]) return;
    const ShownPlayer&  player = *table.seats[*table.focus];
    const sf::FloatRect area   = focusButton();
    const sf::Vector2f  middle = area.getCenter();
    const float         width  = area.size.x - 24.0f;
    canvas.box(area, lit ? style.hot : style.bar, 10.0f);
    canvas.frame(area, style.white, 3.0f, 10.0f);

    const Gradient& color = style.seats[*table.focus];
    const TextLook  bold{Face::TextBold, 20.0f, color};
    const float     words = canvas.textWidth("Showing ’s bets only", bold);
    const std::string whose = player.isUser ? "your"
        : canvas.cutToFit(player.name, bold, width - words) + "’s";
    canvas.row({{"Showing ", style.white}, {whose, color}, {" bets only", style.white}},
               middle + sf::Vector2f{0.0f, -4.0f}, bold, width);
    canvas.text("Click to show all bets", middle + sf::Vector2f{0.0f, 20.0f},
                {Face::Text, 17.0f, style.white});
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

//----------------------------------------------------------------
//
// File: BetTip.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetTip.h>
#include <gui/table/TableLayout.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <string>
#include <vector>

using namespace Gui;

namespace {

constexpr float widest  = 520.0f;  ///< Longer lines are folded
constexpr float margin  = 16.0f;
constexpr float spacing = 27.0f;
constexpr float away    = 26.0f;   ///< From the mouse

struct Line
{
    std::string words;
    TextLook    look;
};

//----------------------------------------------------------------

void
addFolded(std::vector<Line>& lines, const Canvas& canvas,
          const std::string& words, const TextLook& look)
{
    std::string line;
    std::size_t at = 0;
    while (at < words.size())
    {
        const std::size_t space = std::min(words.find(' ', at), words.size());
        const std::string word  = words.substr(at, space - at);
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && canvas.textWidth(longer, look) > widest)
        {
            lines.push_back({line, look});
            line = word;
        }
        else
        {
            line = longer;
        }
        at = space + 1;
    }
    if (!line.empty()) lines.push_back({line, look});
}

//----------------------------------------------------------------

void
drawLines(Canvas& canvas, const TableStyle& style, const std::vector<Line>& lines,
          sf::Vector2f mouse)
{
    sf::Vector2f size{0.0f, 2.0f * margin + spacing * static_cast<float>(lines.size())};
    for (const Line& line : lines)
    {
        size.x = std::max(size.x, canvas.textWidth(line.words, line.look));
    }
    size.x += 2.0f * margin;

    // Beside the mouse, on the side where there is room. Above it on the
    // lower half, to leave the chips in sight.
    sf::Vector2f at = mouse + sf::Vector2f{away, away};
    if (at.x + size.x > TableLayout::screen.x) at.x = mouse.x - away - size.x;
    if (mouse.y > TableLayout::screen.y / 2.0f) at.y = mouse.y - away - size.y;
    at.x = std::max(at.x, 0.0f);
    at.y = std::max(at.y, 0.0f);

    canvas.box(sf::FloatRect{at + sf::Vector2f{5.0f, 6.0f}, size},
               Gradient{sf::Color{0, 0, 0, 110}}, 10.0f);
    canvas.box({at, size}, style.bar, 10.0f);
    canvas.frame({at, size}, style.gold, 2.5f, 10.0f);
    float y = at.y + margin + 19.0f;
    for (const Line& line : lines)
    {
        canvas.text(line.words, {at.x + margin, y}, line.look);
        y += spacing;
    }
}

//----------------------------------------------------------------

TextLook
heading(const Gradient& color)
{
    return {Face::Heading, 24.0f, color, Align::Left};
}

TextLook
plain(const TableStyle& style)
{
    return {Face::Text, 18.0f, style.white, Align::Left};
}

} // namespace

//----------------------------------------------------------------

void
Gui::drawBetTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                const ShownOffer& offer, const BetPlan& plan, sf::Vector2f mouse)
{
    std::vector<Line> lines;
    lines.push_back({offerName(offer), heading(style.gold)});
    if (offer.maximum != 0)  // Not a place where no bet can be made
    {
        addFolded(lines, canvas, offerPays(offer, table), plain(style));
        addFolded(lines, canvas, offerWins(offer), plain(style));
        addFolded(lines, canvas, offerLimits(offer), plain(style));
    }
    if (const auto& user = table.seats[ShownTable::userSeat])
    {
        for (const ShownBet& bet : user->bets)
        {
            if (bet.name != offer.name || bet.number != offer.number) continue;
            lines.push_back({"Your bet " + betWords(bet),
                             {Face::TextBold, 18.0f, style.seats[ShownTable::userSeat],
                              Align::Left}});
        }
    }
    addFolded(lines, canvas, plan.words,
              {Face::TextBold, 18.0f, plan.ok ? style.gold : style.lose,
               Align::Left});
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawChipTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                 const ChipAt& chip, sf::Vector2f mouse)
{
    const TextLook name = heading(style.seats[chip.seat]);
    const ShownOffer place{.name = chip.bet->name, .number = chip.bet->number};
    drawLines(canvas, style,
              {{canvas.cutToFit(table.seats[chip.seat]->name, name, widest), name},
               {offerName(place) + ": " + betWords(*chip.bet), plain(style)}},
              mouse);
}

//----------------------------------------------------------------

void
Gui::drawProgressiveTip(Canvas& canvas, const TableStyle& style,
                        const ShownTable& table, sf::Vector2f mouse)
{
    std::vector<Line> lines;
    lines.push_back({"Progressive Bets", heading(style.gold)});
    addFolded(lines, canvas, "Small bets that pay more as a streak builds",
              plain(style));
    if (const auto& user = table.seats[ShownTable::userSeat];
        user && user->numProgressive != 0)
    {
        lines.push_back({"You have " + betsOnTable(user->numProgressive,
                                                   user->progressive),
                         {Face::TextBold, 18.0f, style.seats[ShownTable::userSeat],
                          Align::Left}});
    }
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

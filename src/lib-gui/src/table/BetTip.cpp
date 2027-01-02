//----------------------------------------------------------------
//
// File: BetTip.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetTip.h>
#include <gui/table/RollHistory.h>
#include <gui/table/TableLayout.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace Gui;

namespace {

constexpr float widest  = 480.0f;  ///< Longer lines are folded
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
    const auto width = [&](const std::string& word)
    {
        return canvas.textWidth(word, look);
    };
    std::istringstream parts(words);
    for (std::string part; std::getline(parts, part); )
    {
        for (const std::string& line : foldEvenly(part, widest, width))
        {
            lines.push_back({line, look});
        }
    }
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

    // First what a click does, so that nobody has to read the rest to find it
    const bool fine = plan.click == BetPlan::Click::Bets ||
                      plan.click == BetPlan::Click::NeedsChips;
    addFolded(lines, canvas, plan.words,
              {Face::TextBold, 18.0f, fine ? style.gold : style.lose,
               Align::Left});
    if (const ShownLadder* ladder = findLadder(table, offer.place()))
    {
        for (const std::string& words : ladderWords(*ladder, 0))
        {
            addFolded(lines, canvas, words, plain(style));
        }
        lines.push_back({offerLimits(offer), plain(style)});
        if (offer.betId != 0)
        {
            lines.push_back({"Your bet " + Gen::MoneyUtils::toString(offer.betNow),
                             {Face::TextBold, 18.0f, style.seats[ShownTable::userSeat],
                              Align::Left}});
        }
        drawLines(canvas, style, lines, mouse);
        return;
    }
    if (offer.maximum != 0)  // Not a place where no bet can be made
    {
        addFolded(lines, canvas, offerPays(offer, table), plain(style));
        addFolded(lines, canvas, offerWins(offer), plain(style));
        lines.push_back({offerLimits(offer), plain(style)});
    }
    if (const auto& user = table.seats[ShownTable::userSeat])
    {
        for (const ShownBet& bet : user->bets)
        {
            if (bet.name != offer.name || bet.number != offer.number) continue;
            lines.push_back({"Your bet " + betWords(bet),
                             {Face::TextBold, 18.0f, style.seats[ShownTable::userSeat],
                              Align::Left}});
            addFolded(lines, canvas, workingWords(bet), plain(style));
        }
    }
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawChipTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                 const ChipAt& chip, sf::Vector2f mouse)
{
    const TextLook name = heading(style.seats[chip.seat]);
    const ShownOffer place{.name = chip.bet->name, .number = chip.bet->number};
    std::vector<Line> lines
    {
        {canvas.cutToFit(table.seats[chip.seat]->name, name, widest), name},
        {offerName(place) + ": " + betWords(*chip.bet), plain(style)}
    };
    addFolded(lines, canvas, workingWords(*chip.bet), plain(style));
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawPlayerTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                   std::size_t seat, sf::Vector2f mouse)
{
    if (!table.seats[seat])
    {
        drawWordsTip(canvas, style, {"Open Seat", "Right click for a buddy to join"}, mouse);
        return;
    }
    const ShownPlayer& player = *table.seats[seat];
    const auto colored = [&](int amount)
    {
        TextLook look = plain(style);
        look.color = amount > 0 ? style.win : amount < 0 ? style.lose : style.white;
        return look;
    };
    const TextLook name = heading(style.seats[seat]);
    drawLines(canvas, style,
              {{canvas.cutToFit(player.name, name, widest) +
                    (player.isShooter ? " (shooter)" : ""), name},
               {"Right click for the menu", plain(style)},
               {"Balance: " + Gen::MoneyUtils::toString(player.balance), plain(style)},
               {"Net: " + signedMoney(player.net), colored(player.net)},
               {"On table: " + betsOnTable(player.numBets, player.onTable), plain(style)},
               {"Bets: " + winsAndLosses(player), plain(style)},
               {"Num bets: " + betCounts(player), plain(style)},
               {"Last roll: " + lastRoll(player), colored(lastRollNet(player))}},
              mouse);
}

//----------------------------------------------------------------

void
Gui::drawRollTip(Canvas& canvas, const TableStyle& style, sf::Vector2f mouse)
{
    using What = ShownRoll::What;
    const auto colored = [&](What what)
    {
        return TextLook{what == What::Plain ? Face::Text : Face::TextBold, 18.0f,
                        rollColor(style, what), Align::Left};
    };
    drawLines(canvas, style,
              {{"Roll History", heading(style.gold)},
               {"Right click for the menu", plain(style)},
               {"Newest roll first", plain(style)},
               {"Purple: point established", colored(What::Point)},
               {"Gold: point made", colored(What::Winner)},
               {"Red: seven out", colored(What::SevenOut)},
               {"White: any other roll", colored(What::Plain)}},
              mouse);
}

//----------------------------------------------------------------

void
Gui::drawHandTip(Canvas& canvas, const TableStyle& style, const HandPart& part,
                 sf::Vector2f mouse)
{
    std::string rolls;
    for (const ShownRoll& roll : part.rolls)
    {
        if (!rolls.empty()) rolls += "  ";
        rolls += rollWords(roll, Ctrl::RollHistoryFormat::DiceComma);
    }
    std::vector<Line> lines{{handPartName(part.kind), heading(style.gold)}};
    addFolded(lines, canvas, rolls, plain(style));
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawWordsTip(Canvas& canvas, const TableStyle& style,
                  const std::vector<std::string>& words, sf::Vector2f mouse)
{
    std::vector<Line> lines;
    for (const std::string& line : words)
    {
        lines.push_back({line, lines.empty() ? heading(style.gold) : plain(style)});
    }
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawMarkerTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                   std::size_t seat, const ShownProgressive& bet, sf::Vector2f mouse)
{
    const TextLook name = heading(style.seats[seat]);
    std::vector<Line> lines
    {
        {canvas.cutToFit(table.seats[seat]->name, name, widest), name}
    };
    for (const std::string& words : progressiveWords(bet))
    {
        addFolded(lines, canvas, words, plain(style));
    }
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawLadderTip(Canvas& canvas, const TableStyle& style, const ShownLadder& ladder,
                   unsigned count, sf::Vector2f mouse)
{
    std::vector<Line> lines
    {
        {progressiveName(ladder.kind, ladder.number), heading(style.gold)}
    };
    for (const std::string& words : ladderWords(ladder, count))
    {
        addFolded(lines, canvas, words, plain(style));
    }
    drawLines(canvas, style, lines, mouse);
}

//----------------------------------------------------------------

void
Gui::drawProgressiveTip(Canvas& canvas, const TableStyle& style,
                        const ShownTable& table, bool isOpen, sf::Vector2f mouse)
{
    std::vector<Line> lines;
    lines.push_back({"Progressive Bets", heading(style.gold)});
    lines.push_back({isOpen ? "Click, or keys v p, to close" : "Click, or keys v p, to open",
                     {Face::TextBold, 18.0f, style.gold, Align::Left}});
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

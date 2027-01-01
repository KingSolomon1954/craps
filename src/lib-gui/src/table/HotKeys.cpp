//----------------------------------------------------------------
//
// File: HotKeys.cpp
//
//----------------------------------------------------------------

#include <gui/table/HotKeys.h>
#include <string>
#include <vector>

using namespace Gui;

namespace {

/// A heading when it has no key
struct Line { std::string key; std::string words; };

const std::vector<Line>&
playing()
{
    static const std::vector<Line> lines
    {
        { "",  "Play" },
        { "r", "Roll the dice" },
        { "",  "Bet" },
        { "p", "Pass Line" },
        { "c", "Come" },
        { "d", "Don't Pass" },
        { "k", "Don't Come" },
        { "q", "A QuickBet, from a list" }
    };
    return lines;
}

//----------------------------------------------------------------

const std::vector<Line>&
looking()
{
    static const std::vector<Line> lines
    {
        { "",    "Menus" },
        { "g",   "Game" },
        { "b",   "Betting" },
        { "v",   "View" },
        { "s",   "Stats" },
        { "h",   "Help" },
        { "",    "Windows" },
        { "Esc", "Close the one in front" },
        { "t",   "Progressive Bets: payouts" },
        { "a o", "Dice Stats: all time, point on" }
    };
    return lines;
}

//----------------------------------------------------------------

void
drawLines(Canvas& canvas, const TableStyle& style, const std::vector<Line>& lines, float x)
{
    float y = 72.0f;
    for (const Line& line : lines)
    {
        if (line.key.empty())
        {
            canvas.text(line.words, {x, y}, {Face::Heading, 21.0f, style.gold, Align::Left});
        }
        else
        {
            canvas.text(line.key, {x + 24.0f, y},
                        {Face::TextBold, 19.0f, style.gold, Align::Center});
            canvas.text(line.words, {x + 58.0f, y},
                        {Face::Text, 19.0f, style.white, Align::Left});
        }
        y += 27.0f;
    }
}

} // namespace

//----------------------------------------------------------------

void
HotKeys::draw(Canvas& canvas, const TableStyle& style)
{
    drawLines(canvas, style, playing(), 24.0f);
    drawLines(canvas, style, looking(), 370.0f);
    canvas.text("A bet key does the same as a click there: it bets your chips, or else the last fill.",
                {24.0f, 352.0f}, {Face::Text, 18.0f, style.white, Align::Left});
}

//----------------------------------------------------------------

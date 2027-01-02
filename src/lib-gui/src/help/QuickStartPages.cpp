//----------------------------------------------------------------
//
// File: QuickStartPages.cpp
//
//----------------------------------------------------------------

#include <gui/help/HelpPages.h>
#include <gui/draw/Chip.h>
#include <gui/draw/Die.h>
#include <gui/stats/StatsParts.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <format>

using namespace Gui;
using StatsParts::drawCard;

namespace {

constexpr float gap = 24.0f;

//----------------------------------------------------------------

/// In the middle of the area, one under the other
void
drawOutcome(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
            const Gradient& edge, const std::string& title, const std::string& words)
{
    canvas.box(area, style.bar, 15.0f);
    canvas.frame(area, edge, 3.0f, 15.0f);
    const sf::Vector2f middle = area.getCenter();
    canvas.text(title, middle + sf::Vector2f{0.0f, -9.0f}, {Face::TextBold, 27.0f, style.white});
    canvas.text(words, middle + sf::Vector2f{0.0f, 28.0f}, {Face::Text, 21.0f, style.white});
}

//----------------------------------------------------------------

void
drawArrow(Canvas& canvas, sf::Vector2f from, sf::Vector2f to)
{
    constexpr sf::Color color{165, 179, 222};
    const sf::Vector2f  along = (to - from).normalized();
    const sf::Vector2f  side  = along.perpendicular();
    canvas.line({from, to}, 4.0f, color);
    canvas.line({to - along * 18.0f + side * 10.0f, to, to - along * 18.0f - side * 10.0f},
                4.0f, color);
}

//----------------------------------------------------------------

void
drawNote(Canvas& canvas, const TableStyle& style, const std::string& words)
{
    canvas.text(words, {HelpPages::body.position.x + 4.0f, 1060.0f},
                {Face::Text, 19.0f, style.off, Align::Left});
}

//----------------------------------------------------------------

/// Three in a row, and so many rows
sf::FloatRect
cell(std::size_t which, std::size_t rows)
{
    const float high = static_cast<float>(rows);
    const auto& body = HelpPages::body;
    const sf::Vector2f size{(body.size.x - 2.0f * gap) / 3.0f, (body.size.y - (high - 1.0f) * gap) / high};
    return {body.position + sf::Vector2f{(size.x + gap) * static_cast<float>(which % 3),
                                         (size.y + gap) * static_cast<float>(which / 3)},
            size};
}

//----------------------------------------------------------------

/// The Pass Line of the table, with what is bet on it
void
drawPassLine(Canvas& canvas, const TableStyle& style, sf::Vector2f middle,
             const std::vector<unsigned>& chips)
{
    const sf::FloatRect line{middle - sf::Vector2f{210.0f, 50.0f}, {420.0f, 100.0f}};
    canvas.box(line, style.bar, 6.0f);
    canvas.frame(line, style.gold, 3.0f, 6.0f);
    canvas.text("PASS LINE", {line.position.x + 28.0f, middle.y + 13.0f},
                {Face::Heading, 36.0f, style.gold, Align::Left});
    float x = line.position.x + line.size.x - 44.0f -
              62.0f * static_cast<float>(chips.size() - 1);
    for (unsigned amount : chips)
    {
        drawChip(canvas, style, {x, middle.y}, 54.0f, amount, style.seats[ShownTable::userSeat]);
        x += 62.0f;
    }
}

} // namespace

//----------------------------------------------------------------

std::vector<HelpPages::Share>
HelpPages::houseShares(const ShownTable& table)
{
    struct Row { const char* words; BetName name; unsigned number; };
    static constexpr std::array<Row, 7> rows
    {{
        { "Don't Pass",       BetName::DontPass, 0 },
        { "Pass Line, Come",  BetName::PassLine, 0 },
        { "Place 6 or 8",     BetName::Place,    6 },
        { "Field",            BetName::Field,    0 },
        { "Place 4 or 10",    BetName::Place,    4 },
        { "Hard 6 or 8",      BetName::Hardway,  6 },
        { "Any Seven",        BetName::AnySeven, 0 }
    }};
    std::vector<Share> shares{{"Odds", 0.0}};
    for (const Row& row : rows)
    {
        const auto it = std::ranges::find_if(table.offers, [&](const ShownOffer& offer)
        {
            return offer.name == row.name && offer.number == row.number;
        });
        if (it != table.offers.end()) shares.push_back({row.words, it->stats.houseEdge * 100.0});
    }
    return shares;
}

//----------------------------------------------------------------

void
HelpPages::drawRound(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    const float left = body.position.x;
    drawCard(canvas, style, {body.position, {body.size.x, 560.0f}}, "How a Round Goes",
             "craps is about repeating a number before a 7");

    const sf::FloatRect first{{left + 33.0f, 226.0f}, {270.0f, 172.0f}};
    canvas.box(first, style.bar, 15.0f);
    canvas.frame(first, style.gold, 3.0f, 15.0f);
    canvas.text("Come Out Roll", {first.getCenter().x, 272.0f}, {Face::TextBold, 26.0f, style.white});
    canvas.text("the first roll", {first.getCenter().x, 306.0f}, {Face::Text, 20.0f, style.off});
    drawDie(canvas, style, {first.getCenter().x - 54.0f, 326.0f}, 48.0f, 3);
    drawDie(canvas, style, {first.getCenter().x + 6.0f, 326.0f}, 48.0f, 5);

    const float second = left + 435.0f;
    drawOutcome(canvas, style, {{second, 98.0f}, {350.0f, 116.0f}}, style.win,
                "7 or 11", "Pass Line wins");
    drawOutcome(canvas, style, {{second, 254.0f}, {350.0f, 116.0f}}, style.gold,
                "4, 5, 6, 8, 9 or 10", "this is now the point");
    drawOutcome(canvas, style, {{second, 410.0f}, {350.0f, 116.0f}}, style.lose,
                "2, 3 or 12", "Pass Line loses");
    for (float y : {156.0f, 312.0f, 468.0f})
    {
        drawArrow(canvas, {left + 310.0f, 312.0f + (y - 312.0f) * 0.25f}, {second - 12.0f, y});
    }

    const float third = left + 1010.0f;
    drawOutcome(canvas, style, {{third, 160.0f}, {480.0f, 116.0f}}, style.win,
                "The Point Again", "Pass Line wins");
    drawOutcome(canvas, style, {{third, 348.0f}, {480.0f, 116.0f}}, style.lose,
                "A 7 First: Seven Out", "Pass Line loses, and the next one shoots");
    drawArrow(canvas, {second + 358.0f, 298.0f}, {third - 12.0f, 218.0f});
    drawArrow(canvas, {second + 358.0f, 326.0f}, {third - 12.0f, 406.0f});
    canvas.text("keep rolling", {third - 76.0f, 319.0f}, {Face::Text, 19.0f, style.off});
    canvas.text("Don't Pass is the opposite, but a 12 on the come out is a tie.",
                {body.position.x + body.size.x - 33.0f, 536.0f},
                {Face::Text, 19.0f, style.off, Align::Right});

    const sf::FloatRect house{{left, 614.0f}, {body.size.x, 412.0f}};
    drawCard(canvas, style, house, "What the House Keeps",
             "at this table, of every $100 bet, on average; shorter is better for you");
    const std::vector<Share> shares = houseShares(table);
    double most = 1.0;
    for (const Share& share : shares) most = std::max(most, share.dollars);
    float y = 694.0f;
    for (const Share& share : shares)
    {
        const float long_ = std::max(3.0f, static_cast<float>(share.dollars / most) * 1000.0f);
        const float x     = left + 270.0f;
        canvas.text(share.bet, {left + 33.0f, y + 8.0f},
                    {Face::Text, 22.0f, style.white, Align::Left});
        canvas.box({{x, y - 10.0f}, {long_, 20.0f}},
                   share.dollars < 2.0 ? style.win : share.dollars < 5.0 ? style.gold : style.lose,
                   std::min(4.0f, long_ / 2.0f));
        canvas.text(share.dollars == 0.0 ? "nothing, they pay the true odds"
                                         : std::format("${:.2f}", share.dollars),
                    {x + long_ + 16.0f, y + 8.0f}, {Face::Text, 21.0f, style.white, Align::Left});
        y += 41.0f;
    }
    drawNote(canvas, style, "Point at a bet on the table to see its house edge and what it pays.");
}

//----------------------------------------------------------------

const std::vector<HelpPages::Rule>&
HelpPages::rules()
{
    static const std::vector<Rule> all
    {
        { "Pass Line",
          "Bet before the come out roll. Win on 7 or 11, lose on 2, 3 or 12. Any other number "
          "is the point, and waits for the point to repeat (win) or a 7 (lose)." },
        { "Don't Pass",
          "Nearly the opposite. Win on 2 or 3, lose on 7 or 11, and a 12 is a tie. After that "
          "a 7 wins and the point loses." },
        { "Come Bets",
          "Win on 7 or 11, lose on 2, 3 or 12. Any other number moves the bet to the point box, "
          "where it waits for the number to repeat (win) or a 7 (lose)." },
        { "Don't Come",
          "Win on 2 or 3, lose on 7 or 11, and a 12 is a tie. Any other number moves the bet "
          "to the point box, where it waits for a 7 (win) or the number (lose)." },
        { "Odds",
          "Extra money on one of the four bets above, once it has its number. It wins and "
          "loses with that bet. The house has no edge on it." },
        { "Field",
          "One roll. Win on 2, 3, 4, 9, 10, 11 or 12, and lose on 5, 6, 7 or 8. "
          "2 and 12 pay more." },
        { "Place Bets",
          "Pick 4, 5, 6, 8, 9 or 10. Win each time it comes, and lose on a 7. "
          "Off on the come out roll, unless you turn it on." },
        { "Hardways",
          "Bet on 4, 6, 8 or 10 as a pair, such as 3 and 3. Win when the pair comes. "
          "Lose on a 7, or when the number comes any other way." },
        { "Proposition Bets",
          "The bets for one roll in the middle of the table, such as Any Seven, Any Craps, Horn "
          "and World. They pay a lot, and cost the most over time." },
        { "Progressive Bets",
          "A small bet on a streak, such as points made in a row. The longer the streak, the "
          "more it pays. Lose when it ends too soon." }
    };
    return all;
}

//----------------------------------------------------------------
//
// Down the left side first.
//
void
HelpPages::drawRules(Canvas& canvas, const TableStyle& style)
{
    const std::size_t  rows = (rules().size() + 1) / 2;
    const sf::Vector2f size{(body.size.x - gap) / 2.0f,
                            (body.size.y + 16.0f) / static_cast<float>(rows) - 16.0f};
    for (std::size_t i = 0; i < rules().size(); ++i)
    {
        const sf::FloatRect area
        {
            body.position + sf::Vector2f{(size.x + gap) * static_cast<float>(i / rows),
                                         (size.y + 16.0f) * static_cast<float>(i % rows)},
            size
        };
        drawCard(canvas, style, area, rules()[i].bet, "");
        canvas.paragraph(rules()[i].words, area.position + sf::Vector2f{27.0f, 80.0f},
                         {Face::Text, 22.0f, style.white, Align::Left}, size.x - 54.0f, 34.0f);
    }
    drawNote(canvas, style, "Win and lose are for your bet. Point at a bet on the table to see "
                            "what it pays.");
}

//----------------------------------------------------------------

void
HelpPages::drawFirstBet(Canvas& canvas, const TableStyle& style)
{
    struct Step { const char* title; const char* words; };
    static constexpr std::array<Step, 6> steps
    {{
        { "Click a Chip", "Each click adds to the amount, so $5 twice is $10. Clear starts over." },
        { "Click Pass Line", "Where you can bet now, the table turns purple under the mouse." },
        { "Click ROLL DICE", "Or press r. Your bet stays until it wins or loses." },
        { "Add Odds", "Once there is a point, click a chip and then Pass Line again. "
                      "Odds have no house edge." },
        { "Watch Your Seat", "It shows your money, what you have won or lost, and your bets." },
        { "Changed Your Mind?", "Undo takes back your last bet, until the dice are rolled." }
    }};
    for (std::size_t i = 0; i < steps.size(); ++i)
    {
        const sf::FloatRect area   = cell(i, 2);
        const sf::Vector2f  corner = area.position;
        canvas.box(area, style.countBox, 15.0f);
        canvas.frame(area, style.gridLine, 2.0f, 15.0f);
        canvas.disc(corner + sf::Vector2f{54.0f, 54.0f}, 26.0f, style.gold);
        canvas.text(std::to_string(i + 1), corner + sf::Vector2f{54.0f, 64.0f},
                    {Face::TextBold, 28.0f, Gradient{style.background}});
        canvas.text(steps[i].title, corner + sf::Vector2f{98.0f, 64.0f},
                    {Face::TextBold, 27.0f, style.gold, Align::Left});
        canvas.paragraph(steps[i].words, corner + sf::Vector2f{30.0f, 374.0f},
                         {Face::Text, 22.0f, style.white, Align::Left}, area.size.x - 60.0f,
                         34.0f);
        const sf::Vector2f middle = corner + sf::Vector2f{area.size.x / 2.0f, 220.0f};
        switch (i)
        {
            case 0:
                for (std::size_t chip = 0; chip < style.chips.size(); ++chip)
                {
                    drawBankChip(canvas, style,
                                 middle + sf::Vector2f{104.0f * (static_cast<float>(chip) - 1.5f),
                                                       0.0f}, 88.0f, chip, chip == 1);
                }
                break;
            case 1:
                drawPassLine(canvas, style, middle, {10});
                break;
            case 2:
            {
                const sf::FloatRect button{middle - sf::Vector2f{150.0f, 20.0f}, {300.0f, 82.0f}};
                drawDie(canvas, style, middle + sf::Vector2f{-56.0f, -84.0f}, 50.0f, 2);
                drawDie(canvas, style, middle + sf::Vector2f{6.0f, -84.0f}, 50.0f, 6);
                canvas.box(button, style.roll, 16.0f);
                canvas.frame(button, style.gold, 5.0f, 16.0f);
                canvas.text("ROLL DICE", button.getCenter() + sf::Vector2f{0.0f, 13.0f},
                            {Face::Heading, 36.0f, style.gold});
                break;
            }
            case 3:
                canvas.disc(middle + sf::Vector2f{0.0f, -94.0f}, 32.0f, style.white);
                canvas.text("ON", middle + sf::Vector2f{0.0f, -86.0f},
                            {Face::TextBold, 22.0f, Gradient{sf::Color{17, 17, 17}}});
                drawPassLine(canvas, style, middle + sf::Vector2f{0.0f, 6.0f}, {10, 25});
                break;
            case 4:
            {
                const sf::FloatRect seat{middle - sf::Vector2f{140.0f, 66.0f}, {280.0f, 132.0f}};
                const Gradient&     mine = style.seats[ShownTable::userSeat];
                canvas.box(seat, style.bar, 10.0f);
                canvas.frame(seat, mine, 3.0f, 10.0f);
                canvas.text("You", middle + sf::Vector2f{0.0f, -26.0f}, {Face::TextBold, 24.0f, mine});
                canvas.text("$1,010 (+$10)", middle + sf::Vector2f{0.0f, 12.0f},
                            {Face::Text, 23.0f, style.white});
                canvas.text("1 bet, $10", middle + sf::Vector2f{0.0f, 46.0f},
                            {Face::Text, 21.0f, style.white});
                break;
            }
            default:
                StatsParts::drawButton(canvas, style,
                                       {middle - sf::Vector2f{90.0f, 34.0f}, {180.0f, 68.0f}},
                                       "Undo", false, false);
                break;
        }
    }
    drawNote(canvas, style, "Leave this window open beside the table and follow the steps.");
}

//----------------------------------------------------------------

void
HelpPages::drawWorthKnowing(Canvas& canvas, const TableStyle& style)
{
    struct Part { const char* title; const char* words; };
    static constexpr std::array<Part, 9> parts
    {{
        { "Right Click",
          "Right click a bet for all you can do with it: type an amount, take it down, turn it "
          "on or off, or see how you have done on it. Your seat and the roll history at the "
          "top have a menu too." },
        { "The Last Bet Again",
          "Click a place without picking a chip, and it gets what you bet there last. With a "
          "few clicks or keys the next round is ready. Hot Keys in the Game menu lists the "
          "keys." },
        { "QuickBets",
          "A QuickBet is a set of bets with a name. Right click a bet to save it in one. "
          "Press q and choose it to make all its bets at once." },
        { "AutoOdds",
          "Odds are the best bet on the table, and easy to forget. AutoOdds in the Betting "
          "menu puts them on for you as soon as a bet has its number." },
        { "Progressive Bets",
          "Bets on streaks, made for this game. They have a window of their own in "
          "the View menu, where you bet them and watch them grow." },
        { "Buddies",
          "Buddies are players who bet by themselves. Choose Buddies in the Game menu to seat "
          "them. When one has the dice, you roll. Or turn on Buddy Rolls there: then ROLL DICE "
          "counts down, and they roll." },
        { "More Than One You",
          "Choose Players in the Game menu to create more players and to switch between them. "
          "Each has their own bank, statistics, QuickBets and AutoOdds." },
        { "Sessions",
          "A session lasts until you quit or switch players. Bets still on the table come back "
          "to you, and the next session goes on with the money you have. What you did is added "
          "to All Time in the statistics." },
        { "Statistics",
          "The Stats menu shows what your bets, the dice and the shooters did, in this session "
          "and since you first played, next to what fair dice would do." }
    }};
    for (std::size_t i = 0; i < parts.size(); ++i)
    {
        const sf::FloatRect area = cell(i, 3);
        drawCard(canvas, style, area, parts[i].title, "");
        canvas.paragraph(parts[i].words, area.position + sf::Vector2f{27.0f, 92.0f},
                         {Face::Text, 23.0f, style.white, Align::Left}, area.size.x - 54.0f,
                         37.0f);
    }
}

//----------------------------------------------------------------

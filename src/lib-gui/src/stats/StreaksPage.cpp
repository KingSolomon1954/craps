//----------------------------------------------------------------
//
// File: StreaksPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/StreaksPage.h>
#include <gui/stats/StatsParts.h>
#include <algorithm>
#include <array>
#include <format>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr sf::FloatRect shooterCard{body.position, {560.0f, 590.0f}};
constexpr sf::FloatRect betCard{{918.0f, body.position.y}, {972.0f, 590.0f}};
constexpr sf::FloatRect numberCard{{body.position.x, 698.0f}, {body.size.x, 330.0f}};
constexpr float shooterTop  = 156.0f;
constexpr float shooterHigh = 172.0f;
constexpr float betTop      = 192.0f;
constexpr float betHigh     = 58.0f;
constexpr float barLeft     = 1160.0f;
constexpr float barLong     = 380.0f;
constexpr float longestX    = 1650.0f;     ///< The right edge, as of the next two
constexpr float nowX        = 1742.0f;
constexpr float usualX      = 1862.0f;
constexpr float numberTop   = 790.0f;
constexpr float numberBase  = 962.0f;

struct ShooterRow { Streak ShownDice::* streak; const char* words; const char* one; };
constexpr std::array<ShooterRow, 3> shooterRows
{{
    { &ShownDice::handRolls,  "rolls by one shooter",       "roll" },
    { &ShownDice::pointRolls, "rolls with the same point",  "roll" },
    { &ShownDice::handPoints, "points made by one shooter", "point" }
}};

//----------------------------------------------------------------

std::string
nameOf(const ShownDice::BetStreak& bet)
{
    return betName({.name = bet.name, .number = bet.number}) + (bet.won ? " won" : " lost");
}

//----------------------------------------------------------------

double
mostOf(const Streak& streak)
{
    return std::max({1.0, static_cast<double>(streak.longest), streak.usual});
}

//----------------------------------------------------------------

/// Pale for the longest and bright for now, with the gold mark at what is usual
void
drawBar(Canvas& canvas, const TableStyle& style, const Streak& streak,
        const sf::FloatRect& track, double most)
{
    const auto wide = [&](double length)
    {
        return track.size.x * static_cast<float>(length / most);
    };
    canvas.box(track, Gradient{trackColor}, 5.0f);
    if (streak.longest > 0)
    {
        canvas.box({track.position, {wide(streak.longest), track.size.y}},
                   Gradient{longestColor}, 5.0f);
    }
    if (streak.now.value_or(0) > 0)
    {
        canvas.box({track.position, {wide(*streak.now), track.size.y}}, style.pointOn, 5.0f);
    }
    if (streak.usual > 0.0)
    {
        canvas.box({{track.position.x + wide(streak.usual) - 2.0f, track.position.y - 7.0f},
                    {4.0f, track.size.y + 14.0f}}, style.gold);
    }
}

//----------------------------------------------------------------
//
// Each has a scale of its own, because rolls and points do not compare.
//
void
drawShooter(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    for (std::size_t row = 0; row < shooterRows.size(); ++row)
    {
        const Streak&       streak = dice.*shooterRows[row].streak;
        const sf::FloatRect area   = StreaksPage::shooterArea(row);
        const sf::Vector2f  at     = area.position;
        const TextLook      big{Face::TextBold, 46.0f, style.white, Align::Left};
        const std::string   number = std::to_string(streak.longest);
        canvas.text(number, at + sf::Vector2f{0.0f, 54.0f}, big);
        canvas.text(shooterRows[row].words,
                    at + sf::Vector2f{canvas.textWidth(number, big) + 16.0f, 52.0f},
                    {Face::Text, 23.0f, style.white, Align::Left});
        drawBar(canvas, style, streak, {at + sf::Vector2f{0.0f, 78.0f}, {area.size.x, 22.0f}},
                mostOf(streak));
        if (streak.now)
        {
            canvas.text("now " + std::to_string(*streak.now), at + sf::Vector2f{0.0f, 132.0f},
                        {Face::Text, 20.0f, style.white, Align::Left});
        }
        canvas.text(std::format("{:.0f} for fair dice", streak.usual),
                    at + sf::Vector2f{area.size.x, 132.0f},
                    {Face::Text, 20.0f, style.off, Align::Right});
    }
}

//----------------------------------------------------------------

void
drawBets(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    const auto head = [&](const std::string& words, float x)
    {
        canvas.text(words, {x, betTop - 10.0f}, {Face::Text, 19.0f, style.off, Align::Right});
    };
    head("Longest", longestX);
    head("Now", nowX);
    head("Fair dice", usualX);

    double most = 1.0;
    for (const auto& bet : dice.bets) most = std::max(most, mostOf(bet.streak));
    for (std::size_t row = 0; row < dice.bets.size(); ++row)
    {
        const ShownDice::BetStreak& bet    = dice.bets[row];
        const float                 middle = StreaksPage::betArea(row).getCenter().y;
        const TextLook              look{Face::Text, 22.0f, style.white, Align::Right};
        canvas.text(nameOf(bet), {betCard.position.x + 28.0f, middle + 8.0f},
                    {Face::Text, 23.0f, style.white, Align::Left});
        drawBar(canvas, style, bet.streak, {{barLeft, middle - 11.0f}, {barLong, 22.0f}}, most);
        canvas.text(std::to_string(bet.streak.longest), {longestX, middle + 8.0f},
                    {Face::TextBold, 23.0f, style.white, Align::Right});
        canvas.text(bet.streak.now ? std::to_string(*bet.streak.now) : "–",
                    {nowX, middle + 8.0f}, look);
        canvas.text(std::format("{:.0f}", bet.streak.usual), {usualX, middle + 8.0f},
                    {Face::Text, 22.0f, style.off, Align::Right});
    }
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
StreaksPage::shooterArea(std::size_t row)
{
    return {{shooterCard.position.x + 28.0f, shooterTop + shooterHigh * static_cast<float>(row)},
            {shooterCard.size.x - 56.0f, 146.0f}};
}

//----------------------------------------------------------------

sf::FloatRect
StreaksPage::betArea(std::size_t row)
{
    return {{betCard.position.x + 12.0f, betTop + betHigh * static_cast<float>(row)},
            {betCard.size.x - 24.0f, betHigh}};
}

//----------------------------------------------------------------

sf::FloatRect
StreaksPage::numberArea(unsigned total)
{
    return columnArea(total, numberTop - 30.0f, numberBase + 60.0f);
}

//----------------------------------------------------------------

std::vector<std::string>
StreaksPage::tipAt(const ShownDice& dice, sf::Vector2f point)
{
    for (std::size_t row = 0; row < shooterRows.size(); ++row)
    {
        if (!shooterArea(row).contains(point)) continue;
        std::string title = shooterRows[row].words;
        title.front() = title.front() == 'r' ? 'R' : 'P';
        return streakWords(title, dice.*shooterRows[row].streak, shooterRows[row].one);
    }
    for (std::size_t row = 0; row < dice.bets.size(); ++row)
    {
        if (betArea(row).contains(point))
        {
            return streakWords(nameOf(dice.bets[row]) + " in a row", dice.bets[row].streak,
                               "time");
        }
    }
    for (unsigned total = 2; total <= 12; ++total)
    {
        if (numberArea(total).contains(point))
        {
            return streakWords(std::to_string(total) + " in a row", dice.inRow[total], "time");
        }
    }
    return {};
}

//----------------------------------------------------------------

void
StreaksPage::draw(Canvas& canvas, const TableStyle& style, const ShownDice& dice,
                  std::optional<sf::Vector2f> mouse)
{
    drawCard(canvas, style, shooterCard, "One Shooter", "the most so far");
    drawShooter(canvas, style, dice);

    drawCard(canvas, style, betCard, "Won or Lost in a Row", "had the bet been made every time");
    for (std::size_t row = 0; row < dice.bets.size(); ++row)
    {
        if (mouse && betArea(row).contains(*mouse)) canvas.box(betArea(row), style.emptyBar, 6.0f);
    }
    drawBets(canvas, style, dice);

    drawCard(canvas, style, numberCard, "The Same Number in a Row", "how many times at most");
    drawStreaks(canvas, style, dice.inRow, numberTop, numberBase, "", true);
}

//----------------------------------------------------------------

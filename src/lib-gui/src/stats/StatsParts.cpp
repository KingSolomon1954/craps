//----------------------------------------------------------------
//
// File: StatsParts.cpp
//
//----------------------------------------------------------------

#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <cmath>
#include <format>

using namespace Gui;

//----------------------------------------------------------------

void
StatsParts::drawCard(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
                     const std::string& title, const std::string& about)
{
    canvas.box(area, style.countBox, 14.0f);
    canvas.frame(area, style.gridLine, 2.0f, 14.0f);
    const TextLook     look{Face::TextBold, 25.0f, style.gold, Align::Left};
    const sf::Vector2f at = area.position + sf::Vector2f{28.0f, 42.0f};
    canvas.text(title, at, look);
    canvas.text(about, at + sf::Vector2f{canvas.textWidth(title, look) + 22.0f, 0.0f},
                {Face::Text, 19.0f, style.off, Align::Left});
}

//----------------------------------------------------------------

void
StatsParts::drawButton(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
           const std::string& words, bool on, bool lit)
{
    canvas.box(area, on || lit ? style.hot : style.countBox, 9.0f);
    canvas.frame(area, on ? style.gold : style.gridLine, 2.0f, 9.0f);
    canvas.text(words, area.getCenter() + sf::Vector2f{0.0f, 7.5f},
                {on ? Face::TextBold : Face::Text, 22.0f, style.white});
}

//----------------------------------------------------------------

void
StatsParts::drawNothing(Canvas& canvas, const TableStyle& style, const std::string& words)
{
    canvas.row({{words, style.white}}, body.getCenter(),
               {Face::Text, 24.0f, style.white, Align::Center}, body.size.x - 80.0f);
}

//----------------------------------------------------------------

const Gradient&
StatsParts::toneOf(const TableStyle& style, int net)
{
    return net > 0 ? style.win : net < 0 ? style.lose : style.white;
}

//----------------------------------------------------------------

std::string
StatsParts::betName(const BetResult& result)
{
    if (result.name == BetName::Invalid) return "Progressive";
    std::string name = result.name == BetName::Hardway && result.number == 0
        ? "Hardways" : offerName({.name = result.name});
    if (result.number != 0) name += " " + std::to_string(result.number);
    return name;
}

//----------------------------------------------------------------

std::string
StatsParts::dollars(double amount)
{
    if (std::abs(amount) < 0.005) return "$0.00";
    return std::format("{}${:.2f}", amount < 0 ? "-" : "+", std::abs(amount));
}

//----------------------------------------------------------------

std::vector<std::string>
StatsParts::resultWords(const BetResult& result)
{
    const unsigned all = result.decided();
    std::vector<std::string> lines
    {
        betName(result),
        std::format("{} won, {} lost: {}", result.won, result.lost, percent(result.won, all))
    };
    if (result.expectedWon && all > 0)
    {
        lines.push_back(std::format("Expected {:.1f} won: {}", *result.expectedWon,
                                    percent(*result.expectedWon / all)));
    }
    lines.push_back("Bet " + Gen::MoneyUtils::toString(result.bet) +
                    (result.odds ? ", " + Gen::MoneyUtils::toString(result.odds) +
                                   " of it odds" : ""));
    lines.push_back("Net " + signedMoney(result.net) +
                    (result.odds ? ", " + signedMoney(result.oddsNet) + " from odds" : ""));
    if (result.expectedNet) lines.push_back("Expected net " + dollars(*result.expectedNet));
    return lines;
}

//----------------------------------------------------------------

std::string
StatsParts::times(unsigned count, const std::string& what)
{
    return std::to_string(count) + " " + what + (count == 1 ? "" : "s");
}

//----------------------------------------------------------------

std::vector<std::string>
StatsParts::streakWords(const std::string& title, const Streak& streak, const std::string& what)
{
    std::vector<std::string> lines
    {
        title,
        "Longest " + times(streak.longest, what),
        std::format("Usual for fair dice {:.1f}", streak.usual)
    };
    if (streak.now) lines.push_back("Now " + times(*streak.now, what));
    return lines;
}

//----------------------------------------------------------------

sf::FloatRect
StatsParts::columnArea(unsigned total, float top, float bottom)
{
    constexpr float left = 440.0f;
    constexpr float wide = (body.position.x + body.size.x - 20.0f - left) / 11.0f;
    return {{left + wide * static_cast<float>(total - 2), top}, {wide, bottom - top}};
}

//----------------------------------------------------------------

void
StatsParts::drawColumn(Canvas& canvas, const sf::FloatRect& area, const Gradient& color)
{
    if (area.size.y <= 0.0f) return;
    const float corner = std::min(5.0f, area.size.y / 2.0f);
    canvas.box(area, color, corner);
    canvas.box({{area.position.x, area.position.y + area.size.y - corner},
                {area.size.x, corner}}, Gradient{color.bottom});
}

//----------------------------------------------------------------

void
StatsParts::drawStreaks(Canvas& canvas, const TableStyle& style,
                        const std::array<Streak, 13>& streaks, float top, float base,
                        const std::string& zero, bool usual)
{
    constexpr float wide = 62.0f;
    double most = 1.0;
    for (const Streak& streak : streaks)
    {
        most = std::max({most, static_cast<double>(streak.longest), usual ? streak.usual : 0.0});
    }
    const auto high = [&](double length)
    {
        return static_cast<float>(length / most) * (base - top);
    };
    for (unsigned total = 2; total <= 12; ++total)
    {
        const Streak& streak = streaks[total];
        const float   middle = columnArea(total, top, base).getCenter().x;
        const auto    column = [&](unsigned length, const Gradient& color)
        {
            drawColumn(canvas, {{middle - wide / 2.0f, base - high(length)},
                                {wide, high(length)}}, color);
        };
        column(streak.longest, Gradient{longestColor});
        column(streak.now.value_or(0), style.pointOn);
        float above = high(streak.longest);
        if (usual && streak.usual > 0.0)
        {
            canvas.box({{middle - 42.0f, base - high(streak.usual) - 2.0f}, {84.0f, 4.0f}},
                       style.gold);
            above = std::max(above, high(streak.usual));
        }
        canvas.text(std::to_string(streak.longest), {middle, base - above - 9.0f},
                    {Face::Text, 20.0f, style.white});
        if (streak.now)
        {
            const bool none = *streak.now == 0;
            canvas.text(none ? zero : "now " + std::to_string(*streak.now),
                        {middle, base + 24.0f}, {Face::Text, 19.0f, style.white});
        }
        canvas.text(std::to_string(total), {middle, base + 53.0f},
                    {Face::TextBold, 27.0f, style.gold});
    }
    const float left = columnArea(2, top, base).position.x;
    canvas.box({{left, base - 1.0f}, {body.position.x + body.size.x - 20.0f - left, 2.0f}},
               style.off);
}

//----------------------------------------------------------------

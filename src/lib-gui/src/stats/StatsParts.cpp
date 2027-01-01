//----------------------------------------------------------------
//
// File: StatsParts.cpp
//
//----------------------------------------------------------------

#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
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

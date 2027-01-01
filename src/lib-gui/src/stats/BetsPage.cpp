//----------------------------------------------------------------
//
// File: BetsPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/BetsPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <cmath>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr float rowTop    = 190.0f;
constexpr float rowHigh   = 48.0f;    ///< 15 kinds of bets and the progressive ones fit
constexpr float nameX     = 370.0f;
constexpr float zeroX     = 960.0f;   ///< Where the bars start
constexpr float longest   = 290.0f;   ///< Bar
constexpr float shareX    = 1372.0f;
constexpr float shareWide = 230.0f;
constexpr float wonX      = 1744.0f;  ///< The right edge, as of betX
constexpr float betX      = 1862.0f;

/// Of the bets that were lost, beside the green of those that were won
constexpr sf::Color lostShare{122, 62, 78};

//----------------------------------------------------------------

void
drawHeads(Canvas& canvas, const TableStyle& style, float bottom, bool house)
{
    const auto head = [&](const std::string& words, float x, Align align)
    {
        canvas.text(words, {x, rowTop - 12.0f}, {Face::Text, 19.0f, style.off, align});
    };
    head(house ? "Net for the house" : "Net", zeroX, Align::Center);
    head("Won and lost", shareX, Align::Left);
    head("Won", wonX, Align::Right);
    head("Bet", betX, Align::Right);
    canvas.box({{zeroX - 1.0f, rowTop}, {2.0f, bottom - rowTop}}, style.off);
}

//----------------------------------------------------------------

void
drawNumbers(Canvas& canvas, const TableStyle& style, const BetResult& result, float middle,
            Face face)
{
    const float    full = shareWide * static_cast<float>(result.won) /
                          static_cast<float>(std::max(1u, result.decided()));
    const TextLook look{face, 22.0f, style.white, Align::Right};
    canvas.box({{shareX, middle - 9.0f}, {shareWide, 18.0f}}, Gradient{lostShare});
    canvas.box({{shareX, middle - 9.0f}, {full, 18.0f}}, style.win);
    canvas.text(std::to_string(result.won) + " of " + std::to_string(result.decided()),
                {wonX, middle + 7.5f}, look);
    canvas.text(Gen::MoneyUtils::toString(result.bet), {betX, middle + 7.5f}, look);
}

//----------------------------------------------------------------

/// The gold mark stands for what to expect
void
drawBar(Canvas& canvas, const TableStyle& style, const BetResult& result, float middle,
        double most)
{
    const auto at = [&](double amount)
    {
        return zeroX + longest * static_cast<float>(amount / most);
    };
    const float end  = at(result.net);
    const float mark = result.expectedNet ? at(*result.expectedNet) : zeroX;
    const float wide = std::abs(end - zeroX);
    if (wide > 0.0f)
    {
        canvas.box({{std::min(zeroX, end), middle - 14.0f}, {wide, 28.0f}},
                   toneOf(style, result.net), std::min(5.0f, wide / 2.0f));
    }
    if (result.expectedNet)
    {
        canvas.box({{mark - 2.0f, middle - 20.0f}, {4.0f, 40.0f}}, style.gold);
    }
    const bool  right = result.net >= 0;
    const float x     = right ? std::max({zeroX, end, mark}) + 12.0f
                              : std::min({zeroX, end, mark}) - 12.0f;
    canvas.text(signedMoney(result.net), {x, middle + 7.5f},
                {Face::TextBold, 22.0f, style.white, right ? Align::Left : Align::Right});
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
BetsPage::rowArea(std::size_t row)
{
    return {{body.position.x + 12.0f, rowTop + rowHigh * static_cast<float>(row)},
            {body.size.x - 24.0f, rowHigh}};
}

//----------------------------------------------------------------

std::vector<std::string>
BetsPage::tipAt(const BetResults& results, sf::Vector2f point)
{
    for (std::size_t row = 0; row < results.bets.size(); ++row)
    {
        if (rowArea(row).contains(point)) return resultWords(results.bets[row]);
    }
    return {};
}

//----------------------------------------------------------------

void
BetsPage::draw(Canvas& canvas, const TableStyle& style, const BetResults& results,
               bool house, std::optional<sf::Vector2f> mouse)
{
    drawCard(canvas, style, body,
             house ? "What Each Bet Made or Cost the House" : "What Each Bet Made or Cost",
             "the best first; the gold mark is what to expect");
    double    most = 1.0;
    BetResult all;
    for (const BetResult& result : results.bets)
    {
        most = std::max({most, std::abs(static_cast<double>(result.net)),
                         std::abs(result.expectedNet.value_or(0.0))});
        all.won  += result.won;
        all.lost += result.lost;
        all.bet  += result.bet;
        all.net  += result.net;
    }
    const float bottom = rowArea(results.bets.size()).position.y;
    drawHeads(canvas, style, bottom, house);
    for (std::size_t row = 0; row < results.bets.size(); ++row)
    {
        const BetResult&    result = results.bets[row];
        const sf::FloatRect area   = rowArea(row);
        const float         middle = area.getCenter().y;
        if (mouse && area.contains(*mouse)) canvas.box(area, style.emptyBar, 6.0f);
        canvas.text(betName(result), {nameX, middle + 8.0f},
                    {Face::Text, 24.0f, style.white, Align::Left});
        drawBar(canvas, style, result, middle, most);
        drawNumbers(canvas, style, result, middle, Face::Text);
    }

    const float middle = bottom + rowHigh / 2.0f + 4.0f;
    canvas.box({{nameX, bottom + 4.0f}, {betX - nameX, 2.0f}}, style.gridLine);
    canvas.text("All Bets", {nameX, middle + 8.0f},
                {Face::TextBold, 24.0f, style.gold, Align::Left});
    canvas.text(signedMoney(all.net), {zeroX, middle + 8.0f},
                {Face::TextBold, 24.0f, toneOf(style, all.net), Align::Center});
    drawNumbers(canvas, style, all, middle, Face::TextBold);
}

//----------------------------------------------------------------

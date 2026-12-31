//----------------------------------------------------------------
//
// File: BetStatsPanel.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetStatsPanel.h>
#include <gui/table/TableLayout.h>
#include <gui/table/Words.h>
#include <array>
#include <string>
#include <vector>

using namespace Gui;

namespace {

constexpr float width     = 700.0f;
constexpr float margin    = 20.0f;
constexpr float titleHigh = 52.0f;
constexpr float lineHigh  = 27.0f;
constexpr float gap       = 14.0f;
constexpr float inside    = width - 2.0f * margin;

/// Right edges of the columns of the counts, from the left margin
constexpr std::array<float, 5> columns{240.0f, 330.0f, 420.0f, 535.0f, inside};

} // namespace

//----------------------------------------------------------------

void
Gui::drawBetStats(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                  const ShownOffer& offer, sf::Vector2f corner)
{
    const ShownBetStats& stats = offer.stats;
    const TextLook plain{Face::Text, 18.0f, style.white, Align::Left};
    const TextLook head {Face::TextBold, 18.0f, style.gold, Align::Left};

    // The rules are the ladder, and there is nothing to expect of each roll
    const ShownLadder* ladder = findLadder(table, offer.place());

    std::vector<std::string> rules;
    for (const std::string& rule : ladder ? progressiveRules(*ladder)
                                          : betRules(offer, table))
    {
        for (std::string& line : foldEvenly(rule, inside, [&](const std::string& word)
                                            { return canvas.textWidth(word, plain); }))
        {
            rules.push_back(std::move(line));
        }
    }
    const sf::FloatRect all = TableLayout::onScreen(corner,
        {width, titleHigh + lineHigh * static_cast<float>(rules.size() + (ladder ? 3 : stats.odds ? 6 : 5)) +
                2.0f * gap + margin});

    canvas.box(sf::FloatRect{all.position + sf::Vector2f{5.0f, 6.0f}, all.size},
               Gradient{sf::Color{0, 0, 0, 110}}, 10.0f);
    canvas.box(all, style.bar, 10.0f);
    canvas.frame(all, style.gold, 2.5f, 10.0f);

    const float left = all.position.x + margin;
    canvas.text(betTitle(offer), {left, all.position.y + 36.0f},
                {Face::Heading, 24.0f, style.gold, Align::Left});
    canvas.text("Esc or a click closes", {left + inside, all.position.y + 34.0f},
                {Face::Text, 18.0f, style.off, Align::Right});

    float y = all.position.y + titleHigh + 16.0f;
    for (const std::string& line : rules)
    {
        canvas.text(line, {left, y}, plain);
        y += lineHigh;
    }

    const auto row = [&](const std::array<std::string, 6>& cells, const TextLook& first,
                         TextLook look)
    {
        canvas.text(cells[0], {left, y}, first);
        look.align = Align::Right;
        for (std::size_t i = 0; i < columns.size(); ++i)
        {
            canvas.text(cells[i + 1], {left + columns[i], y}, look);
        }
        y += lineHigh;
    };
    const auto counts = [&](const std::string& name, unsigned won, unsigned lost)
    {
        const unsigned decided = won + lost;
        row({name, std::to_string(decided), std::to_string(won), std::to_string(lost),
             decided ? percent(won, decided) : "-",
             ladder ? "" : percent(stats.winRate)},
            plain, plain);
    };
    canvas.box({{left, y - 14.0f}, {inside, 1.5f}}, style.gold);
    y += gap;
    row({"This Session", "Decided", "Won", "Lost", "Win rate",
         ladder ? "" : "Expected"}, head, head);
    counts("Your bets", stats.won, stats.lost);
    if (!ladder)
    {
        counts("Every roll", stats.diceWon, stats.diceLost);
        canvas.text("Every roll: had this bet been made whenever it could be.", {left, y},
                    {Face::Text, 18.0f, style.off, Align::Left});
        y += lineHigh;
    }
    y += gap;

    TextLook net = plain;
    net.color = stats.net > 0 ? style.win : stats.net < 0 ? style.lose : style.white;
    canvas.text("You bet " + Gen::MoneyUtils::toString(stats.wagered), {left, y}, plain);
    canvas.text("Net " + signedMoney(stats.net), {left + 260.0f, y}, net);
    if (ladder) return;
    canvas.text("Expected " + expectedNet(stats), {left + 440.0f, y}, plain);
    y += lineHigh;
    if (stats.odds != 0)
    {
        canvas.text(Gen::MoneyUtils::toString(stats.odds) +
                        " of that was odds, which are expected to break even.",
                    {left, y}, {Face::Text, 18.0f, style.off, Align::Left});
    }
}

//----------------------------------------------------------------

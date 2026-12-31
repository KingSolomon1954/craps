//----------------------------------------------------------------
//
// File: DiceStats.cpp
//
//----------------------------------------------------------------

#include <gui/table/DiceStats.h>
#include <gui/draw/Die.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <format>

using namespace Gui;
using DiceStats::View;

namespace {

constexpr float edge      = 24.0f;
constexpr float chartLeft = 130.0f;
constexpr float chartTop  = 192.0f;   ///< Of the highest column
constexpr float chartBase = 420.0f;
constexpr float wide      = (DiceStats::size.x - 30.0f - chartLeft) / 11.0f;
constexpr float hardTop   = 512.0f;
constexpr float hardStep  = (DiceStats::size.x - 2.0f * edge) / 4.0f;
constexpr float hardWide  = 246.0f;
constexpr float hardMost  = 0.25f;    ///< The share that fills the bar
constexpr double handRolls  = 8.5255; ///< On average, for fair dice
constexpr double pointsMade = 0.4061;

constexpr std::array<unsigned, 4> hardways{4, 6, 8, 10};

//----------------------------------------------------------------

double
share(double part, double all)
{
    return all > 0.0 ? part / all : 0.0;
}

std::string
tenths(double part)
{
    return std::format("{:.1f}%", 100.0 * part);
}

std::string
times(unsigned count, const std::string& what)
{
    return std::to_string(count) + " " + what + (count == 1 ? "" : "s");
}

double
fairShare(unsigned total)
{
    return DiceStats::waysToRoll(total) / 36.0;
}

/// Of a hardway: one way to win, against the easy ways and the sevens
double
fairHard(unsigned number)
{
    return 1.0 / (DiceStats::waysToRoll(number) + 6.0);
}

//----------------------------------------------------------------

const ShownDice&
diceFor(const ShownTable& table, View view)
{
    return view.allTime ? table.diceAllTime : table.dice;
}

const std::array<unsigned, 13>&
countsFor(const ShownTable& table, View view)
{
    const ShownDice& dice = diceFor(table, view);
    return view.pointOn ? dice.pointOn : dice.all;
}

unsigned
sumOf(const std::array<unsigned, 13>& counts)
{
    unsigned sum = 0;
    for (unsigned count : counts) sum += count;
    return sum;
}

/// It is not kept from one session to the next, or for only some rolls
bool
knowsSince(const ShownTable& table, View view)
{
    return !view.allTime && !view.pointOn && table.dice.rolls > 0;
}

//----------------------------------------------------------------

struct Button
{
    sf::FloatRect area;
    const char*   words;
    char          key;       ///< Changes the switch it is one side of
    bool          on;
};

std::array<Button, 4>
buttons(View view)
{
    const auto at = [](float x, float w)
    {
        return sf::FloatRect{{x, 54.0f}, {w, 30.0f}};
    };
    return
    {{
        { at(24.0f,  150.0f), "This session", 'a', !view.allTime },
        { at(180.0f, 150.0f), "All time",     'a',  view.allTime },
        { at(830.0f, 150.0f), "All rolls",    'p', !view.pointOn },
        { at(986.0f, 150.0f), "Point on",     'p',  view.pointOn }
    }};
}

//----------------------------------------------------------------

sf::FloatRect
hardArea(std::size_t which)
{
    return {{edge + hardStep * static_cast<float>(which), hardTop + 40.0f},
            {hardWide, 84.0f}};
}

//----------------------------------------------------------------

void
drawSwitches(Canvas& canvas, const TableStyle& style, View view,
             std::optional<sf::Vector2f> mouse)
{
    for (const Button& button : buttons(view))
    {
        const bool lit = !button.on && mouse && button.area.contains(*mouse);
        canvas.box(button.area, button.on || lit ? style.hot : style.countBox, 6.0f);
        canvas.frame(button.area, button.on ? style.gold : style.off, 1.5f, 6.0f);
        // The key is on the side it goes to
        const std::string words = button.on ? button.words
            : std::string(button.words) + " (" + button.key + ")";
        canvas.text(words, button.area.getCenter() + sf::Vector2f{0.0f, 5.5f},
                    {button.on ? Face::TextBold : Face::Text, 16.0f,
                     button.on || lit ? style.white : style.off});
    }
}

//----------------------------------------------------------------

void
drawFacts(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    const auto fact = [&](float x, const std::string& number, const std::string& words,
                          const std::string& fair)
    {
        const TextLook big{Face::TextBold, 26.0f, style.white, Align::Left};
        canvas.text(number, {x, 131.0f}, big);
        x += canvas.textWidth(number, big) + 10.0f;
        canvas.text(words, {x, 121.0f}, {Face::Text, 16.0f, style.white, Align::Left});
        canvas.text(fair, {x, 140.0f}, {Face::Text, 14.0f, style.off, Align::Left});
    };
    const unsigned decided = dice.made + dice.hands;
    fact(24.0f,  std::to_string(dice.rolls), dice.rolls == 1 ? "roll" : "rolls", "");
    fact(210.0f, std::to_string(dice.hands),
         dice.hands == 1 ? "hand, ended by a seven out" : "hands, ended by a seven out", "");
    fact(540.0f, dice.hands == 0 ? "–"
         : std::format("{:.1f}", share(dice.rolls, dice.hands)), "rolls for each hand",
         std::format("{:.1f} expected", handRolls));
    fact(840.0f, decided == 0 ? "–"
         : std::format("{:.0f}%", 100.0 * share(dice.made, decided)), "of the points made",
         std::format("{:.0f}% expected", 100.0 * pointsMade));
}

//----------------------------------------------------------------

void
drawTotals(Canvas& canvas, const TableStyle& style, const ShownTable& table, View view)
{
    const std::array<unsigned, 13>& counts = countsFor(table, view);
    const double all = sumOf(counts);

    double most = fairShare(7);
    for (unsigned count : counts) most = std::max(most, share(count, all));
    const auto high = [&](double part)
    {
        return static_cast<float>(part / most) * (chartBase - chartTop);
    };

    // At most five lines
    double step = 0.05;
    while (most / step > 5.0) step *= 2.0;
    const TextLook small{Face::Text, 14.0f, style.off, Align::Right};
    const float    right = DiceStats::column(12).position.x + wide;
    for (int i = 1; step * i <= most; ++i)
    {
        const float y = chartBase - high(step * i);
        canvas.box({{chartLeft, y - 0.5f}, {right - chartLeft, 1.0f}}, style.gridLine);
        canvas.text(std::format("{:.0f}%", 100.0 * step * i), {chartLeft - 12.0f, y + 5.0f},
                    small);
    }

    for (unsigned total = 2; total <= 12; ++total)
    {
        const float  middle = DiceStats::column(total).getCenter().x;
        const double part   = share(counts[total], all);
        const float  top    = high(part);
        const float  fair   = high(fairShare(total));
        if (top > 0.0f)
        {
            const float corner = std::min(4.0f, top / 2.0f);
            canvas.box({{middle - 24.0f, chartBase - top}, {48.0f, top}}, style.pointOn, corner);
            canvas.box({{middle - 24.0f, chartBase - corner}, {48.0f, corner}},
                       {style.pointOn.bottom});                      // Square below
        }
        canvas.box({{middle - 33.0f, chartBase - fair - 1.5f}, {66.0f, 3.0f}}, style.gold);

        const TextLook look{Face::Text, 17.0f, style.white};
        if (all > 0.0)
        {
            canvas.text(tenths(part), {middle, chartBase - std::max(top, fair) - 8.0f},
                        {Face::TextBold, 16.0f, style.white});
        }
        canvas.text(std::to_string(total), {middle, chartBase + 27.0f},
                    {Face::TextBold, 21.0f, style.gold});
        canvas.text(std::to_string(counts[total]), {middle, chartBase + 52.0f}, look);
        const unsigned since = table.dice.since[total];
        canvas.text(!knowsSince(table, view) ? "–" : since == 0 ? "now" : std::to_string(since),
                    {middle, chartBase + 76.0f}, look);
    }
    canvas.box({{chartLeft, chartBase - 1.0f}, {right - chartLeft, 2.0f}}, style.off);

    const TextLook name{Face::Text, 15.0f, style.off, Align::Left};
    canvas.text("Total",        {edge, chartBase + 25.0f}, name);
    canvas.text("Times rolled", {edge, chartBase + 51.0f}, name);
    canvas.text("Rolls since",  {edge, chartBase + 75.0f}, name);
}

//----------------------------------------------------------------

void
drawHardways(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    canvas.box({{12.0f, hardTop}, {DiceStats::size.x - 24.0f, 1.5f}}, style.gridLine);
    const TextLook heading{Face::Heading, 21.0f, style.gold, Align::Left};
    const TextLook faint{Face::Text, 15.0f, style.off, Align::Left};
    canvas.text("Hardways", {edge, hardTop + 29.0f}, heading);
    canvas.text("made before the easy way or a seven",
                {edge + canvas.textWidth("Hardways", heading) + 16.0f, hardTop + 28.0f}, faint);

    for (std::size_t i = 0; i < hardways.size(); ++i)
    {
        const unsigned           number = hardways[i];
        const ShownDice::Hardway hard   = dice.hardways[number];
        const unsigned           all    = hard.made + hard.easy + hard.sevens;
        const double             part   = share(hard.made, all);
        const sf::Vector2f       at     = hardArea(i).position + sf::Vector2f{0.0f, 6.0f};
        if (i > 0)
        {
            canvas.box({{at.x - (hardStep - hardWide) / 2.0f - 0.75f, at.y},
                        {1.5f, 74.0f}}, style.gridLine);
        }
        drawDie(canvas, style, at, 28.0f, number / 2);
        drawDie(canvas, style, at + sf::Vector2f{32.0f, 0.0f}, 28.0f, number / 2);
        canvas.text(std::format("{} of {}", hard.made, all), at + sf::Vector2f{72.0f, 20.0f},
                    {Face::TextBold, 17.0f, style.white, Align::Left});
        canvas.text(all == 0 ? "–" : tenths(part), at + sf::Vector2f{hardWide, 20.0f},
                    {Face::TextBold, 17.0f, style.white, Align::Right});

        const sf::FloatRect track{at + sf::Vector2f{0.0f, 37.0f}, {hardWide, 13.0f}};
        canvas.box(track, style.emptyBar, 4.0f);
        if (part > 0.0)
        {
            const float full = std::min(1.0f, static_cast<float>(part) / hardMost);
            canvas.box({track.position, {std::max(8.0f, hardWide * full), track.size.y}},
                       style.pointOn, 4.0f);
        }
        const float fair = hardWide * static_cast<float>(fairHard(number)) / hardMost;
        canvas.box({{at.x + fair - 1.5f, track.position.y - 4.0f}, {3.0f, 21.0f}}, style.gold);
        canvas.text(std::format("{} easy, {}", hard.easy, times(hard.sevens, "seven")),
                    at + sf::Vector2f{0.0f, 71.0f}, faint);
    }
}

//----------------------------------------------------------------

void
drawLegend(Canvas& canvas, const TableStyle& style)
{
    const float    y = DiceStats::size.y - 22.0f;
    const TextLook look{Face::Text, 16.0f, style.white, Align::Left};
    canvas.box({{edge, y - 6.0f}, {22.0f, 12.0f}}, style.pointOn, 3.0f);
    canvas.text("Rolled", {edge + 30.0f, y + 5.5f}, look);
    canvas.box({{edge + 108.0f, y - 1.5f}, {26.0f, 3.0f}}, style.gold);
    canvas.text("What fair dice give in the long run", {edge + 142.0f, y + 5.5f}, look);
}

} // namespace

//----------------------------------------------------------------

View
DiceStats::typed(View view, char key)
{
    if (key == 'a') view.allTime = !view.allTime;
    if (key == 'p') view.pointOn = !view.pointOn;
    return view;
}

//----------------------------------------------------------------

View
DiceStats::pressed(View view, sf::Vector2f point)
{
    for (const Button& button : buttons(view))
    {
        if (!button.on && button.area.contains(point)) return typed(view, button.key);
    }
    return view;
}

//----------------------------------------------------------------

sf::FloatRect
DiceStats::column(unsigned total)
{
    return {{chartLeft + wide * static_cast<float>(total - 2), chartTop - 24.0f},
            {wide, chartBase + 82.0f - (chartTop - 24.0f)}};
}

//----------------------------------------------------------------

unsigned
DiceStats::waysToRoll(unsigned total)
{
    if (total < 2 || total > 12) return 0;
    return total <= 7 ? total - 1 : 13 - total;
}

//----------------------------------------------------------------

std::vector<std::string>
DiceStats::tipAt(const ShownTable& table, View view, sf::Vector2f point)
{
    for (unsigned total = 2; total <= 12; ++total)
    {
        if (!column(total).contains(point)) continue;
        const std::array<unsigned, 13>& counts = countsFor(table, view);
        const unsigned all = sumOf(counts);
        std::vector<std::string> lines
        {
            "Total for " + std::to_string(total),
            std::format("{} of {}, {}", counts[total], times(all, "roll"),
                        percent(counts[total], all)),
            std::format("Expected {:.1f}, {}", fairShare(total) * all,
                        percent(fairShare(total))),
            std::format("{} in 36", times(waysToRoll(total), "way"))
        };
        if (knowsSince(table, view))
        {
            const unsigned since = table.dice.since[total];
            lines.push_back(counts[total] == 0 ? "Not rolled yet" :
                            since == 0         ? "It was the last roll" :
                            "Last rolled " + times(since, "roll") + " ago");
        }
        return lines;
    }
    for (std::size_t i = 0; i < hardways.size(); ++i)
    {
        if (!hardArea(i).contains(point)) continue;
        const unsigned           number = hardways[i];
        const ShownDice::Hardway hard   = diceFor(table, view).hardways[number];
        const unsigned           all    = hard.made + hard.easy + hard.sevens;
        return {"Hard " + std::to_string(number),
                std::format("Made {} of {}, {}", hard.made, times(all, "time"),
                            percent(hard.made, all)),
                std::format("Expected {:.1f}, {}", fairHard(number) * all,
                            percent(fairHard(number))),
                std::format("1 way to win, {} to lose", waysToRoll(number) + 5)};
    }
    return {};
}

//----------------------------------------------------------------

void
DiceStats::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table, View view,
                std::optional<sf::Vector2f> mouse)
{
    const ShownDice& dice = diceFor(table, view);
    drawSwitches(canvas, style, view, mouse);
    drawFacts(canvas, style, dice);
    drawTotals(canvas, style, table, view);
    drawHardways(canvas, style, dice);
    drawLegend(canvas, style);
}

//----------------------------------------------------------------

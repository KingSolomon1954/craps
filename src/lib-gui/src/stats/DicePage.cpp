//----------------------------------------------------------------
//
// File: DicePage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/DicePage.h>
#include <gui/draw/Die.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <format>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr sf::FloatRect countCard{body.position, {body.size.x, 430.0f}};
constexpr sf::FloatRect waitCard{{body.position.x, 538.0f}, {body.size.x, 262.0f}};
constexpr sf::FloatRect hardCard{{body.position.x, 816.0f}, {body.size.x, 212.0f}};
constexpr float countTop  = 196.0f;      ///< Of the highest column
constexpr float countBase = 446.0f;
constexpr float waitTop   = 628.0f;
constexpr float waitBase  = 734.0f;
constexpr float barWide   = 62.0f;
constexpr float hardTop   = 878.0f;
constexpr float hardStep  = 380.0f;
constexpr float hardWide  = 336.0f;
constexpr float hardMost  = 0.25f;       ///< The share that fills the bar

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

double
fairShare(unsigned total)
{
    return waysToRoll(total) / 36.0;
}

/// Of a hardway: one way to win, against the easy ways and the sevens
double
fairHard(unsigned number)
{
    return 1.0 / (waysToRoll(number) + 6.0);
}

unsigned
sumOf(const std::array<unsigned, 13>& counts)
{
    unsigned sum = 0;
    for (unsigned count : counts) sum += count;
    return sum;
}

//----------------------------------------------------------------

void
drawCounts(Canvas& canvas, const TableStyle& style, const std::array<unsigned, 13>& counts)
{
    const double all = sumOf(counts);
    double most = fairShare(7);
    for (unsigned count : counts) most = std::max(most, share(count, all));
    const auto high = [&](double part)
    {
        return static_cast<float>(part / most) * (countBase - countTop);
    };

    // At most five lines
    double step = 0.05;
    while (most / step > 5.0) step *= 2.0;
    const float left  = DicePage::countArea(2).position.x;
    const float right = DicePage::countArea(12).position.x + DicePage::countArea(12).size.x;
    for (int i = 1; step * i <= most; ++i)
    {
        const float y = countBase - high(step * i);
        canvas.box({{left, y - 0.8f}, {right - left, 1.6f}}, style.gridLine);
        canvas.text(std::format("{:.0f}%", 100.0 * step * i), {left - 14.0f, y + 6.5f},
                    {Face::Text, 18.0f, style.off, Align::Right});
    }

    for (unsigned total = 2; total <= 12; ++total)
    {
        const float  middle = DicePage::countArea(total).getCenter().x;
        const double part   = share(counts[total], all);
        const float  top    = high(part);
        const float  fair   = high(fairShare(total));
        drawColumn(canvas, {{middle - barWide / 2.0f, countBase - top}, {barWide, top}},
                   style.pointOn);
        canvas.box({{middle - 42.0f, countBase - fair - 2.0f}, {84.0f, 4.0f}}, style.gold);
        if (all > 0.0)
        {
            canvas.text(tenths(part), {middle, countBase - std::max(top, fair) - 10.0f},
                        {Face::TextBold, 20.0f, style.white});
        }
        canvas.text(std::to_string(counts[total]), {middle, countBase + 25.0f},
                    {Face::Text, 20.0f, style.white});
        canvas.text(std::to_string(total), {middle, countBase + 56.0f},
                    {Face::TextBold, 27.0f, style.gold});
    }
    canvas.box({{left, countBase - 1.0f}, {right - left, 2.0f}}, style.off);
    canvas.text("Times", {left - 14.0f, countBase + 25.0f},
                {Face::Text, 18.0f, style.off, Align::Right});
}

//----------------------------------------------------------------

void
drawHardways(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    for (unsigned number : hardways)
    {
        const ShownDice::Hardway hard = dice.hardways[number];
        const unsigned           all  = hard.made + hard.easy + hard.sevens;
        const double             part = share(hard.made, all);
        const sf::Vector2f       at   = DicePage::hardArea(number).position;
        drawDie(canvas, style, at, 38.0f, number / 2);
        drawDie(canvas, style, at + sf::Vector2f{44.0f, 0.0f}, 38.0f, number / 2);
        canvas.text(std::format("{} of {}", hard.made, all), at + sf::Vector2f{98.0f, 27.0f},
                    {Face::TextBold, 22.0f, style.white, Align::Left});
        canvas.text(all == 0 ? "–" : tenths(part), at + sf::Vector2f{hardWide, 27.0f},
                    {Face::TextBold, 22.0f, style.white, Align::Right});

        const sf::FloatRect track{at + sf::Vector2f{0.0f, 54.0f}, {hardWide, 18.0f}};
        canvas.box(track, Gradient{trackColor}, 5.0f);
        if (part > 0.0)
        {
            const float full = std::min(1.0f, static_cast<float>(part) / hardMost);
            canvas.box({track.position, {std::max(10.0f, hardWide * full), track.size.y}},
                       style.pointOn, 5.0f);
        }
        const float fair = hardWide * static_cast<float>(fairHard(number)) / hardMost;
        canvas.box({{at.x + fair - 2.0f, track.position.y - 6.0f}, {4.0f, 30.0f}}, style.gold);
        canvas.text(tenths(fairHard(number)) + " for fair dice",
                    at + sf::Vector2f{hardWide, 102.0f},
                    {Face::Text, 19.0f, style.off, Align::Right});
    }
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
DicePage::countArea(unsigned total)
{
    return columnArea(total, countTop - 30.0f, countBase + 66.0f);
}

//----------------------------------------------------------------

sf::FloatRect
DicePage::waitArea(unsigned total)
{
    return columnArea(total, waitTop - 30.0f, waitBase + 60.0f);
}

//----------------------------------------------------------------

sf::FloatRect
DicePage::hardArea(unsigned number)
{
    const auto which = std::ranges::find(hardways, number) - hardways.begin();
    return {{body.position.x + 28.0f + hardStep * static_cast<float>(which), hardTop},
            {hardWide, 110.0f}};
}

//----------------------------------------------------------------

std::vector<std::string>
DicePage::tipAt(const ShownDice& dice, bool pointOn, sf::Vector2f point)
{
    for (unsigned total = 2; total <= 12; ++total)
    {
        if (waitArea(total).contains(point))
        {
            return streakWords("Waiting for " + std::to_string(total), dice.waits[total], "roll");
        }
        if (!countArea(total).contains(point)) continue;
        const std::array<unsigned, 13>& counts = pointOn ? dice.pointOn : dice.all;
        const unsigned all = sumOf(counts);
        return {"Total for " + std::to_string(total),
                std::format("{} of {}, {}", counts[total], times(all, "roll"),
                            percent(counts[total], all)),
                std::format("Expected {:.1f}, {}", fairShare(total) * all,
                            percent(fairShare(total))),
                std::format("{} in 36", times(waysToRoll(total), "way"))};
    }
    for (unsigned number : hardways)
    {
        if (!hardArea(number).contains(point)) continue;
        const ShownDice::Hardway hard = dice.hardways[number];
        const unsigned           all  = hard.made + hard.easy + hard.sevens;
        return {"Hard " + std::to_string(number),
                std::format("Made {} of {}, {}", hard.made, times(all, "time"),
                            percent(hard.made, all)),
                std::format("Expected {:.1f}, {}", fairHard(number) * all,
                            percent(fairHard(number))),
                std::format("Lost to {} and {}", times(hard.easy, "easy one"),
                            times(hard.sevens, "seven")),
                std::format("1 way to win, {} to lose", waysToRoll(number) + 5)};
    }
    return {};
}

//----------------------------------------------------------------
//
// About the number that is waited for longest now, as both of its bars show.
//
std::string
DicePage::example(const ShownDice& dice)
{
    unsigned which = 2;
    for (unsigned total = 3; total <= 12; ++total)
    {
        if (dice.waits[total].now.value_or(dice.waits[total].longest) >
            dice.waits[which].now.value_or(dice.waits[which].longest)) which = total;
    }
    const Streak&     wait = dice.waits[which];
    const std::string name = std::string(which == 8 || which == 11 ? "an " : "a ") +
                             std::to_string(which);
    std::string words = "For example: the longest wait for " + name + " was " +
                        times(wait.longest, "roll") + ".";
    if (!wait.now) return words;
    if (dice.all[which] == 0) return words + " It has not come yet.";
    return words + " It has now been " + times(*wait.now, "roll") + " since the last one.";
}

//----------------------------------------------------------------

void
DicePage::draw(Canvas& canvas, const TableStyle& style, const ShownDice& dice, bool pointOn,
               std::optional<sf::Vector2f> mouse)
{
    const std::array<unsigned, 13>& counts = pointOn ? dice.pointOn : dice.all;
    drawCard(canvas, style, countCard, "How Often Each Number Came",
             times(sumOf(counts), "roll") + (pointOn ? " with the point on" : "") +
             "; the gold mark is for fair dice");
    drawButton(canvas, style, pointOnArea, "Point On Only", pointOn,
               mouse && pointOnArea.contains(*mouse));
    drawCounts(canvas, style, counts);

    drawCard(canvas, style, waitCard, "How Long Since Each Number",
             dice.waits[7].now
                 ? "pale bar: the longest wait so far, in rolls; bright bar: the wait now"
                 : "the longest wait, in rolls");
    drawStreaks(canvas, style, dice.waits, waitTop, waitBase, "just rolled", false);

    drawCard(canvas, style, hardCard, "Hardways",
             "made before the easy way or a seven; the gold mark is for fair dice");
    drawHardways(canvas, style, dice);
}

//----------------------------------------------------------------

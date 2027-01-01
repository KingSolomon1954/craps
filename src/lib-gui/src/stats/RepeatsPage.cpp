//----------------------------------------------------------------
//
// File: RepeatsPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/RepeatsPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <format>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr float gap       = 16.0f;
constexpr float cardsTop  = 182.0f;
constexpr float cardWide  = (body.size.x - 2.0f * gap) / 3.0f;
constexpr float cardHigh  = (body.position.y + body.size.y - cardsTop - gap) / 2.0f;
constexpr float edge      = 24.0f;
constexpr float stepWide  = (cardWide - 2.0f * edge) / ShownRepeats::columns;
constexpr float barWide   = 40.0f;
constexpr float chartTop  = 138.0f;     ///< From the corner of the card, as of the next
constexpr float chartBase = cardHigh - 46.0f;
constexpr float wayWide   = 176.0f;

constexpr std::array<unsigned, 6> numbers{4, 5, 6, 10, 9, 8};

//----------------------------------------------------------------

std::string
timesWords(unsigned times)
{
    return times == 1 ? "once" : times == 2 ? "twice" : std::to_string(times) + " times";
}

std::string
columnWords(unsigned times)
{
    return std::to_string(times) + (times == ShownRepeats::columns ? "+" : "");
}

//----------------------------------------------------------------

void
drawNumber(Canvas& canvas, const TableStyle& style, const ShownRepeats::Number& one,
           unsigned number, std::optional<sf::Vector2f> mouse)
{
    const sf::FloatRect card = RepeatsPage::card(number);
    const sf::Vector2f  at   = card.position;
    canvas.box(card, style.countBox, 14.0f);
    canvas.frame(card, style.gridLine, 2.0f, 14.0f);
    canvas.text(std::to_string(number), at + sf::Vector2f{edge, 64.0f},
                {Face::TextBold, 54.0f, style.gold, Align::Left});
    const float right = card.size.x - edge;
    canvas.text(one.most == 0 ? "not yet" : "most: " + timesWords(one.most),
                at + sf::Vector2f{right, 40.0f},
                {Face::TextBold, 22.0f, style.white, Align::Right});
    canvas.text("in " + times(one.total, "run") +
                    (one.now.value_or(0) > 0 ? ", now " + timesWords(*one.now) : ""),
                at + sf::Vector2f{right, 68.0f}, {Face::Text, 20.0f, style.off, Align::Right});

    double most = 1.0;
    for (unsigned count = 1; count <= ShownRepeats::columns; ++count)
    {
        most = std::max({most, static_cast<double>(one.runs[count]),
                         fairRepeats(number, count) * one.total});
    }
    const float base = at.y + chartBase;
    const auto  high = [&](double runs)
    {
        return static_cast<float>(runs / most) * (chartBase - chartTop);
    };
    for (unsigned count = 1; count <= ShownRepeats::columns; ++count)
    {
        const sf::FloatRect area   = RepeatsPage::column(number, count);
        const float         middle = area.getCenter().x;
        const float         top    = high(one.runs[count]);
        const float         fair   = high(fairRepeats(number, count) * one.total);
        if (mouse && area.contains(*mouse)) canvas.box(area, style.emptyBar, 6.0f);
        drawColumn(canvas, {{middle - barWide / 2.0f, base - top}, {barWide, top}},
                   style.pointOn);
        if (one.total > 0)
        {
            canvas.box({{middle - 26.0f, base - fair - 2.0f}, {52.0f, 4.0f}}, style.gold);
        }
        if (one.runs[count] > 0)
        {
            canvas.text(std::to_string(one.runs[count]),
                        {middle, base - std::max(top, fair) - 10.0f},
                        {Face::Text, 20.0f, style.white});
        }
        canvas.text(columnWords(count), {middle, base + 29.0f}, {Face::Text, 20.0f, style.off});
    }
    canvas.box({{at.x + edge, base - 1.0f}, {card.size.x - 2.0f * edge, 2.0f}}, style.off);
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
RepeatsPage::wayArea(std::size_t way, std::size_t count)
{
    const float left = body.position.x + body.size.x -
                       (wayWide + 8.0f) * static_cast<float>(count - way) + 8.0f;
    return {{left, 104.0f}, {wayWide, 46.0f}};
}

//----------------------------------------------------------------

std::optional<std::size_t>
RepeatsPage::wayAt(std::size_t count, sf::Vector2f point)
{
    for (std::size_t way = 0; way < count; ++way)
    {
        if (wayArea(way, count).contains(point)) return way;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

sf::FloatRect
RepeatsPage::card(unsigned number)
{
    const auto  which = std::ranges::find(numbers, number) - numbers.begin();
    const float x     = static_cast<float>(which % 3);
    const float y     = static_cast<float>(which / 3);
    return {{body.position.x + (cardWide + gap) * x, cardsTop + (cardHigh + gap) * y},
            {cardWide, cardHigh}};
}

//----------------------------------------------------------------

sf::FloatRect
RepeatsPage::column(unsigned number, unsigned times)
{
    return {card(number).position +
                sf::Vector2f{edge + stepWide * static_cast<float>(times - 1), chartTop - 36.0f},
            {stepWide, chartBase - chartTop + 74.0f}};
}

//----------------------------------------------------------------

std::vector<std::string>
RepeatsPage::tipAt(const ShownRepeats& repeats, sf::Vector2f point)
{
    for (unsigned number : numbers)
    {
        if (!card(number).contains(point)) continue;
        const ShownRepeats::Number& one = repeats.numbers[number];
        for (unsigned count = 1; count <= ShownRepeats::columns; ++count)
        {
            if (!column(number, count).contains(point)) continue;
            const double fair = fairRepeats(number, count);
            return {std::to_string(number) + ": " + timesWords(count) +
                        (count == ShownRepeats::columns ? " or more" : ""),
                    std::format("{} of {}, {}", one.runs[count], times(one.total, "run"),
                                percent(one.runs[count], one.total)),
                    std::format("Expected {:.1f}, {}", fair * one.total, percent(fair))};
        }
        std::vector<std::string> lines
        {
            "Number " + std::to_string(number),
            "It came in " + times(one.total, "run")
        };
        if (one.most > 0) lines.push_back("At most " + timesWords(one.most) + " in one");
        if (one.none > 0) lines.push_back(times(one.none, "other") + " ended without it");
        if (one.now)
        {
            lines.push_back(*one.now == 0 ? "Not yet in this one"
                                          : "Now " + timesWords(*one.now) + " so far");
        }
        return lines;
    }
    return {};
}

//----------------------------------------------------------------

void
RepeatsPage::draw(Canvas& canvas, const TableStyle& style,
                  const std::vector<ShownRepeats>& ways, std::size_t way,
                  std::optional<sf::Vector2f> mouse)
{
    for (std::size_t i = 0; i < ways.size(); ++i)
    {
        const sf::FloatRect area = wayArea(i, ways.size());
        drawButton(canvas, style, area, ways[i].words, i == way, mouse && area.contains(*mouse));
    }
    const ShownRepeats& repeats = ways[way];
    canvas.text(repeats.title, {body.position.x + 4.0f, 126.0f},
                {Face::TextBold, 25.0f, style.gold, Align::Left});
    canvas.text(repeats.about, {body.position.x + 4.0f, 158.0f},
                {Face::Text, 19.0f, style.off, Align::Left});
    for (unsigned number : numbers)
    {
        drawNumber(canvas, style, repeats.numbers[number], number, mouse);
    }
}

//----------------------------------------------------------------

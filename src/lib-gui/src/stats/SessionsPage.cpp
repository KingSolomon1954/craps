//----------------------------------------------------------------
//
// File: SessionsPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/SessionsPage.h>
#include <gui/stats/MoneyPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <cmath>
#include <format>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr sf::FloatRect figures {body.position, {body.size.x, 158.0f}};
constexpr sf::FloatRect netCard {{body.position.x, 264.0f}, {body.size.x, 440.0f}};
constexpr sf::FloatRect betsCard{{body.position.x, 720.0f}, {body.size.x, 308.0f}};
constexpr float daysY     = 996.0f;
constexpr float daysApart = 130.0f;    ///< At least
constexpr float widest    = 90.0f;     ///< Column

//----------------------------------------------------------------

void
drawFigures(Canvas& canvas, const TableStyle& style, const SessionStory& story)
{
    canvas.box(figures, style.countBox, 14.0f);
    canvas.frame(figures, style.gridLine, 2.0f, 14.0f);
    canvas.text(std::to_string(story.count), {370.0f, 176.0f},
                {Face::TextBold, 64.0f, style.white, Align::Left});
    canvas.text((story.count == 1 ? "session" : "sessions") +
                    (story.first.empty() ? "" : " since " + story.first),
                {372.0f, 224.0f}, {Face::Text, 20.0f, style.off, Align::Left});

    const auto figure = [&](float x, const std::string& number, const Gradient& color,
                            const std::string& words)
    {
        canvas.text(number, {x, 164.0f}, {Face::TextBold, 29.0f, color, Align::Left});
        canvas.text(words,  {x, 204.0f}, {Face::Text, 19.0f, style.off, Align::Left});
    };
    const auto  ups   = std::ranges::count_if(story.sessions, [](const auto& s) { return s.net > 0; });
    const auto  downs = std::ranges::count_if(story.sessions, [](const auto& s) { return s.net < 0; });
    long long   sum   = 0;
    for (const SessionStory::Session& one : story.sessions) sum += one.net;
    const std::size_t shown = story.sessions.size();
    figure(780.0f, std::format("{} up, {} down", ups, downs), style.white,
           std::format("of {} with bets", shown));
    const int mean = shown == 0 ? 0 : static_cast<int>(std::lround(
        static_cast<double>(sum) / static_cast<double>(shown)));
    figure(1040.0f, signedMoney(mean), toneOf(style, mean), "on average");
    if (story.best)
    {
        figure(1230.0f, signedMoney(story.best->net), toneOf(style, story.best->net),
               "best, " + story.best->day);
    }
    if (story.worst)
    {
        figure(1450.0f, signedMoney(story.worst->net), toneOf(style, story.worst->net),
               "worst, " + story.worst->day);
    }
    figure(1680.0f, SessionsPage::durationWords(story.longest), style.white, "longest session");
}

//----------------------------------------------------------------

/// With its lines and their numbers
void
drawScale(Canvas& canvas, const TableStyle& style, const sf::FloatRect& plot,
          const MoneyPage::Scale& scale, bool money)
{
    for (int mark = scale.low; mark <= scale.high; mark += scale.step)
    {
        const float part = (static_cast<float>(mark) - static_cast<float>(scale.low)) /
                           (static_cast<float>(scale.high) - static_cast<float>(scale.low));
        const float y    = plot.position.y + plot.size.y * (1.0f - part);
        canvas.box({{plot.position.x, y - 0.8f}, {plot.size.x, mark == 0 ? 2.0f : 1.6f}},
                   mark == 0 ? style.off : style.gridLine);
        canvas.text(money ? signedMoney(mark) : std::to_string(mark),
                    {plot.position.x - 14.0f, y + 6.5f},
                    {Face::Text, 19.0f, style.off, Align::Right});
    }
}

//----------------------------------------------------------------

/// From zero to the value. At least a thin line, so that a small one shows too.
sf::FloatRect
barFor(const sf::FloatRect& plot, const MoneyPage::Scale& scale, const sf::FloatRect& column,
       int value)
{
    const float unit = plot.size.y / (static_cast<float>(scale.high) -
                                      static_cast<float>(scale.low));
    const float zero = plot.position.y + unit * static_cast<float>(scale.high);
    const float high = value == 0 ? 0.0f
                                  : std::max(2.5f, unit * std::abs(static_cast<float>(value)));
    const float wide = column.size.x * 0.72f;
    return {{column.getCenter().x - wide / 2.0f, value < 0 ? zero : zero - high}, {wide, high}};
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
SessionsPage::column(std::size_t session, std::size_t count)
{
    const float wide = std::min(widest, netPlot.size.x /
                                        static_cast<float>(std::max<std::size_t>(1, count)));
    const float bottom = betsPlot.position.y + betsPlot.size.y + 8.0f;
    return {{netPlot.position.x + wide * static_cast<float>(session), netPlot.position.y},
            {wide, bottom - netPlot.position.y}};
}

//----------------------------------------------------------------

std::string
SessionsPage::durationWords(long long seconds)
{
    const long long minutes = seconds / 60;
    if (minutes == 0) return "under 1 min";
    if (minutes < 60) return std::format("{} min", minutes);
    return std::format("{} h {:02} min", minutes / 60, minutes % 60);
}

//----------------------------------------------------------------

std::vector<std::string>
SessionsPage::tipAt(const SessionStory& story, sf::Vector2f point)
{
    for (std::size_t i = 0; i < story.sessions.size(); ++i)
    {
        if (!column(i, story.sessions.size()).contains(point)) continue;
        const SessionStory::Session& one = story.sessions[i];
        std::vector<std::string> lines
        {
            one.now ? "This Session" : one.day + ", " + one.time,
            (one.net < 0 ? "Lost " : "Won ") +
                Gen::MoneyUtils::toString(static_cast<Gen::Money>(std::abs(one.net))),
            times(one.bets, "bet"),
            durationWords(one.seconds)
        };
        if (one.net == 0) lines[1] = "Even";
        return lines;
    }
    return {};
}

//----------------------------------------------------------------

void
SessionsPage::draw(Canvas& canvas, const TableStyle& style, const SessionStory& story,
                   bool house, std::optional<sf::Vector2f> mouse)
{
    drawFigures(canvas, style, story);
    drawCard(canvas, style, netCard, "Won or Lost in Each Session",
             std::string(house ? "by the house; " : "") +
                 "the last ones with bets, the newest at the right");
    drawCard(canvas, style, betsCard, "Bets Made in Each Session", "");

    int least = 0, most = 0, bets = 0;
    for (const SessionStory::Session& one : story.sessions)
    {
        least = std::min(least, one.net);
        most  = std::max(most, one.net);
        bets  = std::max(bets, static_cast<int>(one.bets));
    }
    const MoneyPage::Scale netScale  = MoneyPage::scaleFor(least, most);
    const MoneyPage::Scale wanted    = MoneyPage::scaleFor(0, bets);
    // There is room for about half as many lines
    const MoneyPage::Scale betsScale{0, (wanted.high / wanted.step + 1) / 2 * 2 * wanted.step,
                                     wanted.step * 2};
    drawScale(canvas, style, netPlot,  netScale,  true);
    drawScale(canvas, style, betsPlot, betsScale, false);

    float       free = 0.0f;       ///< Where there is room for a day
    std::string day;
    for (std::size_t i = 0; i < story.sessions.size(); ++i)
    {
        const SessionStory::Session& one  = story.sessions[i];
        const sf::FloatRect          area = column(i, story.sessions.size());
        if (mouse && area.contains(*mouse))
        {
            canvas.box({area.position, {area.size.x, netPlot.size.y}}, style.emptyBar);
            canvas.box({{area.position.x, betsPlot.position.y}, {area.size.x, betsPlot.size.y}},
                       style.emptyBar);
        }
        const sf::FloatRect net = barFor(netPlot, netScale, area, one.net);
        canvas.box(net, toneOf(style, one.net), std::min(4.0f, net.size.y / 2.0f));
        drawColumn(canvas, barFor(betsPlot, betsScale, area, static_cast<int>(one.bets)),
                   style.pointOn);
        const std::string when = one.now ? "now" : one.day;
        const float       x    = area.getCenter().x;
        if (when != day && x >= free)
        {
            canvas.text(when, {x, daysY}, {Face::Text, 18.0f, style.off});
            free = x + daysApart;
        }
        day = when;
    }
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: MoneyPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/MoneyPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Seats.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr sf::FloatRect figures{body.position, {body.size.x, 158.0f}};
constexpr sf::FloatRect chart{{body.position.x, 264.0f}, {body.size.x, 764.0f}};
constexpr float ticksY   = 938.0f;             ///< Of the seven-outs
constexpr float labelsY  = 984.0f;
constexpr float nameStep = 27.0f;              ///< Between names, at least
constexpr float namesX   = 1718.0f;

constexpr sf::Color gridColor{44, 62, 122};
constexpr sf::Color otherLine{112, 128, 176};  ///< Of those who are not the subject

//----------------------------------------------------------------
//
// Along the chart. The first roll has a place before it, where everybody starts
// with nothing won or lost.
//
float
acrossAt(std::size_t done, std::size_t count)
{
    return MoneyPage::plot.position.x + MoneyPage::plot.size.x *
        static_cast<float>(done) / static_cast<float>(std::max<std::size_t>(1, count));
}

//----------------------------------------------------------------

float
heightAt(int net, const MoneyPage::Scale& scale)
{
    const double part = (static_cast<double>(net) - scale.low) /
                        (static_cast<double>(scale.high) - scale.low);
    return MoneyPage::plot.position.y +
           MoneyPage::plot.size.y * static_cast<float>(1.0 - part);
}

//----------------------------------------------------------------

/// What came before the first one on the line, for a moment on it
int
netBefore(const MoneyStory& story, const MoneyStory::Line& line, std::size_t at)
{
    return at > 0 && line.net[at - 1] ? *line.net[at - 1] : story.before;
}

//----------------------------------------------------------------
//
// With more rolls than there is room for, each bit of the width gets the lowest and
// the highest of its rolls, so no peak is lost.
//
std::vector<sf::Vector2f>
pathOf(const MoneyStory& story, const MoneyStory::Line& line, const MoneyPage::Scale& scale)
{
    const std::size_t count = line.net.size();
    const std::size_t each  = count / 800 + 1;
    std::vector<sf::Vector2f> path;
    for (std::size_t first = 0; first < count; first += each)
    {
        std::optional<std::size_t> low, high;
        for (std::size_t i = first; i < std::min(first + each, count); ++i)
        {
            if (!line.net[i]) continue;
            if (path.empty())
            {
                path.push_back({acrossAt(i, count),
                                heightAt(netBefore(story, line, i), scale)});
            }
            if (!low  || *line.net[i] <  *line.net[*low])  low  = i;
            if (!high || *line.net[i] >= *line.net[*high]) high = i;
        }
        if (!low || !high) continue;
        for (std::size_t i : {std::min(*low, *high), std::max(*low, *high)})
        {
            path.push_back({acrossAt(i + 1, count), heightAt(*line.net[i], scale)});
        }
    }
    // Where it is now, when that was neither
    if (count > 0 && line.net.back())
    {
        path.push_back({acrossAt(count, count), heightAt(*line.net.back(), scale)});
    }
    return path;
}

//----------------------------------------------------------------

const MoneyStory::Line*
subjectOf(const MoneyStory& story)
{
    const auto it = std::ranges::find(story.lines, true, &MoneyStory::Line::subject);
    return it == story.lines.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

/// "roll 102", or the day of a session
std::string
momentWords(const MoneyStory& story, std::size_t at)
{
    const MoneyStory::Moment& moment = story.moments[at];
    return story.byRoll ? "roll " + std::to_string(moment.roll) : moment.day;
}

//----------------------------------------------------------------

void
drawFigures(Canvas& canvas, const TableStyle& style, const MoneyStory& story,
            const BetResults& results, bool house)
{
    canvas.box(figures, style.countBox, 14.0f);
    canvas.frame(figures, style.gridLine, 2.0f, 14.0f);
    canvas.text(signedMoney(story.net), {370.0f, 176.0f},
                {Face::TextBold, 64.0f, toneOf(style, story.net), Align::Left});
    canvas.text(MoneyPage::balanceWords(story), {372.0f, 224.0f},
                {Face::Text, 20.0f, style.off, Align::Left});

    BetResult all;
    for (const BetResult& result : results.bets)
    {
        all.won  += result.won;
        all.lost += result.lost;
        all.bet  += result.bet;
        all.net  += result.net;
    }
    const auto figure = [&](float x, const std::string& number, const Gradient& color,
                            const std::string& words)
    {
        canvas.text(number, {x, 164.0f}, {Face::TextBold, 29.0f, color, Align::Left});
        canvas.text(words,  {x, 204.0f}, {Face::Text, 19.0f, style.off, Align::Left});
    };
    figure(860.0f, Gen::MoneyUtils::toString(all.bet), style.white,
           house ? "bet by the players" : "put on bets");
    const double back = all.bet == 0 ? 0.0
        : static_cast<double>(all.net) / static_cast<double>(static_cast<int>(all.bet));
    figure(1056.0f, (back > 0.0 ? "+" : "") + percent(back), toneOf(style, all.net),
           house ? "kept of that" : "return on that");
    figure(1240.0f, std::to_string(all.won) + " of " + std::to_string(all.decided()),
           style.white, "bets won");

    const MoneyStory::Line* line = subjectOf(story);
    if (!line) return;
    std::optional<std::size_t> high, low;
    for (std::size_t i = 0; i < line->net.size(); ++i)
    {
        if (!line->net[i]) continue;
        if (!high || *line->net[i] > *line->net[*high]) high = i;
        if (!low  || *line->net[i] < *line->net[*low])  low  = i;
    }
    if (!high || !low) return;
    figure(1474.0f, signedMoney(*line->net[*high]), toneOf(style, *line->net[*high]),
           "high, " + momentWords(story, *high));
    figure(1684.0f, signedMoney(*line->net[*low]), toneOf(style, *line->net[*low]),
           "low, " + momentWords(story, *low));
}

//----------------------------------------------------------------

void
drawGrid(Canvas& canvas, const TableStyle& style, const MoneyStory& story,
         const MoneyPage::Scale& scale)
{
    const sf::FloatRect& plot = MoneyPage::plot;
    for (int net = scale.low; net <= scale.high; net += scale.step)
    {
        const float y = heightAt(net, scale);
        canvas.box({{plot.position.x, y - 1.0f}, {plot.size.x, net == 0 ? 2.0f : 1.6f}},
                   net == 0 ? style.off : Gradient{gridColor});
        canvas.text(signedMoney(net), {plot.position.x - 14.0f, y + 6.5f},
                    {Face::Text, 19.0f, style.off, Align::Right});
    }

    const std::size_t count = story.moments.size();
    const TextLook    look{Face::Text, 19.0f, style.off, Align::Center};
    if (!story.byRoll)
    {
        // The days at both ends say enough, as sessions are not evenly apart
        if (count > 1)
        {
            canvas.text(story.moments.front().day, {acrossAt(1, count), labelsY}, look);
        }
        canvas.text(story.moments.back().day, {acrossAt(count, count), labelsY}, look);
        return;
    }
    const std::size_t step = MoneyPage::rollStep(count);
    const sf::Color   tick = style.lose.at(0.5f);
    for (std::size_t i = 0; i < count; ++i)
    {
        const MoneyStory::Moment& moment = story.moments[i];
        const float x = acrossAt(i + 1, count);
        if (moment.sevenOut) canvas.line({{x, ticksY}, {x, ticksY + 14.0f}}, 3.0f, tick);
        if (moment.roll % step == 0) canvas.text(std::to_string(moment.roll), {x, labelsY}, look);
    }
    canvas.text("Roll", {plot.position.x - 14.0f, labelsY},
                {Face::Text, 19.0f, style.off, Align::Right});
    canvas.text("seven-outs", {namesX - 8.0f, ticksY + 13.0f},
                {Face::Text, 18.0f, style.lose, Align::Left});
}

//----------------------------------------------------------------
//
// At the ends of the lines, and moved apart where those are close together.
//
void
drawNames(Canvas& canvas, const TableStyle& style, const ShownTable& table,
          const MoneyStory& story, const MoneyPage::Scale& scale, bool house)
{
    struct Name { const MoneyStory::Line* line; float y; };
    std::vector<Name> names;
    for (const MoneyStory::Line& line : story.lines)
    {
        if (!line.net.empty() && line.net.back())
        {
            names.push_back({&line, heightAt(*line.net.back(), scale)});
        }
    }
    std::ranges::sort(names, {}, &Name::y);
    for (std::size_t i = 1; i < names.size(); ++i)
    {
        names[i].y = std::max(names[i].y, names[i - 1].y + nameStep);
    }
    float lowest = MoneyPage::plot.position.y + MoneyPage::plot.size.y;
    for (auto name = names.rbegin(); name != names.rend(); ++name)
    {
        name->y = std::min(name->y, lowest);
        lowest  = name->y - nameStep;
    }
    for (const Name& name : names)
    {
        const auto        seat  = seatOf(table, name.line->id);
        const std::string words = seat ? table.seats[*seat]->name
                                       : house && name.line->subject ? "The Table" : "";
        if (words.empty()) continue;
        const TextLook look{name.line->subject ? Face::TextBold : Face::Text, 20.0f,
                            name.line->subject ? style.white : style.off, Align::Left};
        canvas.disc({namesX, name.y}, 7.0f, seat ? style.seats[*seat] : style.pointOn);
        canvas.text(canvas.cutToFit(words, look, chart.position.x + chart.size.x - namesX - 28.0f),
                    {namesX + 15.0f, name.y + 7.0f}, look);
    }
}

} // namespace

//----------------------------------------------------------------

MoneyPage::Scale
MoneyPage::scaleFor(int least, int most)
{
    const double low  = std::min(0, least);
    const double high = std::max(0, most);
    const double want = std::max(10.0, high - low) / 7.0;
    const double ten  = std::pow(10.0, std::floor(std::log10(want)));
    double step = 10.0 * ten;
    for (double by : {5.0, 2.5, 2.0, 1.0})
    {
        // Only whole dollars
        if (by * ten >= want && std::floor(by * ten) == by * ten) step = by * ten;
    }
    return {.low  = static_cast<int>(std::floor(low  / step) * step),
            .high = static_cast<int>(std::max(1.0, std::ceil(high / step)) * step),
            .step = static_cast<int>(step)};
}

//----------------------------------------------------------------

std::size_t
MoneyPage::rollStep(std::size_t count)
{
    std::size_t step = 1;
    for (std::size_t ten = 1; ; ten *= 10)
    {
        for (std::size_t by : {1, 2, 5})
        {
            step = by * ten;
            if (count / step <= 12) return step;
        }
    }
}

//----------------------------------------------------------------

std::optional<std::size_t>
MoneyPage::momentAt(const MoneyStory& story, sf::Vector2f point)
{
    if (story.moments.empty() || !plot.contains(point)) return std::nullopt;
    const auto  count = static_cast<float>(story.moments.size());
    const float done  = std::round((point.x - plot.position.x) / plot.size.x * count);
    return static_cast<std::size_t>(std::clamp(done, 1.0f, count)) - 1;
}

//----------------------------------------------------------------

std::string
MoneyPage::balanceWords(const MoneyStory& story)
{
    std::string words;
    if (story.start)  words += "started with " + Gen::MoneyUtils::toString(*story.start) + ", ";
    if (story.added)  words += Gen::MoneyUtils::toString(story.added) + " added, ";
    return words + "now " + Gen::MoneyUtils::toString(story.now);
}

//----------------------------------------------------------------

std::vector<std::string>
MoneyPage::tipAt(const MoneyStory& story, sf::Vector2f point)
{
    const auto              at   = momentAt(story, point);
    const MoneyStory::Line* line = subjectOf(story);
    if (!at || !line) return {};

    const MoneyStory::Moment& moment = story.moments[*at];
    std::vector<std::string>  lines;
    if (story.byRoll)
    {
        lines.push_back("Roll " + std::to_string(moment.roll) + ": " +
                        std::to_string(moment.total));
        lines.push_back(moment.sevenOut   ? "Seven-out, the point was " +
                                            std::to_string(moment.point) :
                        moment.point == 0 ? "Come out roll" :
                                            "The point was " + std::to_string(moment.point));
    }
    else lines.push_back(moment.day == "today" ? "Today's Session" : "Session of " + moment.day);
    if (!line->net[*at])
    {
        lines.push_back("Not at the table");
        return lines;
    }
    const int net = *line->net[*at];
    lines.push_back((story.byRoll ? "This roll " : "This session ") +
                    signedMoney(net - netBefore(story, *line, *at)));
    lines.push_back("So far " + signedMoney(net));
    return lines;
}

//----------------------------------------------------------------

void
MoneyPage::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                MoneyStory story, const BetResults& results, bool house, bool others,
                std::optional<sf::Vector2f> mouse)
{
    // Without them the scale fits the one line, however little it moves
    if (!others) std::erase_if(story.lines, [](const auto& line) { return !line.subject; });
    drawFigures(canvas, style, story, results, house);
    drawCard(canvas, style, chart, "Won or Lost So Far",
             !story.byRoll ? "after each session, the last " +
                             std::to_string(story.moments.size()) :
             !others       ? "after each roll" :
             house         ? "after each roll; the gray lines are the players" :
                             "after each roll; the gray lines are the other players");
    if (story.byRoll)
    {
        drawButton(canvas, style, othersArea, house ? "Players" : "Other Players", others,
                   mouse && othersArea.contains(*mouse));
    }
    if (story.moments.empty()) return;

    int least = 0, most = 0;
    for (const MoneyStory::Line& line : story.lines)
    {
        for (const std::optional<int>& net : line.net)
        {
            least = std::min(least, net.value_or(0));
            most  = std::max(most,  net.value_or(0));
        }
    }
    least = std::min(least, story.before);
    most  = std::max(most,  story.before);
    const Scale scale = scaleFor(least, most);
    drawGrid(canvas, style, story, scale);

    const auto at = mouse ? momentAt(story, *mouse) : std::nullopt;
    const float x = at ? acrossAt(*at + 1, story.moments.size()) : 0.0f;
    if (at)
    {
        canvas.line({{x, plot.position.y}, {x, plot.position.y + plot.size.y}}, 2.0f,
                    style.gold.at(0.5f));
    }

    const MoneyStory::Line* subject = subjectOf(story);
    for (const MoneyStory::Line& line : story.lines)
    {
        if (!line.subject) canvas.line(pathOf(story, line, scale), 1.6f, otherLine);
    }
    if (subject)
    {
        const auto      seat  = seatOf(table, subject->id);
        const Gradient& color = seat ? style.seats[*seat] : style.pointOn;
        canvas.line(pathOf(story, *subject, scale), 4.0f, color.at(0.5f));
        if (at && subject->net[*at])
        {
            const sf::Vector2f dot{x, heightAt(*subject->net[*at], scale)};
            canvas.disc(dot, 9.0f, style.white);
            canvas.disc(dot, 6.5f, color);
        }
    }
    if (story.byRoll) drawNames(canvas, style, table, story, scale, house);
}

//----------------------------------------------------------------

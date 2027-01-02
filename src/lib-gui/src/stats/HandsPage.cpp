//----------------------------------------------------------------
//
// File: HandsPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/HandsPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <format>
#include <string>

using namespace Gui;
using namespace Gui::StatsParts;
using Kind = HandPart::Kind;

namespace {

constexpr float top      = 660.0f;
constexpr float rowHigh  = 35.5f;
constexpr float left     = 452.0f;    ///< Of the pucks and bars
constexpr float right    = 1600.0f;
constexpr float textEnd  = 1862.0f;
constexpr float puckWide = 29.0f;
constexpr float barHigh  = 19.0f;
constexpr double handRolls = 8.5255;  ///< On average, for fair dice

// The come out rolls
constexpr sf::FloatRect flowCard{body.position, {body.size.x, 490.0f}};
constexpr float flowTop    = 158.0f;
constexpr float flowBottom = 562.0f;
constexpr float nodeWide   = 16.0f;
constexpr float startX     = 392.0f;
constexpr float middleX    = 870.0f;
constexpr float endX       = 1450.0f;
constexpr float leastHigh  = 26.0f;   ///< For the words beside it
constexpr float gap        = 7.0f;

constexpr std::array<unsigned, 6> points{4, 5, 6, 8, 9, 10};
constexpr sf::Color wonBand {70, 190, 120, 130};
constexpr sf::Color lostBand{210, 90, 95, 120};
constexpr sf::Color pointBand{84, 116, 225, 120};

//----------------------------------------------------------------

float
middleOf(std::size_t row)
{
    return top + rowHigh * (static_cast<float>(row) + 0.5f);
}

//----------------------------------------------------------------

std::size_t
milestones(const Hand& hand)
{
    return static_cast<std::size_t>(
        std::ranges::count_if(hand.parts, &HandPart::isMilestone));
}

//----------------------------------------------------------------

struct Widths { float puck; float roll; };

/// So that the hand that needs the most room fits
Widths
widthsFor(const std::vector<Hand>& hands)
{
    const std::size_t count = hands.size();
    constexpr float room  = right - left;
    constexpr float least = 4.0f;
    Widths wide{puckWide, puckWide};
    for (std::size_t i = 0; i < count; ++i)
    {
        const float pucks = static_cast<float>(milestones(hands[i]));
        const float rolls = static_cast<float>(hands[i].rolls) - pucks;
        if (pucks > 0.0f) wide.puck = std::min(wide.puck, (room - least * rolls) / pucks);
    }
    for (std::size_t i = 0; i < count; ++i)
    {
        const float pucks = static_cast<float>(milestones(hands[i]));
        const float rolls = static_cast<float>(hands[i].rolls) - pucks;
        if (rolls > 0.0f) wide.roll = std::min(wide.roll, (room - wide.puck * pucks) / rolls);
    }
    return wide;
}

//----------------------------------------------------------------

void
drawPuck(Canvas& canvas, const TableStyle& style, sf::Vector2f center, Kind kind,
         const std::string& words)
{
    const Gradient  black{sf::Color{8, 8, 8}};
    const Gradient& fill = kind == Kind::Point ? style.point :
                           kind == Kind::Made  ? style.gold  : style.sevenOut;
    constexpr float radius = puckWide / 2.0f - 1.0f;
    canvas.disc(center, radius, fill);
    canvas.ring(center, radius, style.white, 1.5f);
    if (!words.empty())
    {
        canvas.text(words, center + sf::Vector2f{0.0f, 5.5f}, {Face::TextBold, 16.0f, black});
    }
}

//----------------------------------------------------------------

void
drawDots(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
         std::size_t count)
{
    const float step = area.size.x / static_cast<float>(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        canvas.disc({area.position.x + step * (static_cast<float>(i) + 0.5f),
                     area.getCenter().y}, std::min(4.0f, step * 0.4f), style.off);
    }
}

//----------------------------------------------------------------

void
drawBar(Canvas& canvas, const TableStyle& style, const sf::FloatRect& area,
        const std::string& words)
{
    const sf::FloatRect bar{{area.position.x + 1.0f, area.getCenter().y - barHigh / 2.0f},
                            {area.size.x - 2.0f, barHigh}};
    const TextLook look{Face::TextBold, 15.0f, style.white};
    canvas.box(bar, style.pointOn, 6.0f);
    if (canvas.textWidth(words, look) > bar.size.x) return;
    canvas.text(words, bar.getCenter() + sf::Vector2f{0.0f, 5.5f}, look);
}

//----------------------------------------------------------------

/// The roll counts of the nodes in the middle, in their order
std::array<unsigned, HandsPage::Flow::outcomes>
countsOf(const ShownDice& dice)
{
    std::array<unsigned, HandsPage::Flow::outcomes> counts{};
    counts.front() = dice.naturals;
    counts.back()  = dice.craps;
    for (std::size_t i = 0; i < points.size(); ++i) counts[i + 1] = dice.points[points[i]].set;
    return counts;
}

//----------------------------------------------------------------

double
part(unsigned some, unsigned all)
{
    return all == 0 ? 0.0 : static_cast<double>(some) / all;
}

std::string
whole(double share)
{
    return std::format("{:.0f}%", 100.0 * share);
}

//----------------------------------------------------------------

void
drawLegend(Canvas& canvas, const TableStyle& style)
{
    const TextLook look{Face::Text, 18.0f, style.white, Align::Left};
    const float    y = HandsPage::handsCard.position.y + HandsPage::handsCard.size.y - 24.0f;
    float x = HandsPage::handsCard.position.x + 28.0f;
    const auto words = [&](float wide, const std::string& text)
    {
        x += wide + 9.0f;
        canvas.text(text, {x, y + 6.5f}, look);
        x += canvas.textWidth(text, look) + 34.0f;
    };
    drawPuck(canvas, style, {x + 14.5f, y}, Kind::Point, "");
    words(puckWide, "Point set");
    drawPuck(canvas, style, {x + 14.5f, y}, Kind::Made, "");
    words(puckWide, "Point made");
    drawPuck(canvas, style, {x + 14.5f, y}, Kind::SevenOut, "");
    words(puckWide, "Seven out");
    drawBar(canvas, style, {{x, y - 13.0f}, {40.0f, 26.0f}}, "3");
    words(40.0f, "Rolls with the point on");
    drawDots(canvas, style, {{x, y - 13.0f}, {12.0f, 26.0f}}, 1);
    words(12.0f, "Come out, no point");
    canvas.crown({x + 11.0f, y}, 22.0f, style.gold);
    words(22.0f, "Longest hand");
}

//----------------------------------------------------------------

void
drawFlow(Canvas& canvas, const TableStyle& style, const ShownDice& dice)
{
    const HandsPage::Flow flow   = HandsPage::flowOf(dice);
    const auto            counts = countsOf(dice);
    const auto highOf = [&](unsigned count) { return flow.unit * static_cast<float>(count); };

    const float startRight  = startX + nodeWide;
    const float middleRight = middleX + nodeWide;
    float from   = flow.start.position.y;
    float toMade = flow.made.position.y;
    float toLost = flow.lost.position.y;
    for (std::size_t i = 0; i < counts.size(); ++i)
    {
        const bool  natural = i == 0;
        const bool  craps   = i + 1 == counts.size();
        const float high    = highOf(counts[i]);
        const sf::FloatRect& node = flow.middle[i];
        canvas.band({startRight, from}, high, node.position, high,
                    natural ? wonBand : craps ? lostBand : pointBand);
        from += high;
        if (!natural && !craps)
        {
            const ShownDice::Point& point = dice.points[points[i - 1]];
            const float made = highOf(point.made), lost = highOf(point.lost);
            canvas.band({middleRight, node.position.y}, made, {endX, toMade}, made, wonBand);
            canvas.band({middleRight, node.position.y + made}, lost, {endX, toLost}, lost,
                        lostBand);
            toMade += made;
            toLost += lost;
        }
        if (high > 0.0f)
        {
            canvas.box(node, natural ? style.win : craps ? style.lose : style.gold);
        }
        const float       middle = node.getCenter().y;
        const std::string name   = natural ? "Naturals, 7 and 11" :
                                   craps   ? "Craps, 2, 3 and 12" :
                                             "Point " + std::to_string(points[i - 1]);
        canvas.text(name + "   " + std::to_string(counts[i]), {middleX - 14.0f, middle + 7.5f},
                    {Face::TextBold, 21.0f, style.white, Align::Right});
        if (natural || craps)
        {
            const TextLook    look{Face::TextBold, 21.0f, style.white, Align::Left};
            const std::string now = whole(part(counts[i], dice.comeOuts));
            canvas.text(now, {middleRight + 14.0f, middle + 7.5f}, look);
            canvas.text(whole(natural ? 8.0 / 36.0 : 4.0 / 36.0) + " for fair dice",
                        {middleRight + 28.0f + canvas.textWidth(now, look), middle + 7.5f},
                        {Face::Text, 20.0f, style.off, Align::Left});
        }
    }
    canvas.box(flow.start, style.pointOn);

    unsigned lost = 0;
    for (unsigned number : points) lost += dice.points[number].lost;
    const auto end = [&](const sf::FloatRect& node, const std::string& name, unsigned count,
                         double fair, const Gradient& color)
    {
        if (count > 0) canvas.box(node, color);
        const float    x      = endX + nodeWide + 18.0f;
        const float    middle = node.getCenter().y;
        const TextLook bold{Face::TextBold, 21.0f, style.white, Align::Left};
        canvas.text(name + "   " + std::to_string(count), {x, middle - 5.0f},
                    {Face::TextBold, 27.0f, style.white, Align::Left});
        const std::string now = whole(part(count, dice.made + lost));
        canvas.text(now, {x, middle + 25.0f}, bold);
        canvas.text(whole(fair) + " for fair dice",
                    {x + canvas.textWidth(now, bold) + 14.0f, middle + 25.0f},
                    {Face::Text, 20.0f, style.off, Align::Left});
    };
    end(flow.made, "Points made", dice.made, 201.0 / 495.0, style.win);
    end(flow.lost, "Seven outs", lost, 294.0 / 495.0, style.lose);
}

} // namespace

//----------------------------------------------------------------
//
// A node is as high as its rolls, but takes the room of its words when that is more.
//
HandsPage::Flow
HandsPage::flowOf(const ShownDice& dice)
{
    const auto  counts = countsOf(dice);
    const float gaps   = gap * static_cast<float>(counts.size() - 1);
    const auto  needed = [&](float unit)
    {
        float sum = gaps;
        for (unsigned count : counts) sum += std::max(leastHigh, unit * static_cast<float>(count));
        return sum;
    };
    float low = 0.0f, high = flowBottom - flowTop;
    for (int i = 0; i < 40; ++i)
    {
        const float half = (low + high) / 2.0f;
        (needed(half) > flowBottom - flowTop ? high : low) = half;
    }

    Flow flow;
    flow.unit = low;
    float    y     = flowTop;
    unsigned total = 0;
    unsigned lost  = 0;
    for (unsigned number : points) lost += dice.points[number].lost;
    for (std::size_t i = 0; i < counts.size(); ++i)
    {
        const float node = flow.unit * static_cast<float>(counts[i]);
        const float room = std::max(leastHigh, node);
        flow.middle[i] = {{middleX, y + (room - node) / 2.0f}, {nodeWide, node}};
        y     += room + gap;
        total += counts[i];
    }
    const float center = (flowTop + flowBottom) / 2.0f;
    const float all    = flow.unit * static_cast<float>(total);
    flow.start = {{startX, center - all / 2.0f}, {nodeWide, all}};
    const float made  = flow.unit * static_cast<float>(dice.made);
    const float gone  = flow.unit * static_cast<float>(lost);
    const float apart = std::max(80.0f - (made + gone) / 2.0f, 40.0f);
    const float first = center - (made + gone + apart) / 2.0f;
    flow.made = {{endX, first}, {nodeWide, made}};
    flow.lost = {{endX, first + made + apart}, {nodeWide, gone}};
    return flow;
}

//----------------------------------------------------------------

std::size_t
HandsPage::lastFirst(const std::vector<Hand>& hands)
{
    return hands.size() > rows ? hands.size() - rows : 0;
}

//----------------------------------------------------------------

std::vector<HandsPage::Mark>
HandsPage::marks(const std::vector<Hand>& hands, std::size_t first)
{
    first = std::min(first, lastFirst(hands));
    const std::size_t count = std::min(rows, hands.size());
    const Widths      wide  = widthsFor(hands);

    std::vector<Mark> all;
    for (std::size_t row = 0; row < count; ++row)
    {
        const std::vector<HandPart>& parts = hands[first + row].parts;
        float x = left;
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            const float w = parts[i].isMilestone() ? wide.puck
                          : wide.roll * static_cast<float>(parts[i].rolls.size());
            all.push_back({first + row, i,
                           {{x, middleOf(row) - puckWide / 2.0f}, {w, puckWide}}});
            x += w;
        }
    }
    return all;
}

//----------------------------------------------------------------

std::optional<HandPart>
HandsPage::partAt(const ShownTable& table, std::size_t first, sf::Vector2f point)
{
    const std::vector<Hand> hands = handsOf(table);
    for (const Mark& mark : marks(hands, first))
    {
        if (mark.area.contains(point)) return hands[mark.hand].parts[mark.part];
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::vector<std::string>
HandsPage::tipAt(const ShownDice& dice, sf::Vector2f point)
{
    const Flow flow   = flowOf(dice);
    const auto counts = countsOf(dice);
    for (std::size_t i = 0; i < counts.size(); ++i)
    {
        const sf::FloatRect& node = flow.middle[i];
        const float          high = std::max(leastHigh, node.size.y);
        const sf::FloatRect  area{{middleX - 230.0f, node.getCenter().y - high / 2.0f},
                                  {230.0f + nodeWide + 6.0f, high}};
        if (!area.contains(point)) continue;
        const bool   natural = i == 0;
        const bool   craps   = i + 1 == counts.size();
        const double fair    = natural ? 8.0 / 36.0 : craps ? 4.0 / 36.0
                                       : waysToRoll(points[i - 1]) / 36.0;
        std::vector<std::string> lines
        {
            natural ? "Naturals" : craps ? "Craps" : "Point " + std::to_string(points[i - 1]),
            std::format("{} of {}, {}", counts[i], times(dice.comeOuts, "come out roll"),
                        percent(counts[i], dice.comeOuts)),
            "Expected " + percent(fair)
        };
        if (!natural && !craps)
        {
            const unsigned          number  = points[i - 1];
            const ShownDice::Point& one     = dice.points[number];
            const unsigned          decided = one.made + one.lost;
            const double            ways    = waysToRoll(number);
            lines.push_back(std::format("Made {} of {}, {}", one.made, decided,
                                        percent(one.made, decided)));
            lines.push_back("Expected " + percent(ways / (ways + 6.0)));
        }
        return lines;
    }
    return {};
}

//----------------------------------------------------------------

void
HandsPage::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                const ShownDice& dice, bool inPlay, std::size_t first)
{
    drawCard(canvas, style, flowCard, "What Happened to Every Come Out Roll",
             std::to_string(dice.comeOuts) + " of them, left to right");
    drawFlow(canvas, style, dice);

    const std::vector<Hand> hands = inPlay ? handsOf(table) : std::vector<Hand>{};
    first = std::min(first, lastFirst(hands));
    const std::size_t shown = std::min(rows, hands.size());
    std::string about = dice.hands == 0 ? "" : std::format(
        "{:.1f} rolls for each hand, {:.1f} for fair dice",
        part(dice.rolls, dice.hands), handRolls);
    if (hands.size() > rows)
    {
        about += std::format("{}hands {} to {} of {}, the wheel moves them",
                             about.empty() ? "" : "; ", first + 1, first + shown, hands.size());
    }
    drawCard(canvas, style, handsCard, "Shooter Hands", about);
    if (!inPlay)
    {
        canvas.text("The hands are only known for the table in play.", handsCard.getCenter(),
                    {Face::Text, 22.0f, style.white});
        return;
    }
    drawLegend(canvas, style);

    const auto longest = longestHand(hands);
    const bool going   = !hands.empty() && !hands.front().isOver;
    for (std::size_t row = 0; row < shown; ++row)
    {
        const std::size_t at   = first + row;
        const Hand&       hand = hands[at];
        const float       y    = middleOf(row);
        if (row % 2 == 0)
        {
            canvas.box({{handsCard.position.x + 12.0f, y - rowHigh / 2.0f},
                        {handsCard.size.x - 24.0f, rowHigh}}, style.emptyBar, 5.0f);
        }
        canvas.text(hand.isOver ? std::to_string(at + (going ? 0 : 1)) : "Now",
                    {398.0f, y + 7.0f},
                    {hand.isOver ? Face::Text : Face::TextBold, 20.0f,
                     hand.isOver ? style.white : style.gold});
        const std::string rolls = std::to_string(hand.rolls) + (hand.isCut ? "+" : "") +
                                  (hand.rolls == 1 ? " roll, " : " rolls, ") +
                                  std::to_string(hand.made) + " made";
        const TextLook look{Face::Text, 20.0f, style.white, Align::Right};
        canvas.text(rolls, {textEnd, y + 7.0f}, look);
        if (longest == at)
        {
            canvas.crown({textEnd - canvas.textWidth(rolls, look) - 24.0f, y}, 26.0f,
                         style.gold);
        }
    }

    for (const Mark& mark : marks(hands, first))
    {
        const HandPart& piece = hands[mark.hand].parts[mark.part];
        const ShownRoll last  = piece.rolls.back();
        switch (piece.kind)
        {
            case Kind::ComeOut:
                drawDots(canvas, style, mark.area, piece.rolls.size());
                break;
            case Kind::PointOn:
                drawBar(canvas, style, mark.area, std::to_string(piece.rolls.size()));
                break;
            case Kind::Point:
            case Kind::Made:
            case Kind::SevenOut:
                drawPuck(canvas, style, mark.area.getCenter(), piece.kind,
                         std::to_string(last.die1 + last.die2));
                break;
        }
    }
}

//----------------------------------------------------------------

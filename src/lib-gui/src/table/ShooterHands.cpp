//----------------------------------------------------------------
//
// File: ShooterHands.cpp
//
//----------------------------------------------------------------

#include <gui/table/ShooterHands.h>
#include <algorithm>
#include <string>

using namespace Gui;
using Kind = HandPart::Kind;

namespace {

constexpr float top      = 50.0f;
constexpr float rowHigh  = 35.0f;
constexpr float left     = 76.0f;    ///< Of the pucks and bars
constexpr float right    = 900.0f;
constexpr float edge     = 12.0f;
constexpr float puckWide = 26.0f;
constexpr float barHigh  = 17.0f;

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
widthsFor(const std::vector<Hand>& hands, std::size_t count)
{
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

void
drawLegend(Canvas& canvas, const TableStyle& style)
{
    const TextLook look{Face::Text, 16.0f, style.white, Align::Left};
    const float    y = ShooterHands::size.y - 24.0f;
    canvas.box({{edge, y - 24.0f}, {ShooterHands::size.x - 2.0f * edge, 1.5f}}, style.off);

    float x = 24.0f;
    const auto words = [&](float wide, const std::string& text)
    {
        x += wide + 8.0f;
        canvas.text(text, {x, y + 5.5f}, look);
        x += canvas.textWidth(text, look) + 19.0f;
    };
    drawPuck(canvas, style, {x + 13.0f, y}, Kind::Point, "");
    words(puckWide, "Point established");
    drawPuck(canvas, style, {x + 13.0f, y}, Kind::Made, "");
    words(puckWide, "Point made");
    drawPuck(canvas, style, {x + 13.0f, y}, Kind::SevenOut, "");
    words(puckWide, "Seven out");
    drawBar(canvas, style, {{x, y - 13.0f}, {36.0f, 26.0f}}, "3");
    words(36.0f, "Rolls with the point on");
    drawDots(canvas, style, {{x, y - 13.0f}, {12.0f, 26.0f}}, 1);
    words(12.0f, "Come out, no point");
    canvas.crown({x + 10.0f, y}, 20.0f, style.gold);
    words(20.0f, "Longest hand");
}

} // namespace

//----------------------------------------------------------------

std::vector<ShooterHands::Mark>
ShooterHands::marks(const std::vector<Hand>& hands)
{
    const std::size_t count = std::min(rows, hands.size());
    const Widths      wide  = widthsFor(hands, count);

    std::vector<Mark> all;
    for (std::size_t row = 0; row < count; ++row)
    {
        const std::vector<HandPart>& parts = hands[row].parts;
        float x = left;
        for (std::size_t i = 0; i < parts.size(); ++i)
        {
            const float w = parts[i].isMilestone() ? wide.puck
                          : wide.roll * static_cast<float>(parts[i].rolls.size());
            all.push_back({row, i, {{x, middleOf(row) - puckWide / 2.0f}, {w, puckWide}}});
            x += w;
        }
    }
    return all;
}

//----------------------------------------------------------------

std::optional<HandPart>
ShooterHands::partAt(const ShownTable& table, sf::Vector2f point)
{
    const std::vector<Hand> hands = handsOf(table);
    for (const Mark& mark : marks(hands))
    {
        if (mark.area.contains(point)) return hands[mark.hand].parts[mark.part];
    }
    return std::nullopt;
}

//----------------------------------------------------------------

void
ShooterHands::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    std::vector<Hand> hands = handsOf(table);
    if (hands.size() > rows) hands.resize(rows);  // The crown goes to one that shows
    drawLegend(canvas, style);
    if (hands.empty())
    {
        canvas.text("No rolls yet", {24.0f, middleOf(0) + 6.0f},
                    {Face::Text, 18.0f, style.white, Align::Left});
        return;
    }

    const auto  longest = longestHand(hands);
    std::size_t number  = 0;
    for (std::size_t row = 0; row < hands.size(); ++row)
    {
        const Hand& hand = hands[row];
        const float y    = middleOf(row);
        if (row % 2 == 0)
        {
            canvas.box({{edge, y - rowHigh / 2.0f}, {size.x - 2.0f * edge, rowHigh}},
                       style.countBox);
        }
        canvas.text(hand.isOver ? std::to_string(++number) : "Now", {42.0f, y + 6.0f},
                    {hand.isOver ? Face::Text : Face::TextBold, 18.0f,
                     hand.isOver ? style.white : style.gold});
        const std::string rolls = std::to_string(hand.rolls) + (hand.isCut ? "+" : "") +
                                  (hand.rolls == 1 ? " roll, " : " rolls, ") +
                                  std::to_string(hand.made) + " made";
        const TextLook look{Face::Text, 18.0f, style.white, Align::Right};
        canvas.text(rolls, {size.x - 24.0f, y + 6.0f}, look);
        if (longest == row)
        {
            canvas.crown({size.x - 24.0f - canvas.textWidth(rolls, look) - 22.0f, y},
                         24.0f, style.gold);
        }
    }

    for (const Mark& mark : marks(hands))
    {
        const HandPart& part = hands[mark.hand].parts[mark.part];
        const ShownRoll last = part.rolls.back();
        switch (part.kind)
        {
            case Kind::ComeOut:
                drawDots(canvas, style, mark.area, part.rolls.size());
                break;
            case Kind::PointOn:
                drawBar(canvas, style, mark.area, std::to_string(part.rolls.size()));
                break;
            case Kind::Point:
            case Kind::Made:
            case Kind::SevenOut:
                drawPuck(canvas, style, mark.area.getCenter(), part.kind,
                         std::to_string(last.die1 + last.die2));
                break;
        }
    }
}

//----------------------------------------------------------------

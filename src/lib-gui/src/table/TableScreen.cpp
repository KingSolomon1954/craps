//----------------------------------------------------------------
//
// File: TableScreen.cpp
//
//----------------------------------------------------------------

#include <gui/table/TableScreen.h>
#include <gui/draw/Die.h>
#include <gui/table/Bets.h>
#include <gui/table/HousePanel.h>
#include <gui/table/PointPanel.h>
#include <gui/table/RollHistory.h>
#include <gui/table/Seats.h>
#include <gui/table/Words.h>
#include <array>
#include <string>
#include <vector>

using namespace Gui;

namespace {

constexpr float gridLine = 2.5f;
constexpr float feltRight = TableLayout::felt.position.x + TableLayout::felt.size.x;
constexpr float propsWidth = feltRight - TableLayout::propsLeft;

} // namespace

//----------------------------------------------------------------

TableScreen::TableScreen(const TableStyle& style)
    : style_(style)
{
}

//----------------------------------------------------------------

void
TableScreen::draw(Canvas& canvas, const ShownTable& table) const
{
    drawBars(canvas, table);
    drawRail(canvas);
    drawRollHistory(canvas, style_, table);
    drawPointPanel(canvas, style_, table);
    drawHousePanel(canvas, style_, table);
    drawSeats(canvas, style_, table);
    drawFelt(canvas);
    drawNumbers(canvas, table.point);
    drawLines(canvas);
    drawField(canvas, table);
    drawHardways(canvas);
    drawOneRolls(canvas);
    drawProgressive(canvas, table);
    drawBets(canvas, style_, layout_, table);
}

//----------------------------------------------------------------
//
// The table's name and limits, and room for the menus.
// At the bottom, room for the chips and the roll button.
//
void
TableScreen::drawBars(Canvas& canvas, const ShownTable& table) const
{
    const float width = TableLayout::screen.x;
    const sf::FloatRect history{{0.0f,  46.0f}, {width,  44.0f}};
    const sf::FloatRect strip  {{0.0f, 980.0f}, {width, 100.0f}};
    canvas.box({{0.0f, 0.0f}, {width, 46.0f}}, style_.bar);
    canvas.frame(history, style_.gold, 2.0f);
    canvas.box(strip, style_.bar);
    canvas.frame(strip, style_.gold, 2.0f);
    if (table.name.empty()) return;  // Nothing to show yet

    const TextLook name{Face::Heading, 30.0f, style_.gold};
    canvas.title(canvas.cutToFit(table.name, name, 560.0f),
                 {width / 2.0f, 34.0f}, name);
    canvas.text(limits(table), {width - 30.0f, 31.0f},
                {Face::Text, 20.0f, style_.white, Align::Right});
}

//----------------------------------------------------------------

void
TableScreen::drawRail(Canvas& canvas) const
{
    const sf::FloatRect rail{{  8.0f,  96.0f}, {1904.0f, 878.0f}};
    const sf::FloatRect edge{{118.0f, 180.0f}, {1684.0f, 676.0f}};
    canvas.box(rail, style_.rail, 46.0f);
    canvas.frame(rail, style_.gold, 5.0f, 46.0f);
    canvas.box(edge, style_.feltTitle, 6.0f);
    canvas.frame(edge, style_.gold, 5.0f, 6.0f);
}

//----------------------------------------------------------------
//
// All the cells share one light, so the felt is one piece with the grid
// drawn over it.
//
void
TableScreen::drawFelt(Canvas& canvas) const
{
    canvas.box(TableLayout::felt, style_.felt);
    for (const TableSpot& spot : layout_.spots())
    {
        canvas.frame(spot.area, style_.white, gridLine);
    }
}

//----------------------------------------------------------------

void
TableScreen::titleCell(Canvas& canvas, const sf::FloatRect& area,
                       const std::string& words) const
{
    canvas.box(area, style_.feltTitle);
    canvas.frame(area, style_.white, gridLine);
    if (words.empty()) return;
    canvas.title(words, area.getCenter() + sf::Vector2f{0.0f, 9.0f},
                 {Face::Heading, 24.0f, style_.gold});
}

//----------------------------------------------------------------
//
// The names of the rows, and the numbers between Don't Come and Come.
//
void
TableScreen::drawNumbers(Canvas& canvas, unsigned point) const
{
    struct Row { BetName bet; std::vector<std::string> words; };
    const std::array<Row, 5> rows
    {{
        { BetName::Lay,      {"LAY"} },
        { BetName::DontCome, {"DON’T", "COME"} },
        { BetName::Come,     {"COME"} },
        { BetName::Place,    {"PLACE"} },
        { BetName::Buy,      {"BUY"} }
    }};

    const float left = TableLayout::felt.position.x;
    const TextLook tag{Face::Heading, 20.0f, style_.gold};
    for (const Row& row : rows)
    {
        const sf::FloatRect first = layout_.find(row.bet, 4)->area;
        const sf::FloatRect cell{{left, first.position.y},
                                 {TableLayout::tagWidth, first.size.y}};
        titleCell(canvas, cell, "");
        const sf::Vector2f middle = cell.getCenter();
        float y = middle.y + 7.0f - 11.0f * static_cast<float>(row.words.size() - 1);
        for (const std::string& word : row.words)
        {
            canvas.text(word, {middle.x, y}, tag);
            y += 22.0f;
        }
    }

    const sf::FloatRect above = layout_.find(BetName::DontCome, 4)->area;
    const sf::FloatRect below = layout_.find(BetName::Come, 4)->area;
    const float top    = above.position.y + above.size.y;
    const float height = below.position.y - top;
    titleCell(canvas, {{left, top}, {TableLayout::tagWidth, height}}, "");
    for (unsigned number : TableLayout::numbers)
    {
        const sf::FloatRect column = layout_.find(BetName::Come, number)->area;
        titleCell(canvas, {{column.position.x, top}, {column.size.x, height}}, "");
        const std::string name = number == 6 ? "SIX" : number == 9 ? "NINE"
                                             : std::to_string(number);
        const bool isPoint = number == point;
        canvas.text(name, {column.getCenter().x - (isPoint ? 22.0f : 0.0f), top + 38.0f},
                    {Face::Heading, 36.0f, style_.gold});
        if (isPoint)
        {
            drawMarker(canvas, {column.position.x + column.size.x - 23.0f,
                                top + height / 2.0f}, true);
        }
    }
    if (point == 0)
    {
        drawMarker(canvas, {left + TableLayout::tagWidth / 2.0f,
                            top + height / 2.0f}, false);
    }
}

//----------------------------------------------------------------
//
// White on the point, or black in the empty box when there is none.
//
void
TableScreen::drawMarker(Canvas& canvas, sf::Vector2f center, bool on) const
{
    const Gradient black{sf::Color{24, 24, 24}};
    canvas.disc(center, 18.0f, on ? style_.white : black);
    canvas.ring(center, 18.0f, on ? black : style_.white, 3.0f);
    canvas.text(on ? "ON" : "OFF", center + sf::Vector2f{0.0f, 5.0f},
                {Face::TextBold, on ? 16.0f : 13.0f, on ? black : style_.white});
}

//----------------------------------------------------------------

void
TableScreen::drawLines(Canvas& canvas) const
{
    auto label = [&](BetName bet, const std::string& words, float x, float down,
                     float size, const Gradient& color)
    {
        const sf::FloatRect area = layout_.find(bet)->area;
        canvas.text(words, {area.position.x + x, area.getCenter().y + down},
                    {Face::Heading, size, color});
    };

    label(BetName::DontCome, "DON’T",  72.0f, -6.0f, 24.0f, style_.gold);
    label(BetName::DontCome, "COME",   72.0f, 21.0f, 24.0f, style_.gold);
    label(BetName::Come,     "COME",  306.0f, 14.0f, 42.0f, style_.gold);
    label(BetName::PassLine, "PASS LINE", 420.0f, 17.0f, 50.0f, style_.gold);

    // Don't Pass, with the dice of the roll that neither wins nor loses
    constexpr float dieSize = 40.0f;
    constexpr float dieStep = 46.0f;
    constexpr float gap     = 18.0f;
    const std::string   words = "DON’T PASS  ·  PUSH";
    const TextLook      look{Face::Heading, 30.0f, style_.gold, Align::Left};
    const sf::FloatRect dont  = layout_.find(BetName::DontPass)->area;
    const float textWide = canvas.textWidth(words, look);
    const float wide     = textWide + gap + dieStep + dieSize;
    const sf::Vector2f start{dont.position.x + 420.0f - wide / 2.0f,
                             dont.getCenter().y};
    canvas.text(words, start + sf::Vector2f{0.0f, 10.0f}, look);
    for (float along : {0.0f, dieStep})
    {
        drawDie(canvas, style_,
                start + sf::Vector2f{textWide + gap + along, -dieSize / 2.0f},
                dieSize, 6);
    }
}

//----------------------------------------------------------------
//
// Numbers that pay more than even money have a ring, and what they pay.
// Which ones and how much are rules of the table.
//
void
TableScreen::drawField(Canvas& canvas, const ShownTable& table) const
{
    const sf::FloatRect area   = layout_.find(BetName::Field)->area;
    const float         middle = area.getCenter().y;
    canvas.text("FIELD", {area.position.x + 90.0f, middle + 11.0f},
                {Face::Heading, 34.0f, style_.gold});

    float x = area.position.x + 330.0f;
    for (unsigned number : {2u, 3u, 4u, 9u, 10u, 11u, 12u})
    {
        const bool  more = paysMore(table.field[number]);
        const float y    = more ? middle - 10.0f : middle;
        canvas.text(std::to_string(number), {x, y + 9.0f},
                    {Face::TextBold, 26.0f, style_.white});
        if (more)
        {
            canvas.ring({x, y}, 22.0f, style_.gold, 2.5f);
            canvas.text(pays(table.field[number]), {x, middle + 31.0f},
                        {Face::Text, 18.0f, style_.white});
        }
        x += 80.0f;
    }
}

//----------------------------------------------------------------

void
TableScreen::drawHardways(Canvas& canvas) const
{
    struct Hard { unsigned number; std::string pays; };
    const std::array<Hard, 4> hards
    {{
        { 6, "9 to 1" }, { 8, "9 to 1" }, { 4, "7 to 1" }, { 10, "7 to 1" }
    }};

    titleCell(canvas, {{TableLayout::propsLeft, 190.0f}, {propsWidth, 40.0f}},
              "HARDWAYS");
    for (const Hard& hard : hards)
    {
        const sf::Vector2f at = layout_.find(BetName::Hardway, hard.number)->area.position;
        drawDie(canvas, style_, at + sf::Vector2f{14.0f, 12.0f}, 40.0f, hard.number / 2);
        drawDie(canvas, style_, at + sf::Vector2f{60.0f, 12.0f}, 40.0f, hard.number / 2);
        canvas.text(std::to_string(hard.number), at + sf::Vector2f{116.0f, 43.0f},
                    {Face::Heading, 32.0f, style_.gold, Align::Left});
        canvas.text("Hard, " + hard.pays, at + sf::Vector2f{14.0f, 78.0f},
                    {Face::Text, 18.0f, style_.white, Align::Left});
    }
}

//----------------------------------------------------------------

void
TableScreen::drawOneRolls(Canvas& canvas) const
{
    struct Prop { BetName bet; std::string name; std::string note; };
    const std::array<Prop, 6> props
    {{
        { BetName::AnySeven, "Any Seven", "4 to 1" },
        { BetName::AnyCraps, "Any Craps", "7 to 1" },
        { BetName::CandE,    "C & E",     "2, 3, 12 and 11" },
        { BetName::Any711,   "7 or 11",   "7 and 11" },
        { BetName::Horn,     "Horn",      "2, 3, 11, 12" },
        { BetName::World,    "World",     "Horn and 7" }
    }};

    titleCell(canvas, {{TableLayout::propsLeft, 418.0f}, {propsWidth, 41.0f}},
              "ONE ROLL BETS");
    for (const Prop& prop : props)
    {
        const sf::FloatRect area = layout_.find(prop.bet)->area;
        const sf::Vector2f  at{area.position.x + 16.0f, area.getCenter().y};
        canvas.text(prop.name, at + sf::Vector2f{0.0f, -3.0f},
                    {Face::Heading, 24.0f, style_.gold, Align::Left});
        canvas.text(prop.note, at + sf::Vector2f{0.0f, 21.0f},
                    {Face::Text, 18.0f, style_.white, Align::Left});
    }
}

//----------------------------------------------------------------
//
// Two boxes for each seat, in its color: the number of bets over their total.
//
void
TableScreen::drawProgressive(Canvas& canvas, const ShownTable& table) const
{
    const float left = TableLayout::propsLeft;
    titleCell(canvas, {{left, 702.0f}, {propsWidth, 46.0f}}, "PROGRESSIVE BETS");

    const float width = propsWidth / static_cast<float>(TableLayout::numSeats);
    for (std::size_t seat = 0; seat < TableLayout::numSeats; ++seat)
    {
        const float x = left + static_cast<float>(seat) * width;
        const auto& player = table.seats[seat];
        for (bool amount : {false, true})
        {
            const sf::FloatRect cell{{x, amount ? 797.0f : 748.0f}, {width, 49.0f}};
            if (!player)
            {
                titleCell(canvas, cell, "");
                continue;
            }
            const sf::Color color = style_.seats[seat].middle;
            const Gradient  dark{sf::Color{16, 16, 16}};
            canvas.box(cell, {color, mix(color, sf::Color::Black, 0.35f)});
            canvas.frame(cell, style_.white, gridLine);
            canvas.row({{amount ? Gen::MoneyUtils::toString(player->progressive)
                                : std::to_string(player->numProgressive), dark}},
                       cell.getCenter() + sf::Vector2f{0.0f, 8.0f},
                       {Face::TextBold, 22.0f, dark}, width - 12.0f);
        }
    }
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: NumbersPage.cpp
//
//----------------------------------------------------------------

#include <gui/stats/NumbersPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace Gui;
using namespace Gui::StatsParts;

namespace {

constexpr float left  = 570.0f;
constexpr float top   = 200.0f;
constexpr float wide  = 184.0f;
constexpr float high  = 100.0f;
constexpr float nameX = 370.0f;

constexpr sf::Color even {36, 46, 92};      ///< Neither won nor lost
constexpr sf::Color empty{18, 30, 76};      ///< No such bet was made
constexpr sf::Color gain {31, 157, 85};
constexpr sf::Color loss {200, 69, 63};

//----------------------------------------------------------------

const BetResult*
find(const BetResults& results, BetName name, unsigned number)
{
    const auto it = std::ranges::find_if(results.numbers, [&](const BetResult& result)
    {
        return result.name == name && result.number == number;
    });
    return it == results.numbers.end() ? nullptr : &*it;
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
NumbersPage::square(std::size_t row, std::size_t column)
{
    return {{left + wide * static_cast<float>(column) + 2.0f,
             top  + high * static_cast<float>(row) + 2.0f}, {wide - 4.0f, high - 4.0f}};
}

//----------------------------------------------------------------

std::vector<std::string>
NumbersPage::tipAt(const BetResults& results, sf::Vector2f point)
{
    for (std::size_t row = 0; row < numberBets.size(); ++row)
    {
        for (std::size_t column = 0; column < columns.size(); ++column)
        {
            if (!square(row, column).contains(point)) continue;
            const BetResult* result = find(results, numberBets[row], columns[column]);
            if (!result) return {};
            std::vector<std::string> words = resultWords(*result);
            if (result->number == 0) words.front() += ", Come Out Roll";
            return words;
        }
    }
    return {};
}

//----------------------------------------------------------------

void
NumbersPage::draw(Canvas& canvas, const TableStyle& style, const BetResults& results,
                  bool house, std::optional<sf::Vector2f> mouse)
{
    drawCard(canvas, style, body,
             house ? "Where the House’s Money Came From" : "Where the Money Came From",
             "net for each number; the brighter, the more");
    if (results.numbers.empty())
    {
        drawNothing(canvas, style, "No bet with a number has been decided yet.");
        return;
    }
    for (std::size_t column = 0; column < columns.size(); ++column)
    {
        const unsigned number = columns[column];
        canvas.text(number == 0 ? "Come Out" : std::to_string(number),
                    {square(0, column).getCenter().x, top - 14.0f},
                    {Face::TextBold, number == 0 ? 21.0f : 24.0f, style.gold});
    }

    int most = 1;
    for (const BetResult& result : results.numbers) most = std::max(most, std::abs(result.net));
    for (std::size_t row = 0; row < numberBets.size(); ++row)
    {
        const BetName name = numberBets[row];
        const bool    made = std::ranges::contains(results.numbers, name, &BetResult::name);
        canvas.text(betName({.name = name}), {nameX, square(row, 0).getCenter().y + 8.0f},
                    {Face::Text, 24.0f, made ? style.white : style.off, Align::Left});
        for (std::size_t column = 0; column < columns.size(); ++column)
        {
            const sf::FloatRect area   = square(row, column);
            const BetResult*    result = find(results, name, columns[column]);
            if (!result)
            {
                canvas.box(area, Gradient{empty}, 6.0f);
                continue;
            }
            const float part = result->net == 0 ? 0.0f
                : 0.15f + 0.85f * static_cast<float>(std::abs(result->net)) /
                                  static_cast<float>(most);
            canvas.box(area, Gradient{mix(even, result->net > 0 ? gain : loss, part)}, 6.0f);
            canvas.text(signedMoney(result->net), area.getCenter() + sf::Vector2f{0.0f, 8.0f},
                        {Face::TextBold, 23.0f, style.white});
            if (mouse && area.contains(*mouse)) canvas.frame(area, style.gold, 3.0f, 6.0f);
        }
    }
}

//----------------------------------------------------------------

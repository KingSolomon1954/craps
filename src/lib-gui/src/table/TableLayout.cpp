//----------------------------------------------------------------
//
// File: TableLayout.cpp
//
//----------------------------------------------------------------

#include <gui/table/TableLayout.h>
#include <algorithm>
#include <cassert>

using namespace Gui;

//----------------------------------------------------------------

bool
TableSpot::isResting() const
{
    return number != 0 && (bet == BetName::Come || bet == BetName::DontCome);
}

//----------------------------------------------------------------

TableLayout::TableLayout()
{
    addNumbers();
    addLines();
    addProps();
}

//----------------------------------------------------------------
//
// The rows of the six numbers. The numbers themselves are between the
// Don't Come and Come rows and take no bets.
//
void
TableLayout::addNumbers()
{
    struct Row { BetName bet; float top; };
    constexpr float height = 62.0f;
    constexpr std::array<Row, 5> rows
    {{
        { BetName::Lay,      190.0f },
        { BetName::DontCome, 252.0f },
        { BetName::Come,     364.0f },
        { BetName::Place,    426.0f },
        { BetName::Buy,      488.0f }
    }};

    for (const Row& row : rows)
    {
        float left = felt.position.x + tagWidth;
        for (unsigned number : numbers)
        {
            const sf::FloatRect area{{left, row.top}, {numberWidth, height}};
            spots_.push_back({row.bet, number, area, area.getCenter(), 45.0f});
            left += numberWidth;
        }
    }
}

//----------------------------------------------------------------
//
// The wide locations below the numbers. The lettering is on the left
// and the chips are on the right.
//
void
TableLayout::addLines()
{
    constexpr float left   = felt.position.x;
    constexpr float width  = propsLeft - left;
    constexpr float dontW  = 254.0f;             // Don't Come, left of Come
    constexpr float chipsX = propsLeft - 80.0f;

    spots_.insert(spots_.end(),
    {
        { BetName::DontCome, 0, {{left, 550.0f}, {dontW, 76.0f}},
          {left + 190.0f, 588.0f}, 32.0f },
        { BetName::Come,     0, {{left + dontW, 550.0f}, {width - dontW, 76.0f}},
          {chipsX, 588.0f}, 45.0f },
        { BetName::Field,    0, {{left, 626.0f}, {width, 76.0f}},
          {chipsX, 664.0f}, 45.0f },
        { BetName::DontPass, 0, {{left, 702.0f}, {width, 62.0f}},
          {chipsX, 733.0f}, 45.0f },
        { BetName::PassLine, 0, {{left, 764.0f}, {width, 82.0f}},
          {chipsX, 805.0f}, 45.0f }
    });
}

//----------------------------------------------------------------
//
// Two columns: the hardways, then the one roll bets.
//
void
TableLayout::addProps()
{
    struct Prop { BetName bet; unsigned number; };
    constexpr float width = (felt.position.x + felt.size.x - propsLeft) / 2.0f;

    auto add = [&](const auto& props, float top, float height, float fromRight)
    {
        for (std::size_t i = 0; i < props.size(); ++i)
        {
            const float x = propsLeft + static_cast<float>(i % 2) * width;
            const float y = top + static_cast<float>(i / 2) * height;
            spots_.push_back({props[i].bet, props[i].number,
                              {{x, y}, {width, height}},
                              {x + width - fromRight, y + height / 2.0f},
                              36.0f});
        }
    };

    add(std::array<Prop, 4>
        {{
            { BetName::Hardway, 6 }, { BetName::Hardway, 8 },
            { BetName::Hardway, 4 }, { BetName::Hardway, 10 }
        }}, 230.0f, 94.0f, 68.0f);

    add(std::array<Prop, 6>
        {{
            { BetName::AnySeven, 0 }, { BetName::AnyCraps, 0 },
            { BetName::CandE,    0 }, { BetName::Any711,   0 },
            { BetName::Horn,     0 }, { BetName::World,    0 }
        }}, 459.0f, 81.0f, 72.0f);
}

//----------------------------------------------------------------

const TableSpot*
TableLayout::spotAt(sf::Vector2f point) const
{
    auto it = std::ranges::find_if(spots_, [&](const TableSpot& spot)
    {
        return spot.area.contains(point);
    });
    return it == spots_.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

const TableSpot*
TableLayout::find(BetName bet, unsigned number) const
{
    auto it = std::ranges::find_if(spots_, [&](const TableSpot& spot)
    {
        return spot.bet == bet && spot.number == number;
    });
    return it == spots_.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

sf::FloatRect
TableLayout::onScreen(sf::Vector2f corner, sf::Vector2f size)
{
    const sf::Vector2f most = screen - size;
    return {{std::clamp(corner.x, 0.0f, most.x), std::clamp(corner.y, 0.0f, most.y)},
            size};
}

//----------------------------------------------------------------

sf::Vector2f
TableLayout::chipCenter(const TableSpot& spot, std::size_t seat)
{
    assert(seat < numSeats);
    const float across = static_cast<float>(seat % 3) - 1.0f;
    const float down   = seat < 3 ? -0.5f : 0.5f;
    return {spot.chips.x + across * spot.chipStep,
            spot.chips.y + down * (chipDiameter + 1.0f)};
}

//----------------------------------------------------------------

sf::Vector2f
TableLayout::betCenter(const TableSpot& spot, std::size_t seat)
{
    return chipCenter(spot, seat) - sf::Vector2f{oddsShift, 0.0f};
}

//----------------------------------------------------------------

sf::Vector2f
TableLayout::oddsCenter(const TableSpot& spot, std::size_t seat)
{
    return chipCenter(spot, seat) + sf::Vector2f{oddsShift, 0.0f};
}

//----------------------------------------------------------------

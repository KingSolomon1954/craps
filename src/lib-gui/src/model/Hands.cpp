//----------------------------------------------------------------
//
// File: Hands.cpp
//
//----------------------------------------------------------------

#include <gui/model/Hands.h>
#include <algorithm>
#include <ranges>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------
//
// What the rolls between two milestones were is told by the one after them,
// so the oldest are right even when the point itself is no longer known.
//
std::vector<Hand>
Gui::handsOf(const ShownTable& table)
{
    using Kind = HandPart::Kind;
    using What = ShownRoll::What;

    std::vector<Hand>      hands;
    Hand                   hand;
    std::vector<ShownRoll> between;
    const auto endStretch = [&](Kind kind)
    {
        if (!between.empty()) hand.parts.push_back({kind, std::exchange(between, {})});
    };

    for (const ShownRoll& roll : table.history | std::views::reverse)
    {
        ++hand.rolls;
        if (roll.what == What::Plain)
        {
            between.push_back(roll);
            continue;
        }
        endStretch(roll.what == What::Point ? Kind::ComeOut : Kind::PointOn);
        hand.parts.push_back({roll.what == What::Point  ? Kind::Point :
                              roll.what == What::Winner ? Kind::Made  : Kind::SevenOut,
                              {roll}});
        if (roll.what == What::Winner) ++hand.made;
        if (roll.what == What::SevenOut)
        {
            hand.isOver = true;
            hands.push_back(std::exchange(hand, {}));
        }
    }
    endStretch(table.point == 0 ? Kind::ComeOut : Kind::PointOn);
    if (hand.rolls > 0) hands.push_back(std::move(hand));

    if (!hands.empty()) hands.front().isCut = table.rolls > table.history.size();
    std::ranges::reverse(hands);
    return hands;
}

//----------------------------------------------------------------

std::optional<std::size_t>
Gui::longestHand(const std::vector<Hand>& hands)
{
    if (hands.size() < 2) return std::nullopt;
    const auto most = std::ranges::max_element(hands | std::views::reverse, {}, &Hand::rolls);
    return static_cast<std::size_t>(most.base() - hands.begin()) - 1;
}

//----------------------------------------------------------------

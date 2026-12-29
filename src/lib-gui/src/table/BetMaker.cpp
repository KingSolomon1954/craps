//----------------------------------------------------------------
//
// File: BetMaker.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/BetTip.h>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

BetMaker::BetMaker(const TableStyle& style)
    : style_(style)
{
}

//----------------------------------------------------------------

void
BetMaker::press(sf::Vector2f point)
{
    strip_.press(point, style_);
}

//----------------------------------------------------------------

void
BetMaker::tableChanged(const ShownTable& before, const ShownTable& now)
{
    if (before.rolls != now.rolls || before.name != now.name) strip_.clear();
}

//----------------------------------------------------------------

const ShownOffer*
BetMaker::offerAt(const ShownTable& table, sf::Vector2f point) const
{
    const TableSpot* spot = layout_.spotAt(point);
    if (!spot) return nullptr;
    const auto it = std::ranges::find_if(table.offers, [&](const ShownOffer& offer)
    {
        return offer.name == spot->bet && offer.number == spot->number;
    });
    return it == table.offers.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

BetPlan
BetMaker::plan(const ShownTable& table, const ShownOffer& offer) const
{
    const auto& user = table.seats[ShownTable::userSeat];
    return planBet(offer, chips(), user ? user->balance : 0);
}

//----------------------------------------------------------------

void
BetMaker::draw(Canvas& canvas, const ShownTable& table) const
{
    strip_.draw(canvas, style_, mouse_);

    if (mouse_ && TableLayout::progressiveTitle.contains(*mouse_))
    {
        drawProgressiveTip(canvas, style_, table, *mouse_);
        return;
    }
    const ShownOffer* offer = mouse_ ? offerAt(table, *mouse_) : nullptr;
    if (!offer) return;
    const BetPlan click = plan(table, *offer);
    if (click.ok)
    {
        const sf::FloatRect area = layout_.spotAt(*mouse_)->area;
        canvas.box(area, style_.glint);
        canvas.frame(area, style_.gold, 5.0f);
    }
    const auto chip = chipAt(layout_, table, *mouse_);
    if (chip && chip->seat != ShownTable::userSeat)
    {
        drawChipTip(canvas, style_, table, *chip, *mouse_);
        return;
    }
    drawBetTip(canvas, style_, table, *offer, click, *mouse_);
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: BetMaker.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/BetTip.h>
#include <gui/table/RollButton.h>
#include <gui/table/RollHistory.h>
#include <gui/table/Seats.h>
#include <gui/table/TipsSwitch.h>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

BetMaker::BetMaker(const TableStyle& style)
    : style_(style)
{
}

//----------------------------------------------------------------

TableAction
BetMaker::press(const ShownTable& table, sf::Vector2f point)
{
    using What = TableAction::What;

    notice_.reset();
    alarm_ = false;
    if (strip_.press(point, style_))    return {};
    if (rollButton().contains(point))   return {What::Roll};
    if (tipsSwitch().contains(point))
    {
        tips_ = !tips_;
        return {};
    }
    if (ChipStrip::undoButton().contains(point))
    {
        return {table.canUndo ? What::Undo : What::Nothing};
    }
    const ShownOffer* offer = offerAt(table, point);
    if (!offer) return {};
    const BetPlan click = plan(table, *offer);
    if (click.click != BetPlan::Click::Bets)
    {
        tell({click.words, false});
        alarm_ = click.click != BetPlan::Click::NotAllowed;
        return {};
    }
    return {What::Bet, {offer->name, offer->number, offer->odds, offer->betId,
                        click.total}};
}

//----------------------------------------------------------------

void
BetMaker::tell(const Notice& notice)
{
    notice_ = notice;
    alarm_  = false;
    told_.restart();
}

//----------------------------------------------------------------

void
BetMaker::tableChanged(const ShownTable& before, const ShownTable& now)
{
    if (before.rolls == now.rolls && before.name == now.name) return;
    strip_.clear();
    notice_.reset();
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
    strip_.draw(canvas, style_, mouse_, table.canUndo, flashing());
    drawRollButton(canvas, style_, mouse_ && rollButton().contains(*mouse_));
    drawTipsSwitch(canvas, style_, tips_, mouse_ && tipsSwitch().contains(*mouse_));
    drawNotice(canvas);

    if (mouse_ && TableLayout::progressiveTitle.contains(*mouse_))
    {
        if (tips_) drawProgressiveTip(canvas, style_, table, *mouse_);
        return;
    }
    if (mouse_ && rollHistoryArea().contains(*mouse_))
    {
        drawRollTip(canvas, style_, *mouse_);
        return;
    }
    if (const auto seat = mouse_ ? seatAt(*mouse_) : std::nullopt)
    {
        drawPlayerTip(canvas, style_, table, *seat, *mouse_);
        return;
    }
    const ShownOffer* offer = mouse_ ? offerAt(table, *mouse_) : nullptr;
    if (!offer) return;
    const BetPlan click = plan(table, *offer);
    if (click.click != BetPlan::Click::NotAllowed)
    {
        const TableSpot& spot = *layout_.spotAt(*mouse_);
        canvas.tint(spot.area, style_.glint);
        canvas.frame(spot.area, style_.gold, 5.0f);
        drawBetsAt(canvas, style_, spot, table);  // The chips keep their colors
    }
    const auto chip = chipAt(layout_, table, *mouse_);
    // The user's own bet is in the bet's tip, when there is one
    if (chip && (!tips_ || chip->seat != ShownTable::userSeat))
    {
        drawChipTip(canvas, style_, table, *chip, *mouse_);
        return;
    }
    if (tips_) drawBetTip(canvas, style_, table, *offer, click, *mouse_);
}

//----------------------------------------------------------------
//
// Twice, and slowly enough to be easy on the eyes.
//
bool
BetMaker::flashing() const
{
    const float seconds = told_.getElapsedTime().asSeconds();
    return alarm_ && (seconds < 0.3f || (seconds > 0.6f && seconds < 0.9f));
}

//----------------------------------------------------------------

void
BetMaker::drawNotice(Canvas& canvas) const
{
    constexpr float seconds = 5.0f;
    constexpr float widest  = 1100.0f;
    if (!notice_ || told_.getElapsedTime().asSeconds() > seconds) return;

    const TextLook look{Face::TextBold, 22.0f,
                        notice_->good ? style_.gold : style_.lose};
    const std::string words = canvas.cutToFit(notice_->words, look, widest);
    const sf::Vector2f size{canvas.textWidth(words, look) + 40.0f, 44.0f};
    const sf::FloatRect area{{(TableLayout::screen.x - size.x) / 2.0f, 930.0f}, size};
    canvas.box(area, style_.bar, 10.0f);
    canvas.frame(area, look.color, 2.5f, 10.0f);
    canvas.text(words, area.getCenter() + sf::Vector2f{0.0f, 8.0f}, look);
}

//----------------------------------------------------------------

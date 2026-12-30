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
    if (entry_.isOpen()) return entry_.press(table, point);
    if (menu_.isOpen())
    {
        const ShownOffer* about = menuOffer(table);
        return chosen(table, about, menu_.press(table, point));
    }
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
BetMaker::pressRight(const ShownTable& table, sf::Vector2f point)
{
    if (entry_.isTyping()) return;  // What was typed is not lost
    notice_.reset();
    alarm_ = false;
    entry_.close();
    menu_.close();
    if (const ShownOffer* offer = offerAt(table, point)) menu_.open(*offer, point);
}

//----------------------------------------------------------------

TableAction
BetMaker::key(const ShownTable& table, char key)
{
    if (entry_.isOpen()) return entry_.key(table, key);
    if (menu_.isOpen())
    {
        notice_.reset();
        const ShownOffer* about = menuOffer(table);
        return chosen(table, about, menu_.key(table, key));
    }
    return {key == 'r' ? TableAction::What::Roll : TableAction::What::Nothing};
}

//----------------------------------------------------------------

const ShownOffer*
BetMaker::menuOffer(const ShownTable& table) const
{
    const auto it = std::ranges::find_if(table.offers, [this](const ShownOffer& offer)
    {
        return menu_.isAbout(offer);
    });
    return it == table.offers.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

TableAction
BetMaker::chosen(const ShownTable& table, const ShownOffer* offer,
                 const BetMenu::Choice& choice)
{
    if (choice.ask && offer) entry_.open(*choice.ask, table, *offer, choice.corner);
    if (!choice.whyNot.empty()) tell({choice.whyNot, false});
    return choice.action;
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
    menu_.close();
    entry_.close();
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

    if (menuOpen())
    {
        for (const TableSpot& spot : layout_.spots())
        {
            const ShownOffer here{.name = spot.bet, .number = spot.number};
            if (menu_.isAbout(here) || entry_.isAbout(here))
            {
                lightUp(canvas, table, spot);
            }
        }
        menu_.draw(canvas, style_, table, mouse_);
        entry_.draw(canvas, style_, table, mouse_);
        drawNotice(canvas);
        return;
    }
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
        lightUp(canvas, table, *layout_.spotAt(*mouse_));
    }
    if (const auto chip = chipAt(layout_, table, *mouse_))
    {
        drawChipTip(canvas, style_, table, *chip, *mouse_);
        return;
    }
    if (tips_) drawBetTip(canvas, style_, table, *offer, click, *mouse_);
}

//----------------------------------------------------------------

void
BetMaker::lightUp(Canvas& canvas, const ShownTable& table, const TableSpot& spot) const
{
    canvas.tint(spot.area, style_.glint);
    canvas.frame(spot.area, style_.gold, 5.0f);
    drawBetsAt(canvas, style_, spot, table);  // The chips keep their colors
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

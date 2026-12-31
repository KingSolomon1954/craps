//----------------------------------------------------------------
//
// File: BetMaker.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/table/BetPlan.h>
#include <gui/table/BetTip.h>
#include <gui/table/ProgressiveBoard.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/ProgressivePayouts.h>
#include <gui/table/RollButton.h>
#include <gui/table/RollHistory.h>
#include <gui/table/Seats.h>
#include <gui/table/TipsSwitch.h>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

BetMaker::BetMaker(const TableStyle& style)
    : style_(style)
    , progressive_("Progressive Bets", {{236.0f, 100.0f}, ProgressiveLayout::size})
{
}

//----------------------------------------------------------------

void
BetMaker::recall(const GuiMemory& memory)
{
    tips_ = memory.betTips;
    if (memory.progressive) progressive_.put(*memory.progressive);
}

//----------------------------------------------------------------

GuiMemory
BetMaker::memory() const
{
    return {.betTips = tips_, .progressive = progressive_.place()};
}

//----------------------------------------------------------------
//
// The least that can be read is about nine pixels for the text in the window.
// In a very large window it would still be lost at that size.
//
void
BetMaker::setPixels(float scale)
{
    constexpr float text = 18.0f;
    constexpr float read = 9.0f;
    progressive_.setSmallest(std::clamp(read / (text * scale), 0.4f, 1.0f));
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
    if (progressive_.press(point))
    {
        if (!progressive_.isOpen()) payouts_ = false;
        const bool pages = payoutsButton().contains(progressive_.inside(point));
        if (pages && progressive_.isOpen()) payouts_ = !payouts_;
        const bool used = pages || !progressive_.isOpen() || progressive_.isHeld();
        return used ? TableAction{} : click(table, point);
    }
    if (TableLayout::progressiveTitle.contains(point))
    {
        progressive_.toggle();
        payouts_ = false;
        return {};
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
    return click(table, point);
}

//----------------------------------------------------------------

TableAction
BetMaker::click(const ShownTable& table, sf::Vector2f point)
{
    const ShownOffer* offer = offerAt(table, point);
    if (!offer) return {};
    const BetPlan does = plan(table, *offer);
    if (does.click != BetPlan::Click::Bets)
    {
        tell({does.words, false});
        alarm_ = does.click != BetPlan::Click::NotAllowed;
        return {};
    }
    return {TableAction::What::Bet, orderFor(*offer, does.total)};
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
    if (progressive_.covers(point))
    {
        if (payouts_) return;
        const ProgressiveLayout layout(table);
        const auto box = layout.boxAt(progressive_.inside(point));
        const ShownOffer* bet = box ? findOffer(table, box->row->place()) : nullptr;
        if (bet) menu_.open(*bet, point);
        return;
    }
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
    if (key == 'p' && progressive_.isOpen()) payouts_ = !payouts_;
    else if (key == 'v' || key == MenuItem::escape)
    {
        if (key == 'v')     progressive_.toggle();
        else if (!payouts_) progressive_.close();
        payouts_ = false;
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
    if (progressive_.covers(point))
    {
        if (payouts_) return nullptr;
        const ProgressiveLayout layout(table);
        const auto box = layout.boxAt(progressive_.inside(point));
        return box && box->count == 0 ? findOffer(table, box->row->place()) : nullptr;
    }
    const TableSpot* spot = layout_.spotAt(point);
    if (!spot) return nullptr;
    return findOffer(table, {spot->bet, spot->number});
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
BetMaker::moveMouse(std::optional<sf::Vector2f> point)
{
    mouse_ = point;
    if (point) progressive_.drag(*point);
}

//----------------------------------------------------------------

void
BetMaker::draw(Canvas& canvas, const ShownTable& table) const
{
    drawTable(canvas, table);
    progressive_.draw(canvas, style_, mouse_, [&](Canvas& inside)
    {
        drawProgressive(inside, table);
    });
    if (menuOpen())
    {
        menu_.draw(canvas, style_, table, mouse_);
        entry_.draw(canvas, style_, table, mouse_);
    }
    drawNotice(canvas);
    if (!menuOpen() && !progressive_.isHeld()) drawTips(canvas, table);
}

//----------------------------------------------------------------

void
BetMaker::drawProgressive(Canvas& canvas, const ShownTable& table) const
{
    if (payouts_) drawPayouts(canvas, style_, table);
    else          drawProgressiveBoard(canvas, style_, table, litPlace(table));
    drawPayoutsButton(canvas, style_, payouts_, mouse_ && !menuOpen() &&
                      payoutsButton().contains(progressive_.inside(*mouse_)));
}

//----------------------------------------------------------------
//
// The progressive bet that a click bets on now, or that the menu is about.
//
std::optional<BetPlace>
BetMaker::litPlace(const ShownTable& table) const
{
    if (menuOpen())
    {
        const auto about = std::ranges::find_if(table.offers, [this](const ShownOffer& o)
        {
            return menu_.isAbout(o) || entry_.isAbout(o);
        });
        if (about != table.offers.end()) return about->place();
        return std::nullopt;
    }
    if (!mouse_ || progressive_.isHeld() || !progressive_.covers(*mouse_))
    {
        return std::nullopt;
    }
    const ShownOffer* offer = offerAt(table, *mouse_);
    if (!offer || plan(table, *offer).click == BetPlan::Click::NotAllowed)
    {
        return std::nullopt;
    }
    return offer->place();
}

//----------------------------------------------------------------
//
// What changes on the table with the mouse, below the windows.
//
void
BetMaker::drawTable(Canvas& canvas, const ShownTable& table) const
{
    const bool covered = mouse_ && progressive_.covers(*mouse_);
    const auto mouse   = covered ? std::nullopt : mouse_;
    strip_.draw(canvas, style_, mouse, table.canUndo, flashing());
    drawRollButton(canvas, style_, mouse && rollButton().contains(*mouse));
    drawTipsSwitch(canvas, style_, tips_, mouse && tipsSwitch().contains(*mouse));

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
        return;
    }
    if (mouse && TableLayout::progressiveTitle.contains(*mouse))
    {
        canvas.tint(TableLayout::progressiveTitle, style_.glint);
        canvas.frame(TableLayout::progressiveTitle, style_.gold, 5.0f);
        return;
    }
    const ShownOffer* offer = mouse ? offerAt(table, *mouse) : nullptr;
    if (offer && plan(table, *offer).click != BetPlan::Click::NotAllowed)
    {
        lightUp(canvas, table, *layout_.spotAt(*mouse));
    }
}

//----------------------------------------------------------------

void
BetMaker::drawTips(Canvas& canvas, const ShownTable& table) const
{
    if (!mouse_) return;
    const sf::Vector2f mouse = *mouse_;
    if (progressive_.covers(mouse))
    {
        if (payouts_) return;
        const ProgressiveLayout layout(table);
        const sf::Vector2f      at = progressive_.inside(mouse);
        if (const auto marker = layout.markerAt(at))
        {
            drawMarkerTip(canvas, style_, table, marker->seat, *marker->bet, mouse);
        }
        else if (const ShownOffer* bet = offerAt(table, mouse); bet && tips_)
        {
            drawBetTip(canvas, style_, table, *bet, plan(table, *bet), mouse);
        }
        else if (const auto box = layout.boxAt(at); box && tips_)
        {
            drawLadderTip(canvas, style_, *box->row->ladder, box->count, mouse);
        }
        return;
    }
    if (TableLayout::progressiveTitle.contains(mouse))
    {
        if (tips_) drawProgressiveTip(canvas, style_, table, progressive_.isOpen(), mouse);
        return;
    }
    if (rollHistoryArea().contains(mouse))
    {
        drawRollTip(canvas, style_, mouse);
        return;
    }
    if (const auto seat = seatAt(mouse))
    {
        drawPlayerTip(canvas, style_, table, *seat, mouse);
        return;
    }
    const ShownOffer* offer = offerAt(table, mouse);
    if (!offer) return;
    if (const auto chip = chipAt(layout_, table, mouse))
    {
        drawChipTip(canvas, style_, table, *chip, mouse);
        return;
    }
    if (tips_) drawBetTip(canvas, style_, table, *offer, plan(table, *offer), mouse);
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

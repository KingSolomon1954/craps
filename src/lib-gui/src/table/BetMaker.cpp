//----------------------------------------------------------------
//
// File: BetMaker.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMaker.h>
#include <gui/animation/DiceScene.h>
#include <gui/table/BetPlan.h>
#include <gui/table/BetTip.h>
#include <gui/table/DeepRolls.h>
#include <gui/table/ProgressiveBoard.h>
#include <gui/table/ProgressiveLayout.h>
#include <gui/table/ProgressivePayouts.h>
#include <gui/table/RollButton.h>
#include <gui/table/RollHistory.h>
#include <gui/table/Seats.h>
#include <gui/table/TipsSwitch.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <sstream>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

BetMaker::BetMaker(const TableStyle& style)
    : style_(style)
    , windows_({{"Progressive Bets", {{236.0f, 100.0f}, ProgressiveLayout::size}},
                {"Deep Roll History", {{588.0f, 120.0f}, DeepRolls::size}},
                {"Hot Keys", {{580.0f, 300.0f}, HotKeys::size}},
                {"Dice", {{450.0f, 180.0f}, DiceScene::size}}})
{
}

//----------------------------------------------------------------

void
BetMaker::recall(const GuiMemory& memory)
{
    tips_ = memory.betTips;
    dice_.setStay(memory.diceStay);
    hands_.recall(memory.hands);
    if (memory.progressive)  windows_.put(progressive,  *memory.progressive);
    if (memory.deepRolls)    windows_.put(deepRolls,    *memory.deepRolls);
    if (memory.hotKeys)      windows_.put(hotKeys,      *memory.hotKeys);
    if (memory.dice)         windows_.put(diceRoll,     *memory.dice);
}

//----------------------------------------------------------------

GuiMemory
BetMaker::memory() const
{
    return {.betTips = tips_, .diceStay = dice_.stay(),
            .progressive = progressiveWindow().place(),
            .deepRolls = deepRollsWindow().place(),
            .hotKeys = hotKeysWindow().place(), .dice = diceWindow().place(),
            .hands = hands_.all()};
}

//----------------------------------------------------------------
//
// The least that can be read is about nine pixels for the text in the windows.
// In a very large window it would still be lost at that size.
//
void
BetMaker::setPixels(float scale)
{
    constexpr float text = 18.0f;
    constexpr float read = 9.0f;
    windows_.setSmallest(std::clamp(read / (text * scale), 0.4f, 1.0f));
}

//----------------------------------------------------------------

TableAction
BetMaker::press(const ShownTable& table, sf::Vector2f point)
{
    using What = TableAction::What;

    if (dice_.inAir())
    {
        pressInAir(point);
        return {};
    }
    notice_.reset();
    alarm_ = false;
    if (entry_.isOpen()) return entry_.press(table, point);
    if (menu_.isOpen())
    {
        const ShownOffer* about = menuOffer(table);
        return chosen(table, about, menu_.press(table, point));
    }
    if (rollMenu_.isOpen()) return chosen(rollMenu_.press(table, point));
    if (seatMenu_.isOpen()) return chosen(seatMenu_.press(table, point));
    if (topMenu_.isOpen())  return chosen(table, topMenu_.press(table, point));
    if (const auto window = windows_.press(point))
    {
        if (window != progressive) return {};
        const FloatingWindow& bets = progressiveWindow();
        if (!bets.isOpen()) payouts_ = false;
        const bool pages = payoutsButton().contains(bets.inside(point));
        if (pages && bets.isOpen()) payouts_ = !payouts_;
        const bool used = pages || !bets.isOpen() || bets.isHeld();
        return used ? TableAction{} : click(table, point);
    }
    if (const auto name = TopMenu::nameAt(point))
    {
        topMenu_.open(*name);
        return {};
    }
    if (TableLayout::progressiveTitle.contains(point))
    {
        toggleProgressive();
        return {};
    }
    if (table.focus && focusButton().contains(point))
    {
        focusOn("");
        return {};
    }
    if (strip_.press(point, style_))    return {};
    if (rollButton().contains(point))   return roll();
    if (canPauseBuddies(table) && pauseButton().contains(point)) return pauseOrGoOn();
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

//
// The second click of a double click can come before the table is there.
//
TableAction
BetMaker::roll()
{
    if (rolled_ && rolled_->getElapsedTime() < sf::milliseconds(400)) return {};
    if (countdown_.isOn() && !countdown_.isPaused() && countdown_.seconds() < 0.15f) return {};
    rolled_.emplace();
    return {TableAction::What::Roll};
}

//----------------------------------------------------------------

TableAction
BetMaker::pauseOrGoOn()
{
    paused_ = !paused_;
    return {.what = TableAction::What::PauseBuddyRolls, .pause = paused_};
}

//----------------------------------------------------------------

void
BetMaker::pressInAir(sf::Vector2f point)
{
    if (windows_.under(point) == diceRoll) (void) windows_.press(point);
    if (!diceWindow().isHeld()) dice_.skip();
}

//----------------------------------------------------------------

bool
BetMaker::holdRoll(const ShownTable& shown, ShownTable& newer)
{
    const bool before = dice_.inAir();
    if (!dice_.hold(shown, newer, hands_)) return false;
    if (!before)
    {
        rolled_.reset();
        closeMenus();
        windows_.open(diceRoll, dice_.title());
    }
    return true;
}

//----------------------------------------------------------------

std::optional<ShownTable>
BetMaker::takeLanded()
{
    if (dice_.isOver() && !diceWindow().isHeld()) windows_.close(diceRoll);
    return dice_.takeLanded();
}

//----------------------------------------------------------------

TableAction
BetMaker::click(const ShownTable& table, sf::Vector2f point)
{
    const ShownOffer* offer = offerAt(table, point);
    return offer ? bet(table, *offer) : TableAction{};
}

//----------------------------------------------------------------

TableAction
BetMaker::bet(const ShownTable& table, const ShownOffer& offer)
{
    const BetPlan does = plan(table, offer);
    if (does.click != BetPlan::Click::Bets)
    {
        tell({does.words, false});
        alarm_ = does.click != BetPlan::Click::NotAllowed;
        return {};
    }
    return {TableAction::What::Bet, orderFor(offer, does.total)};
}

//----------------------------------------------------------------
//
// Like a click there. When only the amount is missing it is asked for, because
// the hand is on the keys.
//
TableAction
BetMaker::betByKey(const ShownTable& table, BetName name)
{
    const ShownOffer* offer = findOffer(table, {name, 0});
    const TableSpot*  spot  = layout_.find(name);
    if (!offer || !spot) return {};
    notice_.reset();
    alarm_ = false;
    const bool missing = plan(table, *offer).click == BetPlan::Click::NeedsChips &&
                         offer->current == 0;
    if (!missing) return bet(table, *offer);
    entry_.open(BetEntry::Kind::Amount, table, *offer, spot->area.getCenter());
    return {};
}

//----------------------------------------------------------------

void
BetMaker::pressRight(const ShownTable& table, sf::Vector2f point)
{
    if (dice_.inAir())
    {
        dice_.skip();
        return;
    }
    if (isTyping()) return;  // What was typed is not lost
    notice_.reset();
    alarm_ = false;
    if (topMenu_.isAsking()) return;
    closeMenus();
    if (windows_.under(point))
    {
        if (!onProgressive(point) || payouts_) return;
        const ProgressiveLayout layout(table);
        const auto box = layout.boxAt(progressiveWindow().inside(point));
        const ShownOffer* bet = box ? findOffer(table, box->row->place()) : nullptr;
        if (bet) menu_.open(*bet, point);
        return;
    }
    if (rollHistoryArea().contains(point)) rollMenu_.open(point);
    else if (const auto seat = seatAt(point))
    {
        if (table.seats[*seat]) seatMenu_.open(table.seats[*seat]->id, point);
        else                    seatMenu_.openEmpty(point);
    }
    else if (const ShownOffer* offer = offerAt(table, point)) menu_.open(*offer, point);
}

//----------------------------------------------------------------

void
BetMaker::type(char32_t character)
{
    entry_.type(character);
    seatMenu_.type(character);
    topMenu_.type(character);
}

//----------------------------------------------------------------

TableAction
BetMaker::key(const ShownTable& table, char key)
{
    if (dice_.inAir())
    {
        dice_.skip();
        return {};
    }
    if (entry_.isOpen()) return entry_.key(table, key);
    if (menu_.isOpen())
    {
        notice_.reset();
        const ShownOffer* about = menuOffer(table);
        return chosen(table, about, menu_.key(table, key));
    }
    if (rollMenu_.isOpen())
    {
        notice_.reset();
        return chosen(rollMenu_.key(table, key));
    }
    if (seatMenu_.isOpen())
    {
        notice_.reset();
        return chosen(seatMenu_.key(table, key));
    }
    if (topMenu_.isOpen())
    {
        notice_.reset();
        return chosen(table, topMenu_.key(table, key));
    }
    if (key == 't' && progressiveWindow().isOpen()) payouts_ = !payouts_;
    else if (const auto name = TopMenu::nameFor(key)) topMenu_.open(*name);
    else if (key == MenuItem::escape)
    {
        if (payouts_ && windows_.front() == progressive) payouts_ = false;
        else if (windows_.front()) windows_.closeFront();
        else focusOn("");
    }
    switch (key)
    {
        case 'r': return roll();
        case 'u':
            if (const std::string why = whyNoPause(table); !why.empty())
            {
                tell({why, false});
                return {};
            }
            return pauseOrGoOn();
        case 'p': return betByKey(table, BetName::PassLine);
        case 'c': return betByKey(table, BetName::Come);
        case 'd': return betByKey(table, BetName::DontPass);
        case 'k': return betByKey(table, BetName::DontCome);
        case 'q':
            if (const std::string why = topMenu_.openQuickBets(table); !why.empty())
            {
                tell({why, false});
            }
            return {};
        default:  return {};
    }
}

//----------------------------------------------------------------

void
BetMaker::toggleProgressive()
{
    windows_.toggle(progressive);
    payouts_ = false;
}

//----------------------------------------------------------------

std::vector<RollMenu::Window>
BetMaker::openRollWindows() const
{
    std::vector<RollMenu::Window> open;
    if (deepRollsWindow().isOpen()) open.push_back(RollMenu::Window::DeepRolls);
    return open;
}

//----------------------------------------------------------------

TableAction
BetMaker::chosen(const RollMenu::Choice& choice)
{
    if (choice.window == RollMenu::Window::DeepRolls) windows_.toggle(deepRolls);
    if (choice.statistics) statistics_ = StatsRequest{{}, choice.statistics};
    return choice.action;
}

//----------------------------------------------------------------

TableAction
BetMaker::chosen(const SeatMenu::Choice& choice)
{
    if (!choice.whyNot.empty()) tell({choice.whyNot, false});
    if (choice.show == SeatMenu::Show::OnlyThis) focusOn(choice.playerId);
    if (choice.show == SeatMenu::Show::All)      focusOn("");
    if (choice.statistics)
    {
        statistics_ = StatsRequest{{StatsSubject::Kind::Player, choice.playerId}};
    }
    return choice.action;
}

//----------------------------------------------------------------

TableAction
BetMaker::chosen(const ShownTable& table, const TopMenu::Choice& choice)
{
    using Does = TopMenu::Does;
    if (!choice.whyNot.empty()) tell({choice.whyNot, false});
    switch (choice.does)
    {
        case Does::Nothing:      break;
        case Does::Progressive:  toggleProgressive(); break;
        case Does::DeepRolls:    windows_.toggle(deepRolls); break;
        case Does::DiceStats:    statistics_ = StatsRequest{{}, StatsPage::Dice}; break;
        case Does::ShooterHands: statistics_ = StatsRequest{{}, StatsPage::Hands}; break;
        case Does::TableStatistics:
            statistics_ = StatsRequest{};
            break;
        case Does::PlayerStatistics:
            statistics_ = StatsRequest{{StatsSubject::Kind::Player, table.userId}};
            break;
        case Does::HotKeys:      windows_.toggle(hotKeys); break;
        case Does::QuickStart:   help_ = HelpPage::Round; break;
        case Does::BasicRules:   help_ = HelpPage::Rules; break;
        case Does::UserGuide:    help_ = HelpPage::UserGuide; break;
        case Does::About:        help_ = HelpPage::About; break;
        case Does::OnlyMyBets:   focusOn(table.userId); break;
        case Does::AllBets:      focusOn(""); break;
        case Does::BetTips:      tips_ = !tips_; break;
        case Does::PauseBuddies: return pauseOrGoOn();
    }
    if (choice.diceStay) dice_.setStay(*choice.diceStay);
    if (choice.hand)
    {
        HandLook look = hands_.lookOf(table.userId);
        look.style = choice.hand.style.value_or(look.style);
        look.skin  = choice.hand.skin.value_or(look.skin);
        hands_.set(table.userId, look);
    }
    if (choice.action.what == TableAction::What::ApplyQuickBet && !focus_.empty())
    {
        const auto it = std::ranges::find(table.quickBets, choice.action.quickBet.entry,
                                          &ShownQuickBet::name);
        if (it != table.quickBets.end())
        {
            for (const auto& bet : it->each) fresh_.push_back(bet.place);
        }
    }
    return choice.action;
}

//----------------------------------------------------------------

std::optional<StatsRequest>
BetMaker::takeStatistics()
{
    return std::exchange(statistics_, std::nullopt);
}

//----------------------------------------------------------------

std::optional<HelpPage>
BetMaker::takeHelp()
{
    return std::exchange(help_, std::nullopt);
}

//----------------------------------------------------------------

TopMenu::Marks
BetMaker::marks() const
{
    return {.progressive  = progressiveWindow().isOpen(),
            .deepRolls    = deepRollsWindow().isOpen(),
            .hotKeys      = hotKeysWindow().isOpen(),
            .betTips      = tips_,
            .paused       = paused_,
            .diceStay     = dice_.stay(),
            .hand         = hands_.lookOf(userId_)};
}

//----------------------------------------------------------------

void
BetMaker::closeMenus()
{
    entry_.close();
    menu_.close();
    rollMenu_.close();
    seatMenu_.close();
    topMenu_.close();
}

//----------------------------------------------------------------

TableAction
BetMaker::closeGame()
{
    if (topMenu_.isAsking()) return {TableAction::What::Quit};
    closeMenus();
    topMenu_.askQuit();
    return {};
}

//----------------------------------------------------------------

void
BetMaker::focusOn(const std::string& playerId)
{
    focus_ = playerId;
    fresh_.clear();
}

//----------------------------------------------------------------

void
BetMaker::ordered(const TableAction& action)
{
    if (action.what == TableAction::What::Bet && !focus_.empty())
    {
        fresh_.push_back(action.bet.place());
    }
}

//----------------------------------------------------------------

bool
BetMaker::applyFocus(ShownTable& table) const
{
    const auto seat = focus_.empty() ? std::nullopt : seatOf(table, focus_);
    if (table.focus == seat && table.fresh == fresh_) return false;
    table.focus = seat;
    table.fresh = fresh_;
    return true;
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
    seatMenu_.tableChanged(now);
    hands_.meet(now);
    userId_ = now.userId;
    if (!focus_.empty() && !seatOf(now, focus_)) focusOn("");
    const bool switched = before.userId != now.userId;
    if (before.rolls == now.rolls && before.name == now.name && !switched) return;
    rolled_.reset();
    fresh_.clear();
    seatMenu_.close();
    topMenu_.rolled();
    strip_.clear();
    menu_.close();
    entry_.close();
    rollMenu_.close();
    notice_.reset();
    const auto& user = now.seats[ShownTable::userSeat];
    if (switched && !before.userId.empty() && user)
    {
        tell({"You are now playing as " + user->name, true});
    }
}

//----------------------------------------------------------------

const ShownOffer*
BetMaker::offerAt(const ShownTable& table, sf::Vector2f point) const
{
    if (windows_.under(point))
    {
        if (!onProgressive(point) || payouts_) return nullptr;
        const ProgressiveLayout layout(table);
        const auto box = layout.boxAt(progressiveWindow().inside(point));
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
    if (!point) return;
    windows_.drag(*point);
    topMenu_.hover(*point);
}

//----------------------------------------------------------------

void
BetMaker::draw(Canvas& canvas, const ShownTable& table) const
{
    drawTable(canvas, table);
    windows_.draw(canvas, style_, mouse_, [&](Canvas& inside, std::size_t window)
    {
        switch (window)
        {
            case progressive:  drawProgressive(inside, table); break;
            case deepRolls:    DeepRolls::draw(inside, style_, table); break;
            case hotKeys:      HotKeys::draw(inside, style_); break;
            case diceRoll:     DiceScene::draw(inside, style_, dice_); break;
            default:           break;
        }
    });
    if (menuOpen())
    {
        menu_.draw(canvas, style_, table, mouse_);
        entry_.draw(canvas, style_, table, mouse_);
        rollMenu_.draw(canvas, style_, table, openRollWindows(), mouse_);
        seatMenu_.draw(canvas, style_, table, mouse_);
        topMenu_.draw(canvas, style_, table, marks(), mouse_);
    }
    drawNotice(canvas);
    if (!menuOpen() && !windows_.isHeld()) drawTips(canvas, table);
}

//----------------------------------------------------------------

void
BetMaker::drawProgressive(Canvas& canvas, const ShownTable& table) const
{
    if (payouts_) drawPayouts(canvas, style_, table);
    else          drawProgressiveBoard(canvas, style_, table, litPlace(table));
    drawPayoutsButton(canvas, style_, payouts_,
                      mouse_ && !menuOpen() && onProgressive(*mouse_) &&
                      payoutsButton().contains(progressiveWindow().inside(*mouse_)));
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
    if (!mouse_ || dice_.inAir() || windows_.isHeld() || !onProgressive(*mouse_))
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
    const bool covered = mouse_ && windows_.under(*mouse_);
    const auto mouse   = covered ? std::nullopt : mouse_;
    strip_.draw(canvas, style_, mouse, table.canUndo, flashing());
    topMenu_.drawNames(canvas, style_, menuOpen() && !topMenu_.isOpen() ? std::nullopt : mouse);
    RollFace face{.rolling = dice_.inAir()};
    const auto shooter = std::ranges::find_if(table.seats, [](const auto& seat)
    {
        return seat && seat->isShooter;
    });
    if (countdown_.isOn() && shooter != table.seats.end())
    {
        face.who     = (*shooter)->name;
        face.seconds = countdown_.seconds();
        face.part    = countdown_.part();
        face.paused  = countdown_.isPaused();
    }
    drawRollButton(canvas, style_, face, mouse && rollButton().contains(*mouse));
    if (canPauseBuddies(table))
    {
        drawPauseButton(canvas, style_, paused_, mouse && pauseButton().contains(*mouse));
    }
    drawFocusButton(canvas, style_, table, mouse && !menuOpen() && focusButton().contains(*mouse));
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
    const ShownOffer* offer = mouse && !dice_.inAir() ? offerAt(table, *mouse) : nullptr;
    if (offer && plan(table, *offer).click != BetPlan::Click::NotAllowed)
    {
        lightUp(canvas, table, *layout_.spotAt(*mouse));
    }
}

//----------------------------------------------------------------

void
BetMaker::drawWindowTips(Canvas& canvas, const ShownTable& table, sf::Vector2f mouse) const
{
    if (!onProgressive(mouse) || payouts_) return;
    const ProgressiveLayout layout(table);
    const sf::Vector2f      at = progressiveWindow().inside(mouse);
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
}

//----------------------------------------------------------------

void
BetMaker::drawTips(Canvas& canvas, const ShownTable& table) const
{
    if (!mouse_ || dice_.inAir()) return;
    const sf::Vector2f mouse = *mouse_;
    if (windows_.under(mouse))
    {
        drawWindowTips(canvas, table, mouse);
        return;
    }
    if (TableLayout::progressiveTitle.contains(mouse))
    {
        if (tips_) drawProgressiveTip(canvas, style_, table, progressiveWindow().isOpen(), mouse);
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
    constexpr float seconds = 5.0f;    // And more for each line below the first
    constexpr float widest  = 1100.0f;
    constexpr float spacing = 28.0f;
    constexpr float bottom  = 974.0f;
    if (!notice_) return;

    const Gradient& color = notice_->good ? style_.gold : style_.lose;
    const TextLook  first{Face::TextBold, 22.0f, color};
    const TextLook  rest{Face::Text, 20.0f, style_.white};
    std::vector<std::pair<std::string, TextLook>> lines;
    std::istringstream parts(notice_->words);
    for (std::string part; std::getline(parts, part); )
    {
        const TextLook& look  = lines.empty() ? first : rest;
        const auto      width = [&](const std::string& word)
        {
            return canvas.textWidth(word, look);
        };
        for (const std::string& line : foldEvenly(part, widest, width))
        {
            lines.push_back({line, look});
        }
    }
    if (lines.empty()) return;
    const float more = static_cast<float>(lines.size() - 1);
    if (told_.getElapsedTime().asSeconds() > seconds + 2.0f * more) return;

    sf::Vector2f size{0.0f, 44.0f + spacing * more};
    for (const auto& [words, look] : lines)
    {
        size.x = std::max(size.x, canvas.textWidth(words, look) + 40.0f);
    }
    const sf::FloatRect area{{(TableLayout::screen.x - size.x) / 2.0f, bottom - size.y}, size};
    canvas.box(area, style_.bar, 10.0f);
    canvas.frame(area, color, 2.5f, 10.0f);
    float y = area.position.y + 30.0f;
    for (const auto& [words, look] : lines)
    {
        canvas.text(words, {area.getCenter().x, y}, look);
        y += spacing;
    }
}

//----------------------------------------------------------------

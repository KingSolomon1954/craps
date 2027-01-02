//----------------------------------------------------------------
//
// File: BetMaker.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/Notice.h>
#include <gui/model/RollCountdown.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetEntry.h>
#include <gui/table/BetMenu.h>
#include <gui/table/BetPlan.h>
#include <gui/table/ChipStrip.h>
#include <gui/help/HelpPage.h>
#include <gui/table/HotKeys.h>
#include <gui/animation/DiceShow.h>
#include <gui/animation/PlayerHands.h>
#include <gui/table/RollMenu.h>
#include <gui/table/SeatMenu.h>
#include <gui/table/TableLayout.h>
#include <gui/table/TopMenu.h>
#include <gui/core/GuiMemory.h>
#include <gui/windows/WindowStack.h>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

class BetMaker
{
public:
    /// @name Lifecycle
    /// @{
    explicit BetMaker(const TableStyle& style);
    /// @}

    /// @name Modifiers
    /// @{
    void moveMouse(std::optional<sf::Vector2f> point);
    void release() { windows_.release(); }
    TableAction press(const ShownTable& table, sf::Vector2f point);
    void pressRight(const ShownTable& table, sf::Vector2f point);
    void type(char32_t character);
    TableAction key(const ShownTable& table, char key);
    TableAction closeGame();         ///< Asks first, but not a second time
    void tell(const Notice& notice);
    void hear(const Ctrl::UslAutoRollTimer& news) { countdown_.hear(news); }
    void recall(const GuiMemory& memory);
    void setPixels(float scale);     ///< For one design unit
    bool holdRoll(const ShownTable& shown, ShownTable& newer);   ///< See DiceShow::hold()
    std::optional<ShownTable> takeLanded();
    void tableChanged(const ShownTable& before, const ShownTable& now);
    void ordered(const TableAction& action);
    bool applyFocus(ShownTable& table) const;   ///< True when it changes what shows
    std::optional<StatsRequest> takeStatistics();   ///< What to show, once
    std::optional<HelpPage> takeHelp();             ///< The same
    /// @}

    /// @name Observers
    /// @{
    bool menuOpen() const
    {
        return menu_.isOpen() || entry_.isOpen() || rollMenu_.isOpen() ||
               seatMenu_.isOpen() || topMenu_.isOpen();
    }
    bool isTyping() const
    {
        return entry_.isTyping() || seatMenu_.isTyping() || topMenu_.isTyping();
    }
    const FloatingWindow& progressiveWindow() const { return windows_.at(progressive); }
    const FloatingWindow& deepRollsWindow()   const { return windows_.at(deepRolls); }
    const FloatingWindow& diceWindow()        const { return windows_.at(diceRoll); }
    bool diceInAir() const { return dice_.inAir(); }
    const RollCountdown& countdown() const { return countdown_; }
    const FloatingWindow& hotKeysWindow()      const { return windows_.at(hotKeys); }
    GuiMemory memory() const;
    bool onPayouts() const { return payouts_; }
    bool tipsOn() const { return tips_; }
    Gen::Money chips() const { return strip_.amount(); }
    const ShownOffer* offerAt(const ShownTable& table, sf::Vector2f point) const;
    const std::optional<Notice>& notice() const { return notice_; }
    BetPlan plan(const ShownTable& table, const ShownOffer& offer) const;
    void draw(Canvas& canvas, const ShownTable& table) const;
    /// @}

private:
    static constexpr std::size_t progressive  = 0; ///< In windows_
    static constexpr std::size_t deepRolls    = 1;
    static constexpr std::size_t hotKeys      = 2;
    static constexpr std::size_t diceRoll     = 3;

    TableStyle  style_;
    TableLayout layout_;
    ChipStrip   strip_;
    BetMenu     menu_;
    BetEntry    entry_;
    RollMenu    rollMenu_;
    SeatMenu    seatMenu_;
    TopMenu     topMenu_;
    WindowStack windows_;
    DiceShow    dice_;
    PlayerHands hands_;
    std::string userId_;                 ///< Of the table seen last
    RollCountdown countdown_;            ///< Until a buddy rolls
    bool        paused_ = false;         ///< By the user. An open menu is not that.
    std::optional<sf::Clock> rolled_;    ///< Asked for a roll that is not there yet
    std::optional<sf::Vector2f> mouse_;  ///< Nothing when outside the window
    std::optional<Notice> notice_;
    sf::Clock             told_;         ///< Since the notice came

    bool                  alarm_ = false; ///< The amount was wrong
    bool                  tips_  = true;  ///< For the places to bet

    bool payouts_ = false;                ///< The window is on that page

    std::string           focus_;         ///< The player whose bets show alone, or empty
    std::vector<BetPlace> fresh_;         ///< Bets of the user since then, until a roll
    std::optional<StatsRequest> statistics_;  ///< Asked for, and not taken yet
    std::optional<HelpPage>     help_;        ///< The same

    bool flashing() const;
    TableAction roll();
    TableAction pauseOrGoOn();
    void pressInAir(sf::Vector2f point);
    bool onProgressive(sf::Vector2f point) const { return windows_.under(point) == progressive; }
    void toggleProgressive();
    void closeMenus();
    TopMenu::Marks marks() const;
    std::vector<RollMenu::Window> openRollWindows() const;
    void drawWindowTips(Canvas& canvas, const ShownTable& table, sf::Vector2f mouse) const;
    void drawProgressive(Canvas& canvas, const ShownTable& table) const;
    TableAction click(const ShownTable& table, sf::Vector2f point);
    TableAction bet(const ShownTable& table, const ShownOffer& offer);
    TableAction betByKey(const ShownTable& table, BetName name);
    std::optional<BetPlace> litPlace(const ShownTable& table) const;
    TableAction chosen(const ShownTable& table, const ShownOffer* offer,
                       const BetMenu::Choice& choice);
    TableAction chosen(const RollMenu::Choice& choice);
    TableAction chosen(const SeatMenu::Choice& choice);
    TableAction chosen(const ShownTable& table, const TopMenu::Choice& choice);
    void focusOn(const std::string& playerId);
    const ShownOffer* menuOffer(const ShownTable& table) const;
    void lightUp(Canvas& canvas, const ShownTable& table, const TableSpot& spot) const;
    void drawNotice(Canvas& canvas) const;
    void drawTable(Canvas& canvas, const ShownTable& table) const;
    void drawTips(Canvas& canvas, const ShownTable& table) const;
};

/*-----------------------------------------------------------*//**

@class BetMaker

@brief The user's side of betting: the chips picked, and what the mouse is on.

@li press() takes a click and gives what the user asked for with it. Asking
    the Controller is left to the caller. key() does the same for a key, a
    character in lower case.
@li pressRight() opens the menu of the location. While a menu is open it takes
    every click and key, and there are no tips.
@li Some items of the menu open a BetEntry, which counts as a menu. While
    isTyping() the text goes to type(), and key() takes only Enter, Backspace
    and Escape.
@li A roll closes the menu, because it was about the bets before it.
@li tell() shows a notice above the strip, such as why a bet was refused. It
    goes away after a few seconds, or with the next click or roll.
@li It is drawn over the table for every frame, so moving the mouse does
    not draw the table again.
@li A location lights up when a bet there is allowed now, and for no other
    reason. The tip says what a click would do.
@li A click that cannot bet gives a notice that says why. When the chips are
    the reason, the amount in the strip flashes.
@li The keys p, c, d and k do what a click on Pass Line, Come, Don't Pass and
    Don't Come does. Without chips and a last fill they ask for the amount. The q key opens the
    list of QuickBets.
@li The names in the top bar open a TopMenu, and so do the keys g, b, v, s and h.
    closeGame() is for when the window is closed.
@li The title of the progressive strip, and the View menu, open and close the
    window of the progressive bets. It is over the table and takes the clicks
    there. Play goes on while it is open. The first box of a bet in it works like
    a location of the felt, and the right button works on all of its boxes.
@li The button in that window, and the t key, change to the page of the payouts
    and back. It takes no bets. Escape goes back too, and then closes.
@li The right button on the roll history opens its menu, which opens and closes the
    window of the last 120 rolls. Where windows overlap, the one clicked last is
    in front, and Escape closes that one.
@li The right button on a seat opens its menu, which can show the player's bets alone.
    The label that says so brings back the others, and so does Escape when no
    window is open. applyFocus() puts it in the copy of the table that is drawn. The user's
    own new bets, which ordered() is told of, show until the next roll.
@li memory() is what recall() needs in the next game: the check box, and where
    the windows are.
@li The check box in the corner of the rail turns the tips of the betting
    places off. The place still lights up, a click still says why it cannot
    bet, and the tips of chips, seats and the roll history stay.
@li On a chip, the user's own too, the tip says whose it is instead. A click still
    bets on the location.
@li holdRoll() is for each new copy of the table. A new roll opens the dice window, and the
    copy comes back from takeLanded() when the dice lie still. Until then any click or key
    only makes them land, because a bet would be about a table that is no longer so.
    Only the dice window can be moved.
@li The second click of a double click does not roll again. Nor does a click when the
    countdown is about to end, because the buddy's own roll is as good as on its way.
@li While a buddy rolls by themselves the roll button shows the countdown, which hear() is
    for. The button beside it pauses it, and is there when buddies roll by themselves.
@li The chips are cleared after each roll, and at another table, so that
    a click then bets the last fill.

All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: BetMaker.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/Notice.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetMenu.h>
#include <gui/table/BetPlan.h>
#include <gui/table/ChipStrip.h>
#include <gui/table/TableLayout.h>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <optional>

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
    void moveMouse(std::optional<sf::Vector2f> point) { mouse_ = point; }
    TableAction press(const ShownTable& table, sf::Vector2f point);
    void pressRight(const ShownTable& table, sf::Vector2f point);
    TableAction key(const ShownTable& table, char key);
    void tell(const Notice& notice);
    void tableChanged(const ShownTable& before, const ShownTable& now);
    /// @}

    /// @name Observers
    /// @{
    bool menuOpen() const { return menu_.isOpen(); }
    bool tipsOn() const { return tips_; }
    Gen::Money chips() const { return strip_.amount(); }
    const ShownOffer* offerAt(const ShownTable& table, sf::Vector2f point) const;
    const std::optional<Notice>& notice() const { return notice_; }
    BetPlan plan(const ShownTable& table, const ShownOffer& offer) const;
    void draw(Canvas& canvas, const ShownTable& table) const;
    /// @}

private:
    TableStyle  style_;
    TableLayout layout_;
    ChipStrip   strip_;
    BetMenu     menu_;
    std::optional<sf::Vector2f> mouse_;  ///< Nothing when outside the window
    std::optional<Notice> notice_;
    sf::Clock             told_;         ///< Since the notice came

    bool                  alarm_ = false; ///< The amount was wrong
    bool                  tips_  = true;  ///< For the places to bet

    bool flashing() const;
    TableAction chosen(const BetMenu::Choice& choice);
    void lightUp(Canvas& canvas, const ShownTable& table, const TableSpot& spot) const;
    void drawNotice(Canvas& canvas) const;
};

/*-----------------------------------------------------------*//**

@class BetMaker

@brief The user's side of betting: the chips picked, and what the mouse is on.

@li press() takes a click and gives what the user asked for with it. Asking
    the Controller is left to the caller. key() does the same for a key, a
    character in lower case.
@li pressRight() opens the menu of the location. While a menu is open it takes
    every click and key, and there are no tips.
@li A roll closes the menu, because it was about the bets before it.
@li tell() shows a notice above the strip, such as why a bet was refused. It
    goes away after a few seconds, or with the next click or roll.
@li It is drawn over the table for every frame, so moving the mouse does
    not draw the table again.
@li A location lights up when a bet there is allowed now, and for no other
    reason. The tip says what a click would do.
@li A click that cannot bet gives a notice that says why. When the chips are
    the reason, the amount in the strip flashes.
@li The check box in the corner of the rail turns the tips of the betting
    places off. The place still lights up, a click still says why it cannot
    bet, and the tips of chips, seats and the roll history stay.
@li On a chip, the user's own too, the tip says whose it is instead. A click still
    bets on the location.
@li The chips are cleared after each roll, and at another table, so that
    a click then bets the last fill.

All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: BetMaker.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetPlan.h>
#include <gui/table/ChipStrip.h>
#include <gui/table/TableLayout.h>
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
    void press(sf::Vector2f point);
    void tableChanged(const ShownTable& before, const ShownTable& now);
    /// @}

    /// @name Observers
    /// @{
    Gen::Money chips() const { return strip_.amount(); }
    const ShownOffer* offerAt(const ShownTable& table, sf::Vector2f point) const;
    BetPlan plan(const ShownTable& table, const ShownOffer& offer) const;
    void draw(Canvas& canvas, const ShownTable& table) const;
    /// @}

private:
    TableStyle  style_;
    TableLayout layout_;
    ChipStrip   strip_;
    std::optional<sf::Vector2f> mouse_;  ///< Nothing when outside the window
};

/*-----------------------------------------------------------*//**

@class BetMaker

@brief The user's side of betting: the chips picked, and what the mouse is on.

@li It is drawn over the table for every frame, so moving the mouse does
    not draw the table again.
@li A location lights up when a click on it would make a bet. The tip says
    what the click would do, or why it would do nothing.
@li On another player's chip the tip says whose it is instead. A click still
    bets on the location.
@li The chips are cleared after each roll, and at another table, so that
    a click then bets the last fill.

All points are in design units.

*/

} // namespace Gui

//----------------------------------------------------------------

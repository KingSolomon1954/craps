//----------------------------------------------------------------
//
// File: BetMenu.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetEntry.h>
#include <optional>
#include <string>

namespace Gui {

class BetMenu
{
public:
    /// What choosing an item came to
    struct Choice
    {
        TableAction action{};
        std::string whyNot{};    ///< The item is grey, and the menu stays
        std::optional<BetEntry::Kind> ask{};  ///< Something to ask for first
        sf::Vector2f corner{};                ///< Where to ask, with ask
    };

    /// @name Modifiers
    /// @{
    void open(const ShownOffer& offer, sf::Vector2f corner);
    void close() { place_.reset(); }
    Choice press(const ShownTable& table, sf::Vector2f point);
    Choice key(const ShownTable& table, char key);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return place_.has_value(); }
    bool isAbout(const ShownOffer& offer) const;
    Menu menu(const ShownTable& table) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    struct Place
    {
        BetPlace     bet;
        sf::Vector2f corner;
        bool         allBets = false;  ///< On the page for all bets
    };
    std::optional<Place> place_;

    const ShownOffer* offer(const ShownTable& table) const;
    static Menu progressiveMenu(const ShownTable& table, const ShownOffer& offer);
    Choice choose(const ShownTable& table, const MenuItem& item);
};

/*-----------------------------------------------------------*//**

@class BetMenu

@brief The menu for one place to bet, opened with the right button.

@li A progressive bet has a shorter menu, without odds and flags.
@li It keeps only which place it is for. The items are made from the shown
    table each time, so they are never out of date.
@li An item closes the menu, except the one that goes to the flags of all
    bets. A grey item says why it does not apply, and the menu stays.
@li An item that needs something typed says so with ask, and leaves the asking
    to the caller.
@li Escape goes back from the flags of all bets, and closes the menu. So does
    a click outside of it.

The keys are the console's where it has one for the same thing.

*/

} // namespace Gui

//----------------------------------------------------------------

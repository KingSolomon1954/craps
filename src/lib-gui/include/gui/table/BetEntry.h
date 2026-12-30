//----------------------------------------------------------------
//
// File: BetEntry.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <gui/windows/EntryWindow.h>
#include <optional>
#include <string>

namespace Gui {

class BetEntry
{
public:
    enum class Kind { Amount, AutoOdds, QuickBet, Stats };

    /// @name Modifiers
    /// @{
    void open(Kind kind, const ShownTable& table, const ShownOffer& offer,
              sf::Vector2f corner);
    void close() { place_.reset(); }
    void type(char32_t character);
    TableAction key(const ShownTable& table, char key);
    TableAction press(const ShownTable& table, sf::Vector2f point);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return place_.has_value(); }
    bool isTyping() const { return place_ && place_->page != Page::QuickBets &&
                                   place_->page != Page::Stats; }
    bool isAbout(const ShownOffer& offer) const;
    const EntryWindow& window() const { return window_; }
    Menu quickBets(const ShownTable& table) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    enum class Page { Amount, AutoOdds, QuickBets, NewQuickBet, Stats };
    struct Place
    {
        BetName      name;
        unsigned     number;
        sf::Vector2f corner;
        Page         page;
    };
    std::optional<Place> place_;
    EntryWindow          window_;

    TableAction answer(const ShownTable& table, EntryWindow::Answer answer);
    TableAction choose(const ShownTable& table, const MenuItem& item);
    TableAction amount(const ShownTable& table, const ShownOffer& offer);
    TableAction autoOdds(const ShownOffer& offer);
    TableAction newQuickBet(const ShownTable& table, const ShownOffer& offer);
    void askName(const ShownOffer& offer);
};

/*-----------------------------------------------------------*//**

@class BetEntry

@brief What the menu of a bet opens: it asks for an amount, the AutoOdds, or the
QuickBet to save the bet in, or shows the statistics of the bet.

@li It is an EntryWindow, or for a QuickBet a Menu of those there are, with a
    window for the name of a new one. Without any it starts with the name.
@li Something wrong is said in the window, which stays open.
@li key() takes hot keys and Enter, Backspace and Escape. The text comes from
    type().
@li The statistics take no answer. Escape, Enter or any click closes them.
@li A click outside the window does nothing, so what was typed is not lost.

*/

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: SeatMenu.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <optional>
#include <string>

namespace Gui {

class SeatMenu
{
public:
    /// Whose bets are to be shown
    enum class Show { OnlyThis, All };

    /// What choosing an item came to
    struct Choice
    {
        TableAction         action{};
        std::string         whyNot{};     ///< The item is grey, and the menu stays
        std::optional<Show> show{};
        std::string         playerId{};   ///< With show
    };

    /// @name Modifiers
    /// @{
    void open(const std::string& playerId, sf::Vector2f corner);
    void close() { place_.reset(); }
    Choice press(const ShownTable& table, sf::Vector2f point);
    Choice key(const ShownTable& table, char key);
    void tableChanged(const ShownTable& now);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return place_.has_value(); }
    Menu menu(const ShownTable& table) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    struct Place
    {
        std::string  playerId;
        sf::Vector2f corner;
        bool         flags = false;  ///< On the page of the betting flags
    };
    std::optional<Place> place_;     ///< Nothing when closed

    Choice choose(const MenuItem& item);
};

/*-----------------------------------------------------------*//**

@class SeatMenu

@brief The menu of a player at the table, opened with the right button.

@li Every player's bets can be shown alone. Only the user's menu has the betting
    flags, on a second page.
@li It keeps who it is for, not the seat, because players move up when
    another one leaves. It closes when its player does.
@li Escape goes back from the flags, and closes the menu. So does a click outside
    of it.

What to show is left to the caller.

*/

} // namespace Gui

//----------------------------------------------------------------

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
#include <gui/windows/EntryWindow.h>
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
        std::string         playerId{};   ///< With show and statistics
        bool                statistics = false;  ///< Of that player
    };

    /// @name Modifiers
    /// @{
    void open(const std::string& playerId, sf::Vector2f corner);
    void openEmpty(sf::Vector2f corner);
    void close() { place_.reset(); }
    void type(char32_t character);
    Choice press(const ShownTable& table, sf::Vector2f point);
    Choice key(const ShownTable& table, char key);
    void tableChanged(const ShownTable& now);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return place_.has_value(); }
    bool isTyping() const { return place_ && place_->page == Page::Name; }
    const EntryWindow& window() const { return window_; }
    Menu menu(const ShownTable& table) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    enum class Page { Player, Flags, Players, Name, Buddies, AskSwitch, AskLeave };
    struct Place
    {
        std::string  playerId;       ///< Empty for an open seat
        sf::Vector2f corner;
        Page         page = Page::Player;
        std::string  switchTo{};     ///< With AskSwitch
    };
    std::optional<Place> place_;     ///< Nothing when closed
    EntryWindow          window_;    ///< For the name

    Menu   playerMenu(const ShownTable& table, std::size_t seat) const;
    Menu   askMenu(const ShownTable& table, const ShownPlayer& player) const;
    Choice choose(const ShownTable& table, const MenuItem& item);
    Choice choosePlayer(const ShownTable& table, char key);
    Choice chooseName(const ShownTable& table, EntryWindow::Answer answer);
    Choice order(TableAction::What what, const std::string& id,
                 const std::string& name = {});
};

/*-----------------------------------------------------------*//**

@class SeatMenu

@brief The menu of a seat at the table, opened with the right button.

@li Every player's bets can be shown alone, and has statistics. Only the user's menu has the betting
    flags, the switch to another player and the new name. Only a buddy's has
    leaving the table.
@li An open seat has the list of the buddies who can join.
@li It asks first when bets would come down.
@li It keeps who it is for, not the seat, because players move up when
    another one leaves. It closes when its player does.
@li Escape goes back from another page, and closes the menu. A click outside
    of it closes it from any page, except where a name is typed.

What to show is left to the caller.

*/

} // namespace Gui

//----------------------------------------------------------------

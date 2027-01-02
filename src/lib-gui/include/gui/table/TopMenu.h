//----------------------------------------------------------------
//
// File: TopMenu.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BuddyPages.h>
#include <gui/table/HandItems.h>
#include <gui/table/PlayerPages.h>
#include <gui/table/QuickBetEditor.h>
#include <gui/table/TablePages.h>
#include <gui/windows/EntryWindow.h>
#include <optional>
#include <string>

namespace Gui {

class TopMenu
{
public:
    enum class Name { Game, Betting, View, Stats, Help };

    /// What is left to the caller
    enum class Does
    {
        Nothing, Progressive, DeepRolls, ShooterHands, DiceStats,
        TableStatistics, PlayerStatistics, OnlyMyBets, AllBets, BetTips, HotKeys,
        PauseBuddies,
        QuickStart, BasicRules, UserGuide, About
    };

    /// What the dots of the menus need, apart from the table
    struct Marks
    {
        bool progressive  = false;   ///< The windows that are open
        bool deepRolls    = false;
        bool hotKeys      = false;
        bool betTips      = false;
        bool paused       = false;   ///< The user paused the buddies
        float diceStay    = 0.0f;    ///< In seconds
        HandLook hand{};             ///< The user's
    };

    /// What choosing an item came to
    struct Choice
    {
        TableAction action{};
        std::string whyNot{};        ///< The item is grey, and the menu stays
        Does        does = Does::Nothing;
        std::optional<float> diceStay{};   ///< Chosen, in seconds
        HandChange  hand{};          ///< Chosen for the user
    };

    /// @name Modifiers
    /// @{
    void open(Name name);
    std::string openQuickBets(const ShownTable& table);  ///< Or why there is no list
    void askQuit(std::optional<sf::Vector2f> corner = std::nullopt);
    void close() { place_.reset(); }
    void hover(sf::Vector2f point);
    void rolled();
    Choice press(const ShownTable& table, sf::Vector2f point);
    Choice key(const ShownTable& table, char key);
    void type(char32_t character);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return place_.has_value(); }
    bool isTyping() const
    {
        return place_ && (pages() ? pages()->isTyping()
                                  : place_->page == Page::AutoOddsAmount);
    }
    bool isAsking() const { return place_ && place_->page == Page::AskQuit; }
    Menu menu(const ShownTable& table, const Marks& marks) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              const Marks& marks, std::optional<sf::Vector2f> mouse) const;
    void drawNames(Canvas& canvas, const TableStyle& style,
                   std::optional<sf::Vector2f> mouse) const;
    static sf::FloatRect       area(Name name);
    static std::optional<Name> nameAt(sf::Vector2f point);
    static std::optional<Name> nameFor(char key);
    /// @}

private:
    enum class Page
    {
        Main, Formats, Animation, DiceStay, Hand, Flags, QuickBets, AutoOdds, AutoOddsBet,
        AutoOddsAmount, AskClear, EditQuickBets, TakeDown, AskTakeDownAll, Players, Buddies, Tables, AskQuit
    };
    struct Place
    {
        Name         name;
        sf::Vector2f corner;
        Page         page   = Page::Main;
        bool         direct = false;           ///< There is no main page to go back to
        BetName      bet    = BetName::Invalid;  ///< Whose AutoOdds
        unsigned     point  = 0;               ///< 0 for all
    };
    std::optional<Place> place_;     ///< Nothing when closed
    EntryWindow          window_;    ///< For the AutoOdds of a point
    QuickBetEditor       quickBets_; ///< For the page EditQuickBets
    PlayerPages          players_;   ///< For the page of that name, as the next two
    BuddyPages           buddies_;
    TablePages           tables_;

    const MenuPages*   pages() const;    ///< Of the page now, nullptr for the others
    MenuPages*         pages();
    const EntryWindow& window() const;
    EntryWindow&       window();
    Choice openPages(Page page);
    Choice choose(const ShownTable& table, const MenuItem& item);
    Choice chooseAutoOdds(const ShownTable& table, char key);
    Choice answer(const ShownTable& table, EntryWindow::Answer answer);
    void   askAmount(const ShownTable& table, char key);
    Choice chooseMain(char key);
    void   back();
};

/*-----------------------------------------------------------*//**

@class TopMenu

@brief The names at the left of the top bar, and the menu below one of them.

@li With a menu open, the mouse over another name opens that one instead. A
    click on the name of the open one closes it.
@li Keys are those of the console where there is one. Each name opens with its first
    letter in lower case.
@li Escape goes back from another page, and closes the menu. So does a click outside
    of it.
@li The list of QuickBets can be opened by itself, with openQuickBets(). Choosing
    one applies it.
@li The pages to change the QuickBets, for the players, the buddies and the tables are
    MenuPages. They stay after a change, except when the player or the table is
    another one.
@li The pages of the AutoOdds show what is set, and stay when something is
    changed. An amount is typed: then isTyping(), and the text goes to type().
@li The question whether to quit is a page of it. It does not need the menu:
    closing the window asks as well. It stays during a roll.

*/

} // namespace Gui

//----------------------------------------------------------------

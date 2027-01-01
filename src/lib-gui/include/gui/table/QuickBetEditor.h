//----------------------------------------------------------------
//
// File: QuickBetEditor.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/windows/EntryWindow.h>
#include <cstddef>
#include <string>

namespace Gui {

class QuickBetEditor
{
public:
    /// @name Modifiers
    /// @{
    void open() { page_ = Page::Entries; }
    bool back();                     ///< False when there is no page before this one
    TableAction choose(const ShownTable& table, char key);
    TableAction answer(const ShownTable& table, EntryWindow::Answer answer);
    EntryWindow& window() { return window_; }
    /// @}

    /// @name Observers
    /// @{
    bool isTyping() const { return page_ == Page::Name || page_ == Page::Amount; }
    const EntryWindow& window() const { return window_; }
    Menu menu(const ShownTable& table) const;
    /// @}

private:
    enum class Page { Entries, Entry, Name, Bet, Amount, AskDelete };

    Page        page_ = Page::Entries;
    std::string entry_;              ///< Its name
    std::size_t bet_  = 0;           ///< Which of the entry
    EntryWindow window_;

    const ShownQuickBet* entry(const ShownTable& table) const;
    Menu entryMenu(const ShownQuickBet& entry) const;
    Menu betMenu(const ShownQuickBet& entry) const;
    TableAction change(TableAction::What what) const;
    TableAction rename(const ShownTable& table);
    TableAction setAmount();
};

/*-----------------------------------------------------------*//**

@class QuickBetEditor

@brief The pages to change the user's QuickBets: rename or delete one, and change
the amount of a bet in it or take the bet out.

It is a part of TopMenu, which places it on the screen and gives it the clicks and
keys. After a change the page before shows what became of it. Bets are added on the
table, with the menu of a bet.

An entry keeps at least one bet, so the only one cannot be taken out.

*/

} // namespace Gui

//----------------------------------------------------------------

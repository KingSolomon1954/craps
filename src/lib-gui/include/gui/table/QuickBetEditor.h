//----------------------------------------------------------------
//
// File: QuickBetEditor.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/table/MenuPages.h>
#include <cstddef>
#include <string>

namespace Gui {

class QuickBetEditor : public MenuPages
{
public:
    /// @name Modifiers
    /// @{
    void open() override { page_ = Page::Entries; }
    bool back() override;
    TableAction choose(const ShownTable& table, char key) override;
    TableAction answer(const ShownTable& table, EntryWindow::Answer answer) override;
    /// @}

    /// @name Observers
    /// @{
    bool isTyping() const override { return page_ == Page::Name || page_ == Page::Amount; }
    Menu menu(const ShownTable& table) const override;
    /// @}

private:
    enum class Page { Entries, Entry, Name, Bet, Amount, AskDelete };

    Page        page_ = Page::Entries;
    std::string entry_;              ///< Its name
    std::size_t bet_  = 0;           ///< Which of the entry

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

After a change the page before shows what became of it. Bets are added on the
table, with the menu of a bet.

An entry keeps at least one bet, so the only one cannot be taken out.

*/

} // namespace Gui

//----------------------------------------------------------------

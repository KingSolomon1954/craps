//----------------------------------------------------------------
//
// File: BuddyPages.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/table/MenuPages.h>
#include <string>

namespace Gui {

class BuddyPages : public MenuPages
{
public:
    /// @name Modifiers
    /// @{
    void open() override { page_ = Page::List; }
    bool back() override;
    TableAction choose(const ShownTable& table, char key) override;
    TableAction answer(const ShownTable& table, EntryWindow::Answer answer) override;
    /// @}

    /// @name Observers
    /// @{
    bool isTyping() const override { return page_ == Page::AskNumber; }
    Menu menu(const ShownTable& table) const override;
    /// @}

private:
    enum class Page { List, Buddy, AskLeave, Rolls, AskNumber };

    Page        page_ = Page::List;
    std::string id_;                 ///< Of the buddy
    char        number_ = 0;         ///< The key of the one that is typed

    Menu listMenu(const ShownTable& table) const;
    TableAction chooseRolls(const ShownTable& table, char key);
};

/// Why the buddies' rolls cannot be paused, or empty
std::string whyNoPause(const ShownTable& table);
inline bool canPauseBuddies(const ShownTable& table) { return whyNoPause(table).empty(); }

/*-----------------------------------------------------------*//**

@class BuddyPages

@brief The pages for the buddies: who is at the table, and for each whether they
join or leave it, and bet or only watch.

Those at the table come first in the list. The pages stay open, so several buddies
can be seated one after the other.

The page Buddy Rolls is about all of them: whether they roll by themselves when they have
the dice, how long they wait, and when they stop because nobody is there.

*/

} // namespace Gui

//----------------------------------------------------------------

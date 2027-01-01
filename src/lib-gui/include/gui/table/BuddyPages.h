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
    TableAction answer(const ShownTable&, EntryWindow::Answer) override { return {}; }
    /// @}

    /// @name Observers
    /// @{
    bool isTyping() const override { return false; }
    Menu menu(const ShownTable& table) const override;
    /// @}

private:
    enum class Page { List, Buddy, AskLeave };

    Page        page_ = Page::List;
    std::string id_;                 ///< Of the buddy

    Menu listMenu(const ShownTable& table) const;
};

/*-----------------------------------------------------------*//**

@class BuddyPages

@brief The pages for the buddies: who is at the table, and for each whether they
join or leave it, and bet or only watch.

Those at the table come first in the list. The pages stay open, so several buddies
can be seated one after the other.

*/

} // namespace Gui

//----------------------------------------------------------------

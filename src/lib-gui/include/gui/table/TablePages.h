//----------------------------------------------------------------
//
// File: TablePages.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/table/MenuPages.h>
#include <string>

namespace Gui {

class TablePages : public MenuPages
{
public:
    /// @name Modifiers
    /// @{
    void open() override { page_ = Page::Tables; }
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
    enum class Page { Tables, Follow, AskSwitch };

    Page        page_ = Page::Tables;
    std::string id_;                 ///< The table to go to
    std::string name_;

    Menu        tablesMenu(const ShownTable& table) const;
    Menu        followMenu(const ShownTable& table) const;
    Menu        askMenu(const ShownTable& table) const;
    TableAction order(bool buddiesFollow) const;
};

/*-----------------------------------------------------------*//**

@class TablePages

@brief The pages to go to another table, and to set what the buddies do then.

It asks first when the user has bets, which come down. The same question settles
whether the buddies come along, when that is to be asked each time.

*/

} // namespace Gui

//----------------------------------------------------------------

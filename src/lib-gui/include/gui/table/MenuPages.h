//----------------------------------------------------------------
//
// File: MenuPages.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/windows/EntryWindow.h>

namespace Gui {

class MenuPages
{
public:
    /// @name Lifecycle
    /// @{
    virtual ~MenuPages() = default;
    /// @}

    /// @name Modifiers
    /// @{
    virtual void open() = 0;         ///< At the first page
    virtual bool back() = 0;         ///< False when there is no page before this one
    /// Only for keys of the menu now, and not for its grey items or Escape
    virtual TableAction choose(const ShownTable& table, char key) = 0;
    virtual TableAction answer(const ShownTable& table, EntryWindow::Answer answer) = 0;
    EntryWindow& window() { return window_; }
    /// @}

    /// @name Observers
    /// @{
    virtual bool isTyping() const = 0;
    virtual Menu menu(const ShownTable& table) const = 0;
    const EntryWindow& window() const { return window_; }
    /// @}

protected:
    EntryWindow window_;
};

/*-----------------------------------------------------------*//**

@class MenuPages

@brief Pages of a menu in the top bar that belong together, such as those to
change the QuickBets.

They are a part of TopMenu, which places them on the screen and gives them the
clicks and keys. While isTyping(), the window is shown instead of the menu, and
its answer goes to answer().

*/

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: PlayerPages.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/table/MenuPages.h>
#include <string>

namespace Gui {

class PlayerPages : public MenuPages
{
public:
    /// @name Modifiers
    /// @{
    void open() override { page_ = Page::Main; }
    bool back() override;
    TableAction choose(const ShownTable& table, char key) override;
    TableAction answer(const ShownTable& table, EntryWindow::Answer answer) override;
    /// @}

    /// @name Observers
    /// @{
    bool isTyping() const override;
    Menu menu(const ShownTable& table) const override;
    /// @}

private:
    enum class Page { Main, Switch, AskSwitch, Rename, NewName, NewAbout, Delete, AskDelete };

    Page        page_ = Page::Main;
    PlayerOrder who_;                ///< Whom a question is about, or the new player

    TableAction chooseMain(const ShownTable& table, char key);
    TableAction order(TableAction::What what);
};

/*-----------------------------------------------------------*//**

@class PlayerPages

@brief The pages for the user's own players: switch to another one, rename the one
who plays, create one and delete one.

It asks before a player is deleted, and before a switch that brings bets down. A new
player gets a name, and a few words about them that can be left out. The user does
not become the new player; that takes a switch.

*/

} // namespace Gui

//----------------------------------------------------------------

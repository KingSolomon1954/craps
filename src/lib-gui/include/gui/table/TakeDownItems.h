//----------------------------------------------------------------
//
// File: TakeDownItems.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <optional>
#include <string>

namespace Gui {

/// Empty when the user can take down the bet there
std::string whyNoTakeDown(const ShownOffer& offer);

/// Adds an item for each bet the user has on the table, with what comes back.
/// For one that has to stay but has odds, the item takes down only the odds.
/// Others that have to stay are grey. When there are very many, the last line says
/// how many are not listed.
void addTakeDownItems(Menu& menu, const ShownTable& table);

/// Empty when at least one bet, or its odds, can be taken down
std::string whyNoTakeDownAll(const ShownTable& table);

/// What taking down all of them does: how many, what comes back, how many have
/// to stay, and how many Undo cannot put back. Lines without a key.
void addTakeDownAllLines(Menu& menu, const ShownTable& table);

/// What the item with that key asks for, or nothing
std::optional<TableAction> takeDownFor(const ShownTable& table, char key);

} // namespace Gui

//----------------------------------------------------------------

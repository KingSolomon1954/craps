//----------------------------------------------------------------
//
// File: Requests.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/TableAction.h>
#include <string>

namespace Gui {

/// Asks the Controller to do what the user clicked. The answers come to
/// the TableWatcher.
void sendRequest(const TableAction& action, const std::string& userId);

/// Holds the countdown to a buddy's roll while a menu is open, or lets it go on
void holdCountdown(bool hold);

/// The dice lie still and the result is on the screen, so a buddy's wait can begin
void readyForRoll();

/// The user did something. Not every call is passed on. Only for the GUI thread.
void userActive();

} // namespace Gui

//----------------------------------------------------------------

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

} // namespace Gui

//----------------------------------------------------------------

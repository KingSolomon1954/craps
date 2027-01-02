//----------------------------------------------------------------
//
// File: TableWatcher.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameEvents.h>
#include <gui/model/Notice.h>
#include <gui/model/ShownTable.h>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace Gui {

class TableWatcher
{
public:
    using Copy = std::function<ShownTable()>;

    /// @name Lifecycle
    /// @{
    TableWatcher() = default;
   ~TableWatcher();
    TableWatcher(const TableWatcher&) = delete;
    TableWatcher& operator=(const TableWatcher&) = delete;
    void start(Copy copy);
    void stop();
    /// @}

    /// @name Modifiers
    /// @{
    std::optional<ShownTable> take();
    std::optional<Notice>     takeNotice();
    std::vector<Ctrl::UslAutoRollTimer> takeTimer();   ///< What the countdown did, in order
    void copyAgain();             ///< Something else is to be in the copy
    /// @}

private:
    struct Inbox;
    std::shared_ptr<Inbox> inbox_;
};

/*-----------------------------------------------------------*//**

@class TableWatcher

@brief Copies the table on the event thread each time it changes.

@li start() makes the first copy soon after, and then one for every event
    that says something changed. The engine finishes a whole change before
    its events are delivered, so a copy is never half of a change.
@li take() gives the newest copy to the GUI thread, once. Older copies that
    were not taken are skipped.
@li takeNotice() gives, once, what the Controller answered last: why it
    refused, or what an undo did. AutoOdds after a roll tell of themselves too. Every answer also makes a copy, so what was
    counted on beforehand is put right after a refusal.
@li When stop() returns, copy is not running and is never called again. The
    event manager cannot forget a subscriber, so the handlers share the
    inbox and find it closed.

*/

} // namespace Gui

//----------------------------------------------------------------

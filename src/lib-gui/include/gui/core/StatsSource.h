//----------------------------------------------------------------
//
// File: StatsSource.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownStats.h>
#include <mutex>
#include <optional>

namespace Gui {

class StatsSource
{
public:
    /// @name Modifiers
    /// @{
    void ask(const std::optional<StatsSubject>& subject);  ///< On any thread
    std::optional<ShownStats> copy();                      ///< On the event thread
    /// @}

private:
    std::mutex                  mutex_;    ///< Guards asked_
    std::optional<StatsSubject> asked_;
    std::optional<ShownStats>   fromFile_; ///< Kept, because the file does not change
};

/*-----------------------------------------------------------*//**

@class StatsSource

@brief Copies the statistics that the statistics window asked for.

@li The window asks for a player or a table, or for nothing once it is closed. Then
    the copies of the table carry no statistics, and cost nothing more.
@li Who is not in the game is read from the file, once. There is only all time
    then.
@li copy() never throws. When the statistics cannot be read, the copy says why.

*/

} // namespace Gui

//----------------------------------------------------------------

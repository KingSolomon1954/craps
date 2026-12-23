//----------------------------------------------------------------
//
// File: ShownRolls.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/CrapsReaders.h>
#include <craps/PointRecorder.h>
#include <craps/RollRecorder.h>
#include <deque>

//----------------------------------------------------------------

namespace Cui {

/*-----------------------------------------------------------*//**

@class ShownRolls

@brief How far the View has shown the active table's rolls

@li The table keeps the roll and point logs (see Craps::RollRecorder and
    Craps::PointRecorder), and it knows each roll before the dice land.
    This remembers the number of the last roll the View has shown, so
    the roll history row, the Deep Roll and Point History popups and the
    Roll History stats page never give a roll away early.
@li The number moves when the held dice event runs, which is when the
    animation ends. See WorkOrderDispatcher::holdOrRun.
@li On a table switch it moves to the newest roll of the new table, since
    everything that table has rolled before has been seen.
@li Keeps no rolls of its own.
*/
class ShownRolls
{
public:
    static ShownRolls& instance()
    {
        static ShownRolls shown;
        return shown;
    }

    /// @name Modifiers
    /// @{
    void onRollShown(unsigned rollNumber)  { upTo_ = rollNumber; }
    void onTableSwitched()                 { upTo_ = Ctrl::CrapsReaders::readNewestRoll(); }
    /// @}

    /// @name Observers
    /// @{
    unsigned upTo() const { return upTo_; }

    /// Rolls shown so far, newest first
    std::deque<Craps::RollRecord> rolls() const
    {
        return Ctrl::CrapsReaders::readRollRecords(upTo_);
    }

    /// Point cycles that ended on a roll shown so far, newest first
    std::deque<Craps::PointRecord> points() const
    {
        return Ctrl::CrapsReaders::readPointRecords(upTo_);
    }
    /// @}

private:
    ShownRolls() = default;
    unsigned upTo_ = 0;
};

} // namespace Cui

//----------------------------------------------------------------

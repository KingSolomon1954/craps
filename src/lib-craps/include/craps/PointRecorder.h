//----------------------------------------------------------------
//
// File: PointRecorder.h
//
//----------------------------------------------------------------

#pragma once

#include <cstddef>
#include <deque>

//----------------------------------------------------------------

namespace Craps {

/// @brief One finished point cycle
struct PointRecord
{
    unsigned point   = 0;      ///< The point that was set
    unsigned span    = 0;      ///< Rolls after the point roll, up to and including the deciding roll
    bool     winner  = false;  ///< The point was made. Otherwise the shooter sevened out.
    unsigned endRoll = 0;      ///< Number of the deciding roll, as in RollRecord::number
};

/*-----------------------------------------------------------*//**

@class PointRecorder

@brief A table's memory of its recent point cycles, newest first

@li Owned by CrapsTable, one per table, like RollRecorder.
@li A cycle starts when a point is established and ends with a seven out
    or a pass line winner. The span counts the rolls in between: a point
    that is made on the very next roll has a span of 1. This is not the
    CrapsBet distance, which also counts the come out roll.
@li A cycle that was already under way when the recorder was cleared or
    created is not recorded, since its start was not seen.
@li Keeps only the Capacity most recent cycles.
@li Each record carries the number of its deciding roll. See upTo().
*/
class PointRecorder
{
public:
    static constexpr std::size_t Capacity = 20;

    /// @name Modifiers
    /// @{
    void onPointEstablished(unsigned point)
    {
        active_ = true;
        point_  = point;
        span_   = 0;
    }

    /// Any roll. Only counts while a point is on. Call it for the point
    /// roll itself before onPointEstablished(), so it is not counted.
    void onRoll()
    {
        if (active_) span_++;
    }

    void onSevenOut(unsigned endRoll)       { finish(false, endRoll); }
    void onPassLineWinner(unsigned endRoll) { finish(true,  endRoll); }

    void clear()
    {
        active_ = false;
        entries_.clear();
    }
    /// @}

    /// @name Observers
    /// @{
    const std::deque<PointRecord>& entries() const { return entries_; }  // newest first

    /// The cycles that ended on roll 'number' or earlier, newest first.
    std::deque<PointRecord> upTo(unsigned number) const
    {
        std::deque<PointRecord> out;
        for (const auto& e : entries_)
        {
            if (e.endRoll <= number) out.push_back(e);
        }
        return out;
    }
    /// @}

private:
    void finish(bool winner, unsigned endRoll)
    {
        if (!active_) return;      // The point was set before we began
        active_ = false;
        entries_.push_front(PointRecord{point_, span_, winner, endRoll});
        if (entries_.size() > Capacity) entries_.pop_back();
    }

    bool     active_ = false;
    unsigned point_  = 0;
    unsigned span_   = 0;
    std::deque<PointRecord> entries_;
};

} // namespace Craps

//----------------------------------------------------------------

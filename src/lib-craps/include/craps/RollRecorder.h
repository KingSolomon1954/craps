//----------------------------------------------------------------
//
// File: RollRecorder.h
//
//----------------------------------------------------------------

#pragma once

#include <cstddef>
#include <deque>

//----------------------------------------------------------------

namespace Craps {

/// @brief One remembered roll
///
/// One remembered roll and what it meant. The flags are set as the roll
/// is settled, so a record is complete once the roll is.
struct RollRecord
{
    unsigned number = 0;    ///< The Dice roll count, 1 for the first roll
    unsigned d1 = 0;
    unsigned d2 = 0;
    bool passLineWinner = false;   ///< A point was made on this roll
    bool sevenOut       = false;
    bool point          = false;   ///< A point was established on this roll
};

/*-----------------------------------------------------------*//**

@class RollRecorder

@brief A table's memory of its recent rolls, newest first

@li Owned by CrapsTable, one per table. It lives as long as the table
    object does, so switching tables does not clear it. Starting a new
    session does.
@li Keeps only the Capacity most recent rolls.
@li Each record carries the roll number the dice reported, so a viewer
    that is still showing an earlier roll (the dice are in the air) can
    ask for the records up to the roll it has shown. See upTo().
@li Not saved. It is only what has been rolled since the program started.
*/
class RollRecorder
{
public:
    /// Enough for the Deep Roll History popup: 20 rows of 6 columns.
    static constexpr std::size_t Capacity = 120;

    /// @name Modifiers
    /// @{
    void add(unsigned number, unsigned d1, unsigned d2)
    {
        RollRecord r;
        r.number = number;
        r.d1     = d1;
        r.d2     = d2;
        records_.push_front(r);
        if (records_.size() > Capacity) records_.pop_back();
    }

    // Mark the newest roll. No-ops when there is none.
    void markSevenOut()       { if (!records_.empty()) records_.front().sevenOut       = true; }
    void markPassLineWinner() { if (!records_.empty()) records_.front().passLineWinner = true; }
    void markPoint()          { if (!records_.empty()) records_.front().point          = true; }
    void clear()              { records_.clear(); }
    /// @}

    /// @name Observers
    /// @{
    const std::deque<RollRecord>& records() const { return records_; }  // newest first

    /// The records of rolls numbered 'number' or lower, newest first.
    std::deque<RollRecord> upTo(unsigned number) const
    {
        std::deque<RollRecord> out;
        for (const auto& r : records_)
        {
            if (r.number <= number) out.push_back(r);
        }
        return out;
    }

    /// Number of the newest roll, 0 if there is none
    unsigned newest() const { return records_.empty() ? 0 : records_.front().number; }
    /// @}

private:
    std::deque<RollRecord> records_;
};

} // namespace Craps

//----------------------------------------------------------------

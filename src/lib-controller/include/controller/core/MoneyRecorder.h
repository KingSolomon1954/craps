//----------------------------------------------------------------
//
// File: MoneyRecorder.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/CrapsTypes.h>
#include <gen/Timepoint.h>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class CrapsTable; }  // fwd

namespace Ctrl {

/// What everybody had won or lost after each roll
struct MoneyTrail
{
    struct Roll
    {
        unsigned number   = 0;     ///< The table's count, 1 for the first roll
        unsigned total    = 0;     ///< Of the dice
        unsigned point    = 0;     ///< Before the roll, 0 on a come out roll
        bool     sevenOut = false;
    };
    /// Since the session started, one for each roll. Nothing for a roll that was not in
    /// the session.
    using Line = std::vector<std::optional<int>>;

    std::vector<Roll>               rolls;    ///< Oldest first
    std::map<Craps::PlayerId, Line> players;
    Line                            house;    ///< What the table won
};

class MoneyRecorder
{
public:
    /// @name Lifecycle
    /// @{
    static MoneyRecorder& instance();
    MoneyRecorder() = default;             ///< For tests
    /// @}

    /// @name Modifiers
    /// @{
    void record(const Craps::CrapsTable& table, unsigned pointBefore);
    void clear();
    /// @}

    /// @name Observers
    /// @{
    const MoneyTrail& trail() const { return trail_; }
    /// @}

private:
    MoneyTrail                                trail_;
    std::string                               tableId_;
    std::map<Craps::PlayerId, Gen::Timepoint> sessions_;  ///< When each one started
};

/*-----------------------------------------------------------*//**

@class MoneyRecorder

@brief Keeps what each player and the table had won or lost after every roll.

@li The EventHandler calls record() right after each roll, so no roll is missed or
    counted twice. It is used only on the event thread.
@li Only decided bets count. The money on the table is not lost yet.
@li A session ends when a player leaves the table, and when the table changes. What was
    recorded before is dropped then, as it is from the session's statistics.
@li It is not saved. It is about what was played since the program started.

*/

} // namespace Ctrl

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: RecordWatch.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/RollStats.h>
#include <map>
#include <utility>
#include <vector>

namespace Craps {

/// A streak that can be a record. See RollStats for each counter.
enum class RecordKind
{
    NumberRun,      ///< The same number rolled again and again
    Hand,           ///< Rolls by one shooter
    HardwayRun,     ///< Hardway wins in a row for one number
    Drought,        ///< Rolls in a row without one number
    PassWins,       ///< Pass line decisions won in a row
    PassLose,       ///< Pass line decisions lost in a row
    PointsInHand    ///< Points made by one shooter
};

enum class RecordScope
{
    Session,        ///< Best of the current session
    AllTime         ///< Best of all sessions before this one, and this one
};

/// A streak that just beat a record, or ended after doing so.
struct RecordBroken
{
    RecordKind  kind    = RecordKind::NumberRun;
    unsigned    number  = 0;    ///< The dice number, for kinds that have one
    unsigned    length  = 0;
    RecordScope scope   = RecordScope::Session;
    bool        ended   = false;   ///< The streak is over; length is final
};

/*-----------------------------------------------------------*//**

@class RecordWatch

@brief Finds streaks that beat the session or all-time record

@li Call update() after every roll with the session's RollStats and the
    all-time RollStats. The all-time stats do not change during a session,
    so they are the record to beat.
@li A streak is reported once when it first beats a record and is at least
    as long as the minimum for its kind (minLength()), so ordinary streaks
    are not reported.
@li When a streak that was reported ends, it is reported again, as ended,
    only if it grew since it was first reported.
@li A streak first reported as a session best is reported again if it also
    beats the all-time record. With no all-time history yet, only session
    bests are reported.
@li Reads the stats. Writes nothing. No events: the caller decides what to
    do with what is returned.
*/
class RecordWatch
{
public:
    RecordWatch();

    /// Rolls in a row, and so on, before a streak is worth reporting.
    static unsigned minLength(RecordKind kind, unsigned number);

    /// Reports for this roll, in the order the counters are examined.
    std::vector<RecordBroken> update(const RollStats& session,
                                     const RollStats& alltime);

    /// Start over, for a new session.
    void reset();

private:
    struct State
    {
        unsigned lastRun      = 0;  // Run length after the previous roll
        unsigned settled      = 0;  // Longest finished run this session
        unsigned announcedSes = 0;  // Length when reported as a session best
        unsigned announcedAll = 0;  // Length when reported as all-time
    };
    using Key = std::pair<RecordKind, unsigned>;

    static const Counter& counterOf(const RollStats& rs, const Key& key);

    std::map<Key, State> states_;
};

} // namespace Craps

//----------------------------------------------------------------

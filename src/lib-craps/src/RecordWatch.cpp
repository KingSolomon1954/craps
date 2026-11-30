//----------------------------------------------------------------
//
// File: RecordWatch.cpp
//
//----------------------------------------------------------------

#include <craps/RecordWatch.h>
#include <algorithm>
#include <cmath>

using namespace Craps;

namespace {

constexpr std::pair<unsigned, unsigned> Ways[] = {
    {2, 1}, {3, 2}, {4, 3}, {5, 4}, {6, 5}, {7, 6},
    {8, 5}, {9, 4}, {10, 3}, {11, 2}, {12, 1}};

} // namespace

//----------------------------------------------------------------

RecordWatch::RecordWatch()
{
    reset();
}

//----------------------------------------------------------------

void
RecordWatch::reset()
{
    states_.clear();
    for (unsigned n = 2; n <= 12; n++)
    {
        states_[{RecordKind::NumberRun, n}];
        states_[{RecordKind::Drought,   n}];
    }
    for (unsigned n : {4, 6, 8, 10})
    {
        states_[{RecordKind::HardwayRun, n}];
    }
    states_[{RecordKind::Hand,         0}];
    states_[{RecordKind::PassWins,     0}];
    states_[{RecordKind::PassLose,     0}];
    states_[{RecordKind::PointsInHand, 0}];
}

//----------------------------------------------------------------
//
// A drought of 25 rolls is rare for most numbers but routine for a 2
// or a 12, so those need more.
//
unsigned
RecordWatch::minLength(RecordKind kind, unsigned number)
{
    switch (kind)
    {
    case RecordKind::NumberRun:    return 3;
    case RecordKind::Hand:         return 10;
    case RecordKind::HardwayRun:   return 3;
    case RecordKind::PassWins:     return 5;
    case RecordKind::PassLose:     return 5;
    case RecordKind::PointsInHand: return 3;
    case RecordKind::Drought:
        for (const auto& [n, ways] : Ways)
        {
            if (n == number)
            {
                return std::max(25u, static_cast<unsigned>(
                                     std::ceil(1.5 * 36.0 / ways)));
            }
        }
        return 25;
    }
    return 3;
}

//----------------------------------------------------------------

const Counter&
RecordWatch::counterOf(const RollStats& rs, const Key& key)
{
    const unsigned n = key.second;
    switch (key.first)
    {
    case RecordKind::NumberRun:    return rs.numberCounts[n];
    case RecordKind::Hand:         return rs.shooterCounts;
    case RecordKind::HardwayRun:   return rs.hardwayCounts[n].wins;
    case RecordKind::Drought:      return rs.droughts[n];
    case RecordKind::PassWins:     return rs.passLineWins;
    case RecordKind::PassLose:     return rs.passLineLose;
    case RecordKind::PointsInHand: return rs.pointsMadeInHand;
    }
    return rs.shooterCounts;
}

//----------------------------------------------------------------

std::vector<RecordBroken>
RecordWatch::update(const RollStats& session, const RollStats& alltime)
{
    std::vector<RecordBroken> out;

    for (auto& [key, st] : states_)
    {
        const Counter& c = counterOf(session, key);
        const unsigned allBest = counterOf(alltime, key).longest();
        const unsigned run     = c.run();
        const unsigned minLen  = minLength(key.first, key.second);
        auto report = [&](unsigned len, RecordScope scope, bool ended)
        {
            out.push_back({key.first, key.second, len, scope, ended});
        };

        // A run that was going and is not any more has ended. The
        // counter's record is its final length, which can be one more
        // than the last length seen: the roll that ends a hand is part
        // of it.
        if (st.lastRun > 0 && run < st.lastRun)
        {
            const unsigned announced = std::max(st.announcedSes,
                                                st.announcedAll);
            const unsigned finalLen  = std::max(st.lastRun, c.longest());
            if (announced > 0 && finalLen > announced)
            {
                const bool all = allBest > 0 && finalLen > allBest;
                report(finalLen, all ? RecordScope::AllTime
                                     : RecordScope::Session, true);
            }
            st.settled      = c.longest();
            st.announcedSes = 0;
            st.announcedAll = 0;
        }

        if (run >= minLen)
        {
            if (allBest > 0 && run > allBest && st.announcedAll == 0)
            {
                report(run, RecordScope::AllTime, false);
                st.announcedAll = st.announcedSes = run;
            }
            else if (st.announcedSes == 0 && run > st.settled &&
                     !(allBest > 0 && run > allBest))
            {
                report(run, RecordScope::Session, false);
                st.announcedSes = run;
            }
        }
        st.lastRun = run;
    }
    return out;
}

//----------------------------------------------------------------

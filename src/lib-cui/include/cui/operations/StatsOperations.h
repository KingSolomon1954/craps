//----------------------------------------------------------------
//
// File: StatsOperations.h
//
// The operation that begins the Statistics screens.
//
//----------------------------------------------------------------
#pragma once

#include <cui/operations/Operation.h>
#include <cui/core/StatsNavigator.h>
#include <vector>

namespace Cui {

/// Pick a table or a player, then show its statistics:
///
///   pick (the table in play, or you, starts selected)
///   show ScreenStats
///
/// Nothing is sent to the Controller. See "Statistics" in the design
/// document.
class ShowStatsOperation : public Operation
{
public:
    explicit ShowStatsOperation(StatsKind kind) : kind_(kind) {}

    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;

private:
    StatsKind                 kind_;
    std::vector<StatsSubject> subjects_;   // What the list offered, by tag
};

} // namespace Cui
//----------------------------------------------------------------

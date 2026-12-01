//----------------------------------------------------------------
//
// File: StatsReports.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/core/StatsLines.h>
#include <cui/core/StatsNavigator.h>
#include <controller/StatsSnapshot.h>
#include <string>

namespace Cui {

/// Builds the content of each statistics screen from a snapshot. No
/// ncurses. See "Statistics" in the design document.
namespace StatsReports {

StatsLines tableOverview (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableDice     (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableStreaks  (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines playerOverview(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);

/// A screen that is not built yet.
StatsLines notBuilt(const std::string& pageName);

/// The statistics could not be read.
StatsLines unavailable(const std::string& why);

} // namespace StatsReports
} // namespace Cui
//----------------------------------------------------------------

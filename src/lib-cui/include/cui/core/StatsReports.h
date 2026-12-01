//----------------------------------------------------------------
//
// File: StatsReports.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/core/StatsLines.h>
#include <cui/core/RollLog.h>
#include <cui/core/StatsNavigator.h>
#include <controller/StatsSnapshot.h>
#include <deque>
#include <string>

namespace Cui {

/// Builds the content of each statistics screen from a snapshot. No
/// ncurses. See "Statistics" in the design document.
namespace StatsReports {

StatsLines tableOverview (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableDice     (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableStreaks  (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableLineBets (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tablePropsHard (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableBets      (const Ctrl::TableStatsSnapshot&  snap, StatsView view);
StatsLines tableRepeaters(const Ctrl::TableStatsSnapshot&  snap, StatsView view);
/// The recent rolls, newest first, as RollLog keeps them. It is the log of the
/// table in play, so a table not in play, or the All-Time view, gets a note.
StatsLines rollHistory   (const std::deque<RollEntry>& rolls,
                          bool tableInPlay, StatsView view);

StatsLines playerOverview(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerLineBets (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerPropsHard (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerBets      (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerRepeaters(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);

/// A screen that is not built yet.
StatsLines notBuilt(const std::string& pageName);

/// The statistics could not be read.
StatsLines unavailable(const std::string& why);

} // namespace StatsReports
} // namespace Cui
//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: StatsReports.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/core/StatsLines.h>
#include <craps/RollRecorder.h>
#include <cui/core/StatsNavigator.h>
#include <controller/core/StatsSnapshot.h>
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
StatsLines tableProgressive(const Ctrl::TableStatsSnapshot& snap, StatsView view);
/// scroll is the first session shown, newest first. The report clamps it and
/// says where it ended up in StatsLines::scrollPos().
StatsLines tableBank      (const Ctrl::TableStatsSnapshot&  snap, StatsView view, int scroll = 0);
StatsLines tableRepeaters(const Ctrl::TableStatsSnapshot&  snap, StatsView view);
/// The recent rolls, newest first, as the table keeps them. It is the log of the
/// table in play, so a table not in play, or the All-Time view, gets a note.
StatsLines rollHistory   (const std::deque<Craps::RollRecord>& rolls,
                          bool tableInPlay, StatsView view);

StatsLines playerOverview(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerLineBets (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerPropsHard (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerBets      (const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerProgressive(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);
StatsLines playerBank      (const Ctrl::PlayerStatsSnapshot& snap, StatsView view, int scroll = 0);
StatsLines playerRepeaters(const Ctrl::PlayerStatsSnapshot& snap, StatsView view);

/// A screen that is not built yet.
StatsLines notBuilt(const std::string& pageName);

/// The statistics could not be read.
StatsLines unavailable(const std::string& why);

} // namespace StatsReports
} // namespace Cui
//----------------------------------------------------------------

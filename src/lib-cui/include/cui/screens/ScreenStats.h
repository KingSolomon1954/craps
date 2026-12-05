//----------------------------------------------------------------
//
// File: ScreenStats.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/bases/ScreenBase.h>
#include <cui/core/StatsLines.h>
#include <cui/core/StatsNavigator.h>
#include <controller/core/StatsSnapshot.h>
#include <string>

namespace Cui {

class ScreenStats : public ScreenBase
{
public:
    /// @name Lifecycle
    /// @{
   ~ScreenStats() = default;
    static ScreenStats& instance();
    /// @}

    /// @name Modifiers
    /// @{
    void draw()                          override;  // from Surface
    bool handleKey(int ch)               override;  // from Surface
    void setLocation(WindowPosition pos) override;  // from Surface

    /// Choose what to show. Call before pushing the screen.
    void open(StatsKind kind, std::vector<StatsSubject> subjects,
              std::size_t index);
    /// @}

    /// @name Observers
    /// @{
    LocationRequest getLocationRequest() const override;
    const StatsNavigator& navigator() const { return nav_; }
    /// @}

private:
    ScreenStats();   // private ctor

    void drawFrame();
    void drawTitle();
    void drawTabs();
    void drawBody();
    void drawNavBar();
    void drawLines(const StatsLines& lines);
    void drawPair(int row, int col, int width, const StatsPair& pair);
    void drawCell(int row, const StatsCell& cell);
    void drawBar(int row, int origin, const StatsBar& bar);
    void back();

    /// Read the statistics of the current subject. Done when the screen
    /// opens and when the subject changes, not on every draw: the game is
    /// paused while this screen shows, so they do not change.
    void load();
    StatsLines buildLines() const;

    StatsNavigator nav_;
    int            scroll_ = 0;   ///< First row of a list that scrolls
    WindowPosition winPos_{};

    Ctrl::TableStatsSnapshot  tableSnap_;
    Ctrl::PlayerStatsSnapshot playerSnap_;
    std::string               loadError_;     // Empty if the read worked
};

/*-----------------------------------------------------------*//**
@class ScreenStats
@brief The full screen on which statistics are shown
@li Uses the whole terminal, 41 rows by 100 columns.
@li Shows a title with the subject and Session or All-Time, a line of
    tabs naming the screens, the body of the current screen, and a line
    of keys.
@li Left and Right change the screen. Tab switches Session and All-Time.
    n and p change the table or player and stay on the same screen.
    Esc or . goes back. H and Q are Help and Quit, as on the table screen.
@li Covers rows 0 through 38. The WindowNavBar below shows its keys.
@li Reads a snapshot of the subject's statistics when it opens and when
    the subject changes. The screens are built from the snapshot by
    StatsReports. A screen that is not built yet says so.
*/
} // namespace Cui
//----------------------------------------------------------------

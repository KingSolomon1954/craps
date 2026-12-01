//----------------------------------------------------------------
//
// File: ScreenStats.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/bases/ScreenBase.h>
#include <cui/core/StatsNavigator.h>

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
    void back();

    StatsNavigator nav_;
    WindowPosition winPos_{};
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
@li Keeps no statistics itself. Each screen reads what it shows when it
    is drawn.
@li In this stage the body is a placeholder; the screens are filled in
    by later stages. See "Statistics" in the design document.
*/
} // namespace Cui
//----------------------------------------------------------------

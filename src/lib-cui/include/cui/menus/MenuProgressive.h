//----------------------------------------------------------------
//
// File: MenuProgressive.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/bases/MenuBase.h>
#include <cui/core/CuiStructs.h>
#include <craps/ProgressiveKind.h>

namespace Cui {

class MenuProgressive : public MenuBase
{
public:
    /// @name Lifecycle
    /// @{
   ~MenuProgressive() = default;
    static MenuProgressive& instance();
    /// @}

    /// @name Modifiers
    /// @{
    void draw()                          override;
    bool handleKey(int ch)               override;
    void setLocation(WindowPosition pos) override;
    /// @}

    /// @name Observers
    /// @{
    LocationRequest getLocationRequest() const override;
    /// @}

private:
    WindowPosition   winPos_{};
    const WindowSize winSize_ = {20, 26};  // rows, cols

private:
    MenuProgressive();  // Private ctor
    void fillWindow();
    void doBet(Craps::ProgressiveKind kind);
    void doRemove();
    void doShowPayouts();
    void back();
};

/*-----------------------------------------------------------*//**

@class MenuProgressive

@brief Menu of the progressive bets, opened from MenuBetting with [v]

@li Owns a ncurses WINDOW, filled once
@li A key starts the Operation that places that bet
@li [x] takes a progressive bet down

*/

} // namespace Cui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: MenuStats.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/bases/MenuBase.h>
#include <cui/core/CuiStructs.h>

namespace Cui {

class MenuStats : public MenuBase
{
public:
    /// @name Lifecycle
    /// @{
   ~MenuStats() = default;
    static MenuStats& instance();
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
    const WindowSize winSize_ = {7, 25};  // rows, cols

private:
    MenuStats();  // Private ctor
    void fillWindow();
    void doTable();
    void doPlayer();
    void back();
};

/*-----------------------------------------------------------*//**
@class MenuStats
@brief The first level of Statistics: Table or Player
@li Key bindings for the menu
@li Starts the operation that picks the table or player to show
*/
} // namespace Cui
//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: MenuHelp.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/bases/MenuBase.h>
#include <cui/core/CuiStructs.h>
#include <string>

namespace Cui {

class MenuHelp : public MenuBase
{
public:
    /// @name Lifecycle
    /// @{
   ~MenuHelp() = default;
    static MenuHelp& instance();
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
    const WindowSize winSize_ = {9, 25};  // rows, cols

private:
    MenuHelp();  // Private ctor
    void fillWindow();
    void doQuickStart();
    void doKeys();
    void doUserGuide();
    void doAbout();
    void showText(const std::string& title, const std::string& text);
    void back();
};

/*-----------------------------------------------------------*//**

@class MenuHelp

@brief Help for new craps players and for working the game

Responsibilities of MenuHelp

@li Offers Quick Start, Keys, User Guide and About
@li Shows each as a DialogMessage, with text from HelpText
@li Renders the menu on screen

*/

} // namespace Cui

//----------------------------------------------------------------

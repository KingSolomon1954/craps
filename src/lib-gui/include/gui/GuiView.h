//----------------------------------------------------------------
//
// File: GuiView.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/View.h>
#include <gui/core/GuiThread.h>

namespace Gui {

class GuiView : public Ctrl::View
{
public:
    /// @name Lifecycle
    /// @{
    void start() override;
    void shutdown() override;
    /// @}

private:
    GuiThread thread_;
};

/*-----------------------------------------------------------*//**

@class GuiView

@brief Starts and stops the Graphical UI for GameMain.

*/

} // namespace Gui

//----------------------------------------------------------------

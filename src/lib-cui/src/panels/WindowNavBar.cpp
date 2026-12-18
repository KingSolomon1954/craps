//----------------------------------------------------------------
//
// File: WindowNavBar.cpp
//
//----------------------------------------------------------------

#include <cui/panels/WindowNavBar.h>
#include <cui/core/CuiUtils.h>
#include <cui/dialogs/DialogConfirm.h>
#include <cui/layouts/LayoutConsole.h>
#include <cui/menus/MenuControl.h>
#include <cui/menus/MenuHelp.h>
#include <cui/menus/MenuStats.h>
#include <cui/panels/WindowAnimation.h>
#include <cui/panels/WindowMessageArea.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/managers/OperationManager.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>
#include <gen/Logger.h>
#include <ncurses.h>

using namespace Cui;

//----------------------------------------------------------------

WindowNavBar::WindowNavBar()
    : PanelBase("WindowNavBar")
{
    // Create ncurses WINDOW. WindowNavBar is a fixed size and location.
    newWindow(Layout::navHeight, Layout::navWidth,          // In base class
              Layout::navTopRow, Layout::navLeftCol);
}

//----------------------------------------------------------------

WindowNavBar&
WindowNavBar::instance()
{
    static WindowNavBar navBar;
    return navBar;
}

//----------------------------------------------------------------

void
WindowNavBar::draw()
{
    werase(pWin_);
    drawStaticContent();
    populate();
    
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------
//
// Draw static field contents
//
void
WindowNavBar::drawStaticContent()
{
    // Empty
}

//----------------------------------------------------------------
//
// Updates all dynamic field content.
//
void
WindowNavBar::populate()
{
    mvwprintw(pWin_, 0, 0, "%s", textLine_.c_str());
}

//----------------------------------------------------------------
//
// Allow caller to specify the content of the nav bar window.
//
void
WindowNavBar::configure(std::string_view textLine)
{
    werase(pWin_);
    textLine_ = textLine;
}

//----------------------------------------------------------------

void
WindowNavBar::onResume()
{
    LOG_TRACE("WindowNavBar::onResume()");
}

//----------------------------------------------------------------
//
// Returns true if key was processed, otherwise false.
//
bool
WindowNavBar::handleKey(int ch)
{
    bool handled = true;
    switch(ch)
    {
    case 'C': doControl();     break;
    case 'B': doBetting();     break;
    case 'V': doView();        break;
    case 'S': doStats();       break;
    case 'H': doHelp();        break;
    case 'Q': doQuit();        break;
    default : handled = false; break;
    }
    return handled;
}

//----------------------------------------------------------------

void
WindowNavBar::doControl()
{
    SurfaceManager::instance().pushSurface(&MenuControl::instance());
}

//----------------------------------------------------------------

void
WindowNavBar::doBetting()
{
    // Empty
}

//----------------------------------------------------------------

void
WindowNavBar::doView()
{
    // Empty
}

//----------------------------------------------------------------

void
WindowNavBar::doStats()
{
    if (SurfaceManager::instance().isActiveSurface(&MenuStats::instance()))
    {
        return;     // Already visible
    }

    // The statistics must not change while they are being read, so wait
    // for the dice to land.
    if (WindowAnimation::instance().isAnimating())
    {
        WindowMessageArea::instance().post(
            Ctrl::GameMessage(Ctrl::MessageCategory::Feedback)
                .plain("Statistics are available when the dice have landed."));
        SurfaceManager::instance().draw();
        return;
    }
    SurfaceManager::instance().pushSurface(&MenuStats::instance());
}

//----------------------------------------------------------------

void
WindowNavBar::doHelp()
{
    if (SurfaceManager::instance().isActiveSurface(&MenuHelp::instance()))
    {
        return;     // Already visible
    }
    SurfaceManager::instance().pushSurface(&MenuHelp::instance());
}

//----------------------------------------------------------------

void
WindowNavBar::doQuit()
{
    LOG_TRACE("WindowNavBar::doQuit()");

    (void) OperationManager::instance().confirmQuit();
}

//----------------------------------------------------------------



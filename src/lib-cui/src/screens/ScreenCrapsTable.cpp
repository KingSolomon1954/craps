//----------------------------------------------------------------
//
// File: ScreenCrapsTable.cpp
//
//----------------------------------------------------------------

#include <cui/screens/ScreenCrapsTable.h>
#include <cui/managers/OperationManager.h>
#include <cui/managers/SurfaceManager.h>
#include <controller/core/CrapsReaders.h>
#include <string>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/menus/MenuBetting.h>
#include <cui/menus/MenuNavBarViews.h>
#include <cui/panels/WindowTitleBar.h>
#include <cui/panels/WindowRollHistory.h>
#include <cui/panels/WindowPlayerArea.h>
#include <cui/panels/WindowMessageArea.h>
#include <cui/panels/WindowAnimation.h>
#include <cui/panels/WindowHouseBrief.h>
#include <cui/panels/WindowPlayerBrief.h>
#include <cui/panels/WindowNavBar.h>
#include <gen/Logger.h>

using namespace Cui;

//----------------------------------------------------------------

ScreenCrapsTable::ScreenCrapsTable()
    : ScreenBase("ScreenCrapsTable")
{
    LOG_TRACE("Entered ScreenCrapsTable::ctor()");
    
    using L = LayoutCrapsScreen;
    newWindow(L::height, L::width,
              L::topRow, L::leftCol);
    LayoutCrapsScreen::init(pWin_);
    
    LOG_TRACE("Leaving ScreenCrapsTable::ctor()");
}

//----------------------------------------------------------------

ScreenCrapsTable&
ScreenCrapsTable::instance()
{
    static ScreenCrapsTable screenCrapsTable;
    return screenCrapsTable;
}

//----------------------------------------------------------------
//
// External entry point to draw screen.
// 
// Each window draw() below does its own transfer()
// Caller is responsible for eventual doupdate()
//
void
ScreenCrapsTable::draw()  // Override
{
    LOG_TRACE("ScreenCrapsTable::draw()");
    
    werase(pWin_);
    
    LayoutCrapsScreen::instance().draw();

    WindowTitleBar::instance().draw();
    WindowRollHistory::instance().draw();
    WindowPlayerArea::instance().draw();
    WindowMessageArea::instance().draw();
    WindowAnimation::instance().draw();
    WindowHouseBrief::instance().draw();
    WindowPlayerBrief::instance().draw();
    drawNavBar();
}

//----------------------------------------------------------------

void
ScreenCrapsTable::drawNavBar()
{
    auto nav = WindowNavBar::instance();

    // The middle of the bar, between the menu keys and the "|", says
    // whether AutoOdds is on, or what it just did.
    constexpr std::size_t MiddleWidth = 19;
    std::string middle = OperationManager::instance().autoOddsStatus();
    const bool haveStatus = !middle.empty();
    if (middle.empty() && Ctrl::CrapsReaders::readAutoOdds().enabled())
    {
        middle = "AutoOdds on";
    }
    if (haveStatus || !middle.empty())
    {
        middle.insert(0, " ");     // Keep clear of the Stats label
    }
    middle.resize(MiddleWidth, ' ');

    const std::string line =
//  0123456789 123456789 123456789 123456789 123456789 123456789 123456789 123456789 123456789 123456789 
    " [C] Control   [B] BETTING   [V] View   [S] Stats" + middle +
    "|         [H] Help   [Q] Quit";
    nav.configure(line);
    nav.draw();
}

//----------------------------------------------------------------
//
// Notification that we've been attached
//
void
ScreenCrapsTable::onAttach(SurfaceBase* pParent)
{
    LOG_TRACE("ScreenCrapsTable::onAttach()");
    (void)pParent;

    // establish state
    // start timers if appropriate
    // configure relationships
}

//----------------------------------------------------------------
//
// Notification that we've been removed from screen.
// Basically undo what was done during onAttach()
//
void
ScreenCrapsTable::onDetach()
{
    LOG_TRACE("ScreenCrapsTable::onDetach()");
    // TODO
}

//----------------------------------------------------------------
//
// Surface remains on the stack but is covered.
// Stop timers if any and so on.
//
void
ScreenCrapsTable::onPause()
{
    LOG_TRACE("ScreenCrapsTable::onPause()");
    // TODO
}

//----------------------------------------------------------------
//
// Notification that we've become the active surface again.
// Start/restart timers if any and so on.
//
void
ScreenCrapsTable::onResume()
{
    LOG_TRACE("ScreenCrapsTable::onResume()");
    // TODO
}

//----------------------------------------------------------------
//
// ScreenCrapsTable does not process keys directly. MenuBetting owns
// and handles keyboard processing while this surface is active.
// Needed here to satisfy Surface pure virtual interface.
//
bool
ScreenCrapsTable::handleKey(int ch)
{
    switch (ch)
    {
    case 'b':
    case 'B':
        showBettingMenu();
        return true;
    case 'V':
        showNavBarViewsMenu();
        return true;

    // Scroll the Message Area. Only reaches here when no menu or
    // dialog is on top of the table.
    case KEY_UP:
    case KEY_DOWN:
    case KEY_PPAGE:
    case KEY_NPAGE:
    case KEY_HOME:
    case KEY_END:
        WindowMessageArea::instance().handleKey(ch);
        SurfaceManager::instance().draw();
        return true;

    default:
        if (MenuBetting::instance().handleKey(ch))
            return true;

        if (WindowNavBar::instance().handleKey(ch))
            return true;
    }
    return false;
}

//----------------------------------------------------------------

void
ScreenCrapsTable::showBettingMenu()
{
    if (SurfaceManager::instance().isActiveSurface(&MenuBetting::instance()))
    {
        return; // Already visible
    }
    
    SurfaceManager::instance().pushSurface(&MenuBetting::instance());
}

//----------------------------------------------------------------

void
ScreenCrapsTable::showNavBarViewsMenu()
{
    if (SurfaceManager::instance().isActiveSurface(&MenuNavBarViews::instance()))
    {
        return; // Already visible
    }
    
    SurfaceManager::instance().pushSurface(&MenuNavBarViews::instance());
}

//----------------------------------------------------------------






#if 0

// Move this somewhere AmountDialog ? 

//----------------------------------------------------------------
//
// Interpret single-char menu actions
//
void
ScreenCrapsTable::handleMenuInput(int ch)
{
    if (ch == ' ')
    {
        // TODO: push/toggle menu screen
        return;
    }
    switch(activeMenu_)
    {
    case Menus::Betting:  menuInputBetting(ch); break;
    case Menus::Stats:    menuInputStats(ch);   break;
    }
}

//----------------------------------------------------------------
//
// Gather then interpret command line input
//

std::string lineBuffer_;

void
ScreenCrapsTable::handleLineInput(int ch)
{
    if (ch == '\n')
    {
        processLineBuffer();
        lineBuffer_.clear();
        drawInputPrompt();
    } 
    else if (ch == KEY_BACKSPACE || ch == 127)
    {
        if (!lineBuffer_.empty())
        {
            lineBuffer_.pop_back();
        }
        drawInputPrompt();
    }
    else if (isprint(ch))
    {
        lineBuffer_.push_back(static_cast<char>(ch));
        drawInputPrompt();
    }
}

//----------------------------------------------------------------
//
// Gather then interpret command line input
//
void
ScreenCrapsTable::handleAmountInput(int ch)
{
    // TODO add left/right arrow keys and deletion under cursor
    if (ch == '\n')
    {
        processLineBuffer();
        lineBuffer_.clear();
        drawInputPrompt();
    }
    else if (ch == KEY_BACKSPACE || ch == 127)
    {
        if (!lineBuffer_.empty())
        {
            lineBuffer_.pop_back();
        }
        drawInputPrompt();
    }
    else if (isprint(ch))
    {
        lineBuffer_.push_back(static_cast<char>(ch));
        drawInputPrompt();
    }
}

//----------------------------------------------------------------

void
ScreenCrapsTable::drawInputPrompt()
{
//   werase(w_.command);
//    mvwprintw(w_.command, 0, 0, "> %s", lineBuffer_.c_str());
//    wrefresh(w_.command);
}

//----------------------------------------------------------------

#include <controller/CrapsGame.h>

void
ScreenCrapsTable::menuInputBetting(int ch)
{
//    LOG_TRACE("ScreenCrapsTable::menuInputBetting()");
    if (ch == 'b')
    {
        // back to previous menu
        view_.popScreen();
    }
    if (ch == 'q')
    {
        Ctrl::CrapsGame::instance()->terminateApp();
    }
}

//----------------------------------------------------------------

void
ScreenCrapsTable::menuInputStats(int ch)
{
    if (ch == 'b')
    {
        // back to previous menu 
        view_.popScreen();
    }
    if (ch == 'q')
    {
        Ctrl::CrapsGame::instance()->terminateApp();
    }
}

#endif

//----------------------------------------------------------------
//
// File: MenuNavBarViews.cpp
//
//----------------------------------------------------------------

#include <cui/menus/MenuNavBarViews.h>
#include <cui/menus/MenuBetting.h>
#include <cui/dialogs/DialogDeepRollHistory.h>
#include <cui/dialogs/DialogDeepPointHistory.h>
#include <cui/dialogs/DialogProgressiveBets.h>
#include <cui/panels/WindowPlayerArea.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <gen/Logger.h>
#include <cassert>

using namespace Cui;

//----------------------------------------------------------------

MenuNavBarViews::MenuNavBarViews()
    : MenuBase("MenuNavBarViews")
{
    // Create an initial WINDOW at location 0,0. Gets positioned later.
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
    fillWindow();    
}

//----------------------------------------------------------------

MenuNavBarViews&
MenuNavBarViews::instance()
{
    static MenuNavBarViews menu;
    return menu;
}

//----------------------------------------------------------------
//
// Fills in the window like this, just this once at init time.
// 
// Later, multiple calls to draw() just transfers the already
// filled window.
//
// 0   ┌───────────────────────────┐
// 1   │ View Menu                 │
// 2   ├───────────────────────────┤
// 3   │ [a] All Players           │
// 4   │ [o] One Player            │
// 5   │ [n] Next Player           │
// 6   │ [p] Previous Player       │
// 7   │ [v] Show Progressive Bets │
// 8   │ [d] Deep Roll History     │
// 9   │ [t] Deep Point History    │
// 10  │ [. or esc] Back           │
// 11  └───────────────────────────┘
//
void
MenuNavBarViews::fillWindow()
{
    // Draw our border.
    box(pWin_, 0, 0);

    // Draw the horizontal separator below the title.
    mvwhline(pWin_, 2, 1, ACS_HLINE, winSize_.cols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, winSize_.cols - 1, ACS_RTEE);

    // Static contents. The border occupies row 0/10 and column 0/21.
    mvwaddstr(pWin_, 1, 2, "View Menu");

    mvwaddstr(pWin_, 3, 2, "[a] All Players");
    mvwaddstr(pWin_, 4, 2, "[o] One Player");
    mvwaddstr(pWin_, 5, 2, "[n] Next Player");
    mvwaddstr(pWin_, 6, 2, "[p] Previous Player");
    mvwaddstr(pWin_, 7, 2, "[v] Show Progressive Bets");
    mvwaddstr(pWin_, 8, 2, "[d] Deep Roll History");
    mvwaddstr(pWin_, 9, 2, "[t] Deep Point History");
    mvwaddstr(pWin_, 10, 2, "[. or esc] Back");
}

//----------------------------------------------------------------
//
// SurfaceManager wants our window size and more.
// This occurs in context of SurfaceManager::pushSurface()
// SurfaceManager informs us shortly of our screen position.
// See setLocation() below. 
//
LocationRequest
MenuNavBarViews::getLocationRequest() const
{
    LocationRequest req;
    req.kind      = LocationKind::Menu;
    req.size.rows = winSize_.rows;
    req.size.cols = winSize_.cols;
    req.direction = Direction::Right;
    return req;
}

//----------------------------------------------------------------
//
// SurfaceManager tells us our location.
// This occurs in context of SurfaceManager::pushSurface().
// We now have enough information to create/resize our
// ncurses WINDOW. Following this, SurfaceManager will
// call draw() on us.
//
void
MenuNavBarViews::setLocation(WindowPosition pos)
{
    winPos_ = pos;   // MenuNavBarViews is fixed size
    repos(winPos_);  // Just need position
}

//----------------------------------------------------------------

void
MenuNavBarViews::draw()
{
    LOG_TRACE("MenuNavBarViews::draw() ");
    CuiUtils::transfer(pWin_);  // Reuse already filled window over and over
}    

//----------------------------------------------------------------
//
// Override surface base class
//
bool
MenuNavBarViews::handleKey(int ch)
{
    bool handled = true;
    switch(ch)
    {
    case 'a': allPlayers();    break;
    case 'o': onePlayer();     break;
    case 'n': nextPlayer();    break;
    case 'p': prevPlayer();    break;
    case 'v': showProgressive();      break;
    case 'd': showDeepRollHistory();  break;
    case 't': showDeepPointHistory(); break;
    case '.':
    case 27 : back();          break;
    default : handled = false; break;
    }
    return handled;
}

//----------------------------------------------------------------

void
MenuNavBarViews::allPlayers()
{
    WindowPlayerArea::instance().allPlayers();
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

void
MenuNavBarViews::onePlayer()
{
    WindowPlayerArea::instance().onePlayer();
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

void
MenuNavBarViews::nextPlayer()
{
    WindowPlayerArea::instance().nextPlayer();
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

void
MenuNavBarViews::prevPlayer()
{
    WindowPlayerArea::instance().prevPlayer();
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

// The dialogs open over the table. The View menu closes first, so that
// closing the dialog goes back to the table.
//
void
MenuNavBarViews::showProgressive()
{
    SurfaceManager::instance().popSurface();
    DialogProgressiveBets::instance().show(
        DialogProgressiveBets::Page::MyBets);
}

//----------------------------------------------------------------

void
MenuNavBarViews::showDeepRollHistory()
{
    SurfaceManager::instance().popSurface();
    DialogDeepRollHistory::instance().show();
}

//----------------------------------------------------------------

void
MenuNavBarViews::showDeepPointHistory()
{
    SurfaceManager::instance().popSurface();
    DialogDeepPointHistory::instance().show();
}

//----------------------------------------------------------------

void
MenuNavBarViews::back()
{
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

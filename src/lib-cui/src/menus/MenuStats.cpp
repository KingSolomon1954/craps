//----------------------------------------------------------------
//
// File: MenuStats.cpp
//
//----------------------------------------------------------------

#include <cui/menus/MenuStats.h>
#include <cui/managers/OperationManager.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <gen/Logger.h>

using namespace Cui;

//----------------------------------------------------------------

MenuStats::MenuStats()
    : MenuBase("MenuStats")
{
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
    fillWindow();
}

//----------------------------------------------------------------

MenuStats&
MenuStats::instance()
{
    static MenuStats menu;
    return menu;
}

//----------------------------------------------------------------
//
//    0123456789 123456789 1234
// 0  ┌───────────────────────┐
// 1  │ Statistics Menu       │
// 2  ├───────────────────────┤
// 3  │ [t] Table             │
// 4  │ [p] Player            │
// 5  │ [. or esc] Back       │
// 6  └───────────────────────┘
//
void
MenuStats::fillWindow()
{
    box(pWin_, 0, 0);

    mvwhline(pWin_, 2, 1, ACS_HLINE, winSize_.cols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, winSize_.cols - 1, ACS_RTEE);

    mvwaddstr(pWin_, 1, 2, "Statistics Menu");
    mvwaddstr(pWin_, 3, 2, "[t] Table");
    mvwaddstr(pWin_, 4, 2, "[p] Player");
    mvwaddstr(pWin_, 5, 2, "[. or esc] Back");
}

//----------------------------------------------------------------

LocationRequest
MenuStats::getLocationRequest() const
{
    LocationRequest req;
    req.kind      = LocationKind::Menu;
    req.size.rows = winSize_.rows;
    req.size.cols = winSize_.cols;
    req.direction = Direction::Right;
    return req;
}

//----------------------------------------------------------------

void
MenuStats::setLocation(WindowPosition pos)
{
    winPos_ = pos;
    repos(winPos_);
}

//----------------------------------------------------------------

void
MenuStats::draw()
{
    LOG_TRACE("MenuStats::draw()");

    touchwin(pWin_);
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

bool
MenuStats::handleKey(int ch)
{
    bool handled = true;
    switch (ch)
    {
    case 't': doTable();       break;
    case 'p': doPlayer();      break;
    case '.':
    case 27 : back();          break;
    default : handled = false; break;
    }
    return handled;
}

//----------------------------------------------------------------

void
MenuStats::doTable()
{
    (void) OperationManager::instance().statsOperation(StatsKind::Table);
}

//----------------------------------------------------------------

void
MenuStats::doPlayer()
{
    (void) OperationManager::instance().statsOperation(StatsKind::Player);
}

//----------------------------------------------------------------

void
MenuStats::back()
{
    setOperationResult(OperationResult::Cancel);
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

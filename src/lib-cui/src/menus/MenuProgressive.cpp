//----------------------------------------------------------------
//
// File: MenuProgressive.cpp
//
//----------------------------------------------------------------

#include <cui/menus/MenuProgressive.h>
#include <cui/core/CuiUtils.h>
#include <cui/dialogs/DialogProgressiveBets.h>
#include <cui/managers/OperationManager.h>
#include <cui/managers/SurfaceManager.h>
#include <gen/Logger.h>
#include <ncurses.h>

using namespace Cui;
using Craps::ProgressiveKind;

//----------------------------------------------------------------

MenuProgressive::MenuProgressive()
    : MenuBase("MenuProgressive")
{
    // Create an initial WINDOW at location 0,0. Gets positioned later.
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
    fillWindow();
}

//----------------------------------------------------------------

MenuProgressive&
MenuProgressive::instance()
{
    static MenuProgressive menu;
    return menu;
}

//----------------------------------------------------------------
//
// Filled in once, at init time. draw() only transfers it.
//
//    0123456789012345678901234
// 0  ┌───────────────────────┐
// 1  │ Progressive Bets      │
// 2  ├───────────────────────┤
// 3  │ [p] PassLine Run      │
// 4  │ [d] DontPass Run      │
// 5  │ [n] Natural Run       │
// 6  │ [c] Craps Run         │
// 7  │ [f] Field Run         │
// 8  │ [t] DontField Run     │
// 9  │ [l] Place Run         │
// 10 │ [k] DontPlace Run     │
// 11 │ [h] Hardway Run       │
// 12 │ [e] Easyway Run       │
// 13 │ [o] Point Ratchet     │
// 14 │ [g] Edge Ratchet      │
// 15 │ [b] Rainbow Ratchet   │
// 16 │ [s] Show Payouts      │
// 17 │ [x] Remove Bets       │
// 18 │ [. or esc] Back       │
// 19 └───────────────────────┘
//
void
MenuProgressive::fillWindow()
{
    box(pWin_, 0, 0);

    // Horizontal separator below the title
    mvwhline(pWin_, 2, 1, ACS_HLINE, winSize_.cols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, winSize_.cols - 1, ACS_RTEE);

    mvwaddstr(pWin_, 1, 2, "Progressive Bets");

    mvwaddstr(pWin_, 3,  2, "[p] PassLine Run");
    mvwaddstr(pWin_, 4,  2, "[d] DontPass Run");
    mvwaddstr(pWin_, 5,  2, "[n] Natural Run");
    mvwaddstr(pWin_, 6,  2, "[c] Craps Run");
    mvwaddstr(pWin_, 7,  2, "[f] Field Run");
    mvwaddstr(pWin_, 8,  2, "[t] DontField Run");
    mvwaddstr(pWin_, 9,  2, "[l] Place Run");
    mvwaddstr(pWin_, 10, 2, "[k] DontPlace Run");
    mvwaddstr(pWin_, 11, 2, "[h] Hardway Run");
    mvwaddstr(pWin_, 12, 2, "[e] Easyway Run");
    mvwaddstr(pWin_, 13, 2, "[o] Point Ratchet");
    mvwaddstr(pWin_, 14, 2, "[g] Edge Ratchet");
    mvwaddstr(pWin_, 15, 2, "[b] Rainbow Ratchet");
    mvwaddstr(pWin_, 16, 2, "[s] Show Payouts");
    mvwaddstr(pWin_, 17, 2, "[x] Remove Bets");
    mvwaddstr(pWin_, 18, 2, "[. or esc] Back");
}

//----------------------------------------------------------------

LocationRequest
MenuProgressive::getLocationRequest() const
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
MenuProgressive::setLocation(WindowPosition pos)
{
    winPos_ = pos;   // Fixed size
    repos(winPos_);  // Just need position
}

//----------------------------------------------------------------

void
MenuProgressive::draw()
{
    LOG_TRACE("MenuProgressive::draw() ");
    touchwin(pWin_);
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

bool
MenuProgressive::handleKey(int ch)
{
    LOG_TRACE("MenuProgressive::handleKey() key=" + std::to_string(ch));

    bool handled = true;
    switch (ch)
    {
    case 'p': doBet(ProgressiveKind::PassLineRun);    break;
    case 'd': doBet(ProgressiveKind::DontPassRun);    break;
    case 'n': doBet(ProgressiveKind::NaturalRun);     break;
    case 'c': doBet(ProgressiveKind::CrapsRun);       break;
    case 'f': doBet(ProgressiveKind::FieldRun);       break;
    case 't': doBet(ProgressiveKind::DontFieldRun);   break;
    case 'l': doBet(ProgressiveKind::PlaceRun);       break;
    case 'k': doBet(ProgressiveKind::DontPlaceRun);   break;
    case 'h': doBet(ProgressiveKind::HardwayRun);     break;
    case 'e': doBet(ProgressiveKind::EasywayRun);     break;
    case 'o': doBet(ProgressiveKind::PointRatchet);   break;
    case 'g': doBet(ProgressiveKind::EdgeRatchet);    break;
    case 'b': doBet(ProgressiveKind::RainbowRatchet); break;
    case 's': doShowPayouts();                        break;
    case 'x': doRemove();                             break;
    case '.':
    case  27: back();                                 break;
    default : handled = false;                        break;
    }
    return handled;
}

//----------------------------------------------------------------

void
MenuProgressive::doBet(ProgressiveKind kind)
{
    (void) OperationManager::instance().makeProgressiveBet(kind);
}

//----------------------------------------------------------------

void
MenuProgressive::doRemove()
{
    (void) OperationManager::instance().removeProgressiveBets();
}

//----------------------------------------------------------------

void
MenuProgressive::doShowPayouts()
{
    DialogProgressiveBets::instance().show(
        DialogProgressiveBets::Page::Payouts);
}

//----------------------------------------------------------------

void
MenuProgressive::back()
{
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

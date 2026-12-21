//----------------------------------------------------------------
//
// File: MenuBetting.cpp
//
//----------------------------------------------------------------

#include <cui/menus/MenuBetting.h>
#include <cui/menus/MenuBetFlags.h>
#include <cui/menus/MenuPivot.h>
#include <cui/menus/MenuOddsBet.h>
#include <cui/menus/MenuProgressive.h>
#include <cui/dialogs/DialogBetAmount.h>
#include <cui/dialogs/DialogDeepRollHistory.h>
#include <cui/dialogs/DialogMessage.h>
#include <cui/managers/CarrierBet.h>
#include <cui/managers/OperationManager.h>
#include <cui/managers/SurfaceManager.h>
#include <controller/core/CrapsReaders.h>
#include <cui/core/CuiSender.h>
#include <cui/core/CuiUtils.h>
#include <cui/panels/WindowNavBar.h>
#include <gen/Logger.h>
#include <cassert>

using namespace Cui;

//----------------------------------------------------------------

MenuBetting::MenuBetting()
    : MenuBase("MenuBetting")
{
    // Create an initial WINDOW at location 0,0. Gets positioned later.
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
    fillWindow();
}

//----------------------------------------------------------------

MenuBetting&
MenuBetting::instance()
{
    static MenuBetting menu;
    return menu;
}

//----------------------------------------------------------------
//
// Fills in the window like this, just this once at init time.
//
// Later, multiple calls to draw() just transfers the already
// filled window.
//
//    0123456789012345678901234
// 0  ┌───────────────────────┐
// 1  │ Betting Menu          │
// 2  ├───────────────────────┤
// 3  │ [p] Pass Line         │
// 4  │ [c] Come Bet          │
// 5  │ [d] Dont Pass         │
// 6  │ [k] Dont Come         │
// 7  │ [o] Odds Bet          │
// 8  │ [l] Place Bet         │
// 9  │ [h] Hardways          │
// 10 │ [f] Field Bet         │
// 11 │ [i] Buy Bet           │
// 12 │ [y] Lay Bet           │
// 13 │ [e] C&E Bet           │
// 14 │ [a] Any Craps         │
// 15 │ [7] Any 7             │
// 16 │ [1] Any 7/11          │
// 17 │ [n] Horn Bet          │
// 18 │ [w] World Bet         │
// 19 │ [v] Progressive Bets  │
// 20 │ [g] Bet Flags         │
// 21 │ [q] QuickBets         │
// 22 │ [x] Remove Bets       │
// 23 │ [u] Undo Last         │
// 24 │ [r] Roll Dice         │
// 25 │ [R] Roll History      │
// 26 │ [. or esc] Back       │
// 27 └───────────────────────┘
//
void
MenuBetting::fillWindow()
{
    box(pWin_, 0, 0);

    // Horizontal separator below the title
    mvwhline(pWin_, 2, 1, ACS_HLINE, winSize_.cols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, winSize_.cols - 1, ACS_RTEE);

    mvwaddstr(pWin_, 1, 2, "Betting Menu");

    mvwaddstr(pWin_, 3,  2, "[p] Pass Line");
    mvwaddstr(pWin_, 4,  2, "[c] Come Bet");
    mvwaddstr(pWin_, 5,  2, "[d] Dont Pass");
    mvwaddstr(pWin_, 6,  2, "[k] Dont Come");
    mvwaddstr(pWin_, 7,  2, "[o] Odds Bet");
    mvwaddstr(pWin_, 8,  2, "[l] Place Bet");
    mvwaddstr(pWin_, 9,  2, "[h] Hardways");
    mvwaddstr(pWin_, 10, 2, "[f] Field Bet");
    mvwaddstr(pWin_, 11, 2, "[i] Buy Bet");
    mvwaddstr(pWin_, 12, 2, "[y] Lay Bet");
    mvwaddstr(pWin_, 13, 2, "[e] C&E Bet");
    mvwaddstr(pWin_, 14, 2, "[a] Any Craps");
    mvwaddstr(pWin_, 15, 2, "[7] Any 7");
    mvwaddstr(pWin_, 16, 2, "[1] Any 7/11");
    mvwaddstr(pWin_, 17, 2, "[n] Horn Bet");
    mvwaddstr(pWin_, 18, 2, "[w] World Bet");
    mvwaddstr(pWin_, 19, 2, "[v] Progressive Bets");
    mvwaddstr(pWin_, 20, 2, "[g] Bet Flags");
    mvwaddstr(pWin_, 21, 2, "[q] QuickBets");
    mvwaddstr(pWin_, 22, 2, "[x] Remove Bets");
    mvwaddstr(pWin_, 23, 2, "[u] Undo Last");
    mvwaddstr(pWin_, 24, 2, "[r] Roll Dice");
    mvwaddstr(pWin_, 25, 2, "[R] Roll History");
    mvwaddstr(pWin_, 26, 2, "[. or esc] Back");
}

//----------------------------------------------------------------
//
// SurfaceManager wants our window size and more.
// This occurs in context of SurfaceManager::pushSurface()
// SurfaceManager informs us shortly of our screen position.
// See setLocation() below. 
//
LocationRequest
MenuBetting::getLocationRequest() const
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
MenuBetting::setLocation(WindowPosition pos)
{
    winPos_ = pos;   // MenuBetting is fixed size
    repos(winPos_);  // Just need position
}

//----------------------------------------------------------------

void
MenuBetting::draw()
{
    LOG_TRACE("MenuBetting::draw() ");
    touchwin(pWin_);
    CuiUtils::transfer(pWin_); // Reuse already filled window over and over
}

//----------------------------------------------------------------
//
// Override menu base class
//
bool
MenuBetting::handleKey(int ch)
{
    betName_ = BetName::Invalid;
    bool handled = true;

    LOG_TRACE("MenuBetting::handleKey() key=" + std::to_string(ch));
    
    switch (ch)
    {
    case 'p': doBets(BetName::PassLine); break;
    case 'c': doBets(BetName::Come);     break;
    case 'd': doBets(BetName::DontPass); break;
    case 'k': doBets(BetName::DontCome); break;
    case 'l': doBets(BetName::Place);    break;
    case 'h': doBets(BetName::Hardway);  break;
    case 'f': doBets(BetName::Field);    break;
    case 'i': doBets(BetName::Buy);      break;
    case 'y': doBets(BetName::Lay);      break;
    case 'e': doBets(BetName::CandE);    break;
    case 'a': doBets(BetName::AnyCraps); break;
    case '7': doBets(BetName::AnySeven); break;
    case '1': doBets(BetName::Any711);   break;
    case 'n': doBets(BetName::Horn);     break;
    case 'w': doBets(BetName::World);    break;
    case 'o': doOddsBets();              break;
    case 'v': doProgressive();           break;
    case 'g': doBetFlags();              break;
    case 'x': doRemoveBets();            break;
    case 'u': doUndoLastBet();           break;
    case 'q': doQuickBet();              break;
    case 'r': doRollDice();              break;
    case 'R': DialogDeepRollHistory::instance().show(); break;
    case '.':
    case  27: back();                    break;
    default : handled = false;           break;
    }
    return handled;
}

//----------------------------------------------------------------

void
MenuBetting::doBets(BetName betName)
{
    betName_ = betName;

    switch(betName_)
    {
    case BetName::PassLine:
    case BetName::Come:
    case BetName::DontPass:
    case BetName::DontCome:
    case BetName::Field:
    case BetName::CandE:
    case BetName::AnyCraps:
    case BetName::AnySeven:
    case BetName::Any711:
    case BetName::World:
    case BetName::Horn:      doGetAmount(); break;
    case BetName::Place:
    case BetName::Buy:
    case BetName::Lay:
    case BetName::Hardway:   doGetPivot();  break;
    default:
        assert(true);
        throw std::runtime_error("MenuBetting::doBets() "
             "missing case block for bet name: " +
             EnumBetName::toString(betName_));
        break;
    }
}

//----------------------------------------------------------------

void
MenuBetting::populateCarrier()
{
    auto& cb = CarrierBet::instance();
    cb.clear();
    cb.setPlayerId(Ctrl::CrapsReaders::getUserPlayerId());
    cb.setBetName(betName_);
}

//----------------------------------------------------------------

void
MenuBetting::doGetAmount()
{
    LOG_TRACE("MenuBetting::doGetAmount() " + EnumBetName::toString(betName_));

    if (!badBet())
    {
        populateCarrier();
        activateDialogBetAmount();
    }
}

//----------------------------------------------------------------
//
// Check early for a legal bet so plapyer can avoid filling out a chain
// of menus only to be rejected at the final DialogBetAmount.
//
bool
MenuBetting::badBet() const
{
    std::string diag;
    bool isBetAllowed = false;
    
    (void) Ctrl::CrapsReaders::readBetIsAllowed(betName_, isBetAllowed, diag);
    if (!isBetAllowed)
    {
        DialogMessage::MessageText m;
        m.label = DialogMessage::MessageLabel::Info;
        m.brief = "Bet is not permitted at this time";
        m.detail = diag;

        DialogMessage::instance().configure(m);
        SurfaceManager::instance().pushSurface(&DialogMessage::instance());
        return true;
    }
    return false;
}

//----------------------------------------------------------------

void
MenuBetting::doGetPivot()
{
    LOG_TRACE("MenuBetting::doGetPivot() " + EnumBetName::toString(betName_));

    populateCarrier();
    activateMenuPivot();
}

//----------------------------------------------------------------

void
MenuBetting::doOddsBets()
{
    populateCarrier();
    activateMenuOddsBet();
}

//----------------------------------------------------------------

void
MenuBetting::doProgressive()
{
    SurfaceManager::instance().pushSurface(&MenuProgressive::instance());
}

//----------------------------------------------------------------

void
MenuBetting::doBetFlags()
{
    if (Ctrl::CrapsReaders::readFlagBets().empty())
    {
        DialogMessage::MessageText m;
        m.label  = DialogMessage::MessageLabel::Info;
        m.brief  = "No Bets to Flag";
        m.detail = "You have no bets that can be turned off or on. "
                   "Place, Buy, Lay and Hardway bets can, and so can the "
                   "odds on a Pass Line, Don't Pass, Come or Don't Come bet.";
        DialogMessage::instance().configure(m);
        SurfaceManager::instance().pushSurface(&DialogMessage::instance());
        return;
    }
    SurfaceManager::instance().pushSurface(&MenuBetFlags::instance());
}

//----------------------------------------------------------------

void
MenuBetting::doRemoveBets()
{
    OperationManager::instance().removeBets();
}

//----------------------------------------------------------------

void
MenuBetting::doUndoLastBet()
{
    OperationManager::instance().undoLastBet();
}

//----------------------------------------------------------------

void
MenuBetting::doQuickBet()
{
    OperationManager::instance().applyQuickBets();
}

//----------------------------------------------------------------

void
MenuBetting::doRollDice()
{
    LOG_TRACE("MenuBetting::doRollDice()");
    
    if (SurfaceManager::instance().isActiveSurface(this))
        SurfaceManager::instance().popSurface();
    CuiSender::instance().reqRollDice();
}

//----------------------------------------------------------------

void
MenuBetting::activateDialogBetAmount()
{
    SurfaceManager::instance().pushSurface(&DialogBetAmount::instance());
}

//----------------------------------------------------------------

void
MenuBetting::activateMenuPivot()
{
    SurfaceManager::instance().pushSurface(&MenuPivot::instance());
}

//----------------------------------------------------------------

void
MenuBetting::activateMenuOddsBet()
{
    if (hasQualifyingOddsBets())
    {
        SurfaceManager::instance().pushSurface(&MenuOddsBet::instance());
    }
    else
    {
        DialogMessage::MessageText m;
        m.label = DialogMessage::MessageLabel::Info;
        m.brief = "Odds Bet: You have no qualifying odds capable bets";
        m.detail = "Only Pass, DontPass, Come and "
                   "DontCome bets can have odds";
        DialogMessage::instance().configure(m);
        
        SurfaceManager::instance().pushSurface(&DialogMessage::instance());
    }
}

//----------------------------------------------------------------

bool
MenuBetting::hasQualifyingOddsBets() const
{
    Gen::ErrorPass  ep;
    Craps::PlayerId pid;

    auto rc = Ctrl::CrapsReaders::getUserPlayer(pid, ep);
    assert(rc == Gen::ReturnCode::Success);

    bool haveBets;
    rc = Ctrl::CrapsReaders::readPlayerHaveAnyOddsCapableBet(
        pid, haveBets, ep); 
    assert(rc == Gen::ReturnCode::Success);
    return haveBets;
}

//----------------------------------------------------------------
//
// MenuBetting::back() has unique behavior due to being
// invisible or not.
// 
// When MenuBetting is the active surface:
//     back() means make the menu invisible
//     MenuBetting is popped off the surface stack
//     Thereby MenuBetting is invisible to the user
//     ScreenCrapsTable keyHandler() takes over
//     ScreenCrapsTable keys are passed to MenuBetting anyway
//     No need to setOperationResult(), as there is no unwinding
//     No need to set shouldSkip(), as there is no undwinding
//    
// When MenuBetting is not the active surface:
//     back() takes no action
//     ScreenCrapsTable is already the visible surface
//     No need to setOperationResult() as there is no unwinding
//     No need to set shouldSkip() as there is no unwinding
//    
void
MenuBetting::back()
{
    if (SurfaceManager::instance().isActiveSurface(this))
    {
        SurfaceManager::instance().popSurface();  // Become invisible
    }

    // Else ignore key, nothing to do. ScreenCrapsTable is visible
}

//----------------------------------------------------------------

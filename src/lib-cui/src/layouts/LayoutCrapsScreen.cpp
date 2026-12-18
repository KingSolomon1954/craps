//----------------------------------------------------------------
//
// File: LayoutCrapsScreen.cpp
//
//----------------------------------------------------------------

#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/layouts/LayoutConsole.h>
#include <cui/layouts/LayoutPlayerArea.h>
#include <cui/layouts/LayoutTitleBar.h>
#include <cui/core/CuiUtils.h>
#include <cassert>

using namespace Cui;

//----------------------------------------------------------------
//
// Note: this file calls wnoutrefresh() directly rather than
// CuiUtils::transfer(). The window here spans the whole screen and the
// panels draw into it first, then call back to touch up junctions.
// transfer() marks the entire window changed, so it would copy the blank
// interior over the panels already drawn. wnoutrefresh() copies only
// the lines that were actually changed.
//

//----------------------------------------------------------------
//
// pWin is owned by ScreenCrapsTable. In this class we borrow it 
// to draw borders. Several Panels call into here later to fix 
// up borders surrounding their Panel.
//
void
LayoutCrapsScreen::init(WINDOW* pWin)
{
    assert(pWin_ == nullptr);
    pWin_ = pWin;
}

//----------------------------------------------------------------

LayoutCrapsScreen&
LayoutCrapsScreen::instance()
{
    assert(pWin_);
    static LayoutCrapsScreen lcs;
    return lcs;
}

//----------------------------------------------------------------
//
// Draw borders surrounding all the ScreenCrapsTable Panels.
/*    
   ┌──────────────────────────────────────┬──────────────┐
   │            Title Bar                 │    Dice      │
   ├──────────────────────────────────────┤  Animation   │
   │           Roll History               │              │
   ├──────────────────────────────────────┤              │
   │                                      │              │
   │          Player Area                 │              │
   │                                      │              │
   ├──────────────────────────────────────┼──────────────┤
   │             Messages                 │ House Brief  │
   │                                      ├──────────────┤
   │                                      │ Player Brief │
   ├──────────────────────────────────────┴──────────────┤                                                     ┤
   │                        NavBar                       │
   └─────────────────────────────────────────────────────┘

   This layout is drawn once. Later, Panels will call
   into this class to touch up their surrounding borders 
   to align with internal borders they might have.
*/

void
LayoutCrapsScreen::draw()
{
    using C = LayoutConsole;
    using L = LayoutCrapsScreen;

    box(pWin_, 0, 0);  // 0,0 uses default chars vert and horiz char
    
    // Horizontal lines
    mvwhline(pWin_, L::rollHistBorderTopRow,    L::rollHistBorderLeftCol,    0, L::rollHistBorderWidth);
    mvwhline(pWin_, L::playerAreaBorderTopRow,  L::playerAreaBorderLeftCol,  0, L::playerAreaBorderWidth);
    mvwhline(pWin_, L::messageBorderTopRow,     L::messageBorderLeftCol,     0, L::messageBorderWidth);
    mvwhline(pWin_, L::houseBriefBorderTopRow,  L::houseBriefBorderLeftCol,  0, L::houseBriefBorderWidth);
    mvwhline(pWin_, L::playerBriefBorderTopRow, L::playerBriefBorderLeftCol, 0, L::playerBriefBorderWidth);
    mvwhline(pWin_, C::navBorderTopRow,         C::navBorderLeftCol,         0, C::navBorderWidth);

    // Vertical lines
    mvwvline(pWin_, L::animationBorderTopRow,   L::animationBorderLeftCol,   0, L::animationBorderHeight);
    mvwvline(pWin_, L::houseBriefBorderTopRow,  L::houseBriefBorderLeftCol,  0, L::houseBriefBorderHeight);
    mvwvline(pWin_, L::playerBriefBorderTopRow, L::playerBriefBorderLeftCol, 0, L::playerBriefBorderHeight);

    // Junctions on top border
    mvwaddch(pWin_, L::titleBarBorderTopRow, L::titleBarBorderRightCol, ACS_TTEE);

    // Junctions on left border
    mvwaddch(pWin_, L::rollHistBorderTopRow,   L::rollHistBorderLeftCol,   ACS_LTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, L::playerAreaBorderLeftCol, ACS_LTEE);
    mvwaddch(pWin_, L::messageBorderTopRow,    L::messageBorderLeftCol,    ACS_LTEE);

    // Junctions on right border
    mvwaddch(pWin_, L::houseBriefBorderTopRow,  L::houseBriefBorderRightCol,  ACS_RTEE);
    mvwaddch(pWin_, L::playerBriefBorderTopRow, L::playerBriefBorderRightCol, ACS_RTEE);

    // Junctions at column split
    mvwaddch(pWin_, L::rollHistBorderTopRow,    L::rollHistBorderRightCol,   ACS_RTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow,  L::playerAreaBorderRightCol, ACS_RTEE);
    mvwaddch(pWin_, L::messageBorderTopRow,     L::messageBorderRightCol,    ACS_PLUS);
    mvwaddch(pWin_, L::playerBriefBorderTopRow, L::playerBriefBorderLeftCol, ACS_LTEE);
    mvwaddch(pWin_, L::playerBriefBorderBotRow, L::playerBriefBorderLeftCol, ACS_BTEE);

    // Navbar junctions
    mvwaddch(pWin_, C::navBorderTopRow, C::navBorderLeftCol,  ACS_LTEE);
    mvwaddch(pWin_, C::navBorderTopRow, C::navBorderRightCol, ACS_RTEE);
    assert(C::navBorderRightCol == 99);

    wnoutrefresh(pWin_);   // Not transfer(): see note at top of file
}

//----------------------------------------------------------------
//
// Fix up junctions for outer borders for all players view
//
void
LayoutCrapsScreen::drawExternalJunctionsAllPlayers()
{
    using L = LayoutCrapsScreen;
    using A = LayoutAllPlayers;
    
    // Has 4 junctions to apply
    mvwaddch(pWin_, L::playerAreaBorderTopRow, A::col2, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, A::col3, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderBotRow, A::col2, ACS_BTEE);
    mvwaddch(pWin_, L::playerAreaBorderBotRow, A::col3, ACS_BTEE);

    wnoutrefresh(pWin_);   // Not transfer(): see note at top of file
}

//----------------------------------------------------------------
//
// Restores player area junctions to a smooth rectangle
//
void
LayoutCrapsScreen::eraseExternalJunctionsAllPlayers()
{
    using L = LayoutCrapsScreen;
    using A = LayoutAllPlayers;
    
    // Has 4 junctions to restore
    mvwaddch(pWin_, L::playerAreaBorderTopRow, A::col2, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, A::col3, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderBotRow, A::col2, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderBotRow, A::col3, ACS_HLINE);

    // Doesn't need transfer(). Erase is always followed by draw()
}

//----------------------------------------------------------------
//
// Fix up junctions for outer borders for one player view
//
void
LayoutCrapsScreen::drawExternalJunctionsOnePlayer()
{
    using L = LayoutCrapsScreen;
    using O = LayoutOnePlayer;

    // Top border
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col2, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col3, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col4, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col5, ACS_TTEE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col6, ACS_TTEE);

    // Left border    
    mvwaddch(pWin_, O::rowField,    L::playerAreaBorderLeftCol, ACS_LTEE);
    mvwaddch(pWin_, O::rowCraps,    L::playerAreaBorderLeftCol, ACS_LTEE);
    mvwaddch(pWin_, O::rowLineBets, L::playerAreaBorderLeftCol, ACS_LTEE);
    
    // Right border    
    mvwaddch(pWin_, O::rowField,    L::playerAreaBorderRightCol, ACS_RTEE);
    mvwaddch(pWin_, O::rowCraps,    L::playerAreaBorderRightCol, ACS_RTEE);
    mvwaddch(pWin_, O::rowLineBets, L::playerAreaBorderRightCol, ACS_RTEE);

    wnoutrefresh(pWin_);   // Not transfer(): see note at top of file
}

//----------------------------------------------------------------
//
// Restores table area junctions to a smooth square
//
void
LayoutCrapsScreen::eraseExternalJunctionsOnePlayer()
{
    using L = LayoutCrapsScreen;
    using O = LayoutOnePlayer;

    // Top border
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col2, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col3, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col4, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col5, ACS_HLINE);
    mvwaddch(pWin_, L::playerAreaBorderTopRow, O::col6, ACS_HLINE);

    // Left border    
    mvwaddch(pWin_, O::rowField,    L::playerAreaBorderLeftCol, ACS_VLINE);
    mvwaddch(pWin_, O::rowCraps,    L::playerAreaBorderLeftCol, ACS_VLINE);
    mvwaddch(pWin_, O::rowLineBets, L::playerAreaBorderLeftCol, ACS_VLINE);
    
    // Right border    
    mvwaddch(pWin_, O::rowField,    L::playerAreaBorderRightCol, ACS_VLINE);
    mvwaddch(pWin_, O::rowCraps,    L::playerAreaBorderRightCol, ACS_VLINE);
    mvwaddch(pWin_, O::rowLineBets, L::playerAreaBorderRightCol, ACS_VLINE);

    // Doesn't need transfer(). Erase is always followed by draw()
}

//----------------------------------------------------------------
//
// Fix up junctions for outer borders for title bar
//
void
LayoutCrapsScreen::drawExternalJunctionsTitleBar()
{
    using L = LayoutCrapsScreen;
    using T = LayoutTitleBar;

    // Top border
    mvwaddch(pWin_, L::titleBarBorderTopRow, T::col1, ACS_TTEE);
    mvwaddch(pWin_, L::titleBarBorderTopRow, T::col2, ACS_TTEE);
    mvwaddch(pWin_, L::titleBarBorderTopRow, T::col3, ACS_TTEE);

    // Bottom border
    mvwaddch(pWin_, L::titleBarBorderBotRow, T::col1, ACS_BTEE);
    mvwaddch(pWin_, L::titleBarBorderBotRow, T::col2, ACS_BTEE);
    mvwaddch(pWin_, L::titleBarBorderBotRow, T::col3, ACS_BTEE);

    wnoutrefresh(pWin_);   // Not transfer(): see note at top of file
}

//----------------------------------------------------------------

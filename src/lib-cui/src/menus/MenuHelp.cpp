//----------------------------------------------------------------
//
// File: MenuHelp.cpp
//
//----------------------------------------------------------------

#include <cui/menus/MenuHelp.h>
#include <cui/core/HelpText.h>
#include <cui/dialogs/DialogMessage.h>
#include <controller/core/Globals.h>
#include <gen/BuildInfo.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <gen/Logger.h>

using namespace Cui;

namespace {

// Documentation address of the running build: its own version's folder
// for a release, "latest/" for a development build.
std::string
docsUrl()
{
    return HelpText::docsBaseUrl(Gbl::pBuildInfo->describe());
}

} // namespace

//----------------------------------------------------------------

MenuHelp::MenuHelp()
    : MenuBase("MenuHelp")
{
    // Create an initial WINDOW at location 0,0. Gets positioned later.
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
    fillWindow();
}

//----------------------------------------------------------------

MenuHelp&
MenuHelp::instance()
{
    static MenuHelp menu;
    return menu;
}

//----------------------------------------------------------------
//
// Fills in the window like this, just this once at init time.
//
// Later, multiple calls to draw() just transfers the already
// filled window.
//
//    0123456789 123456789 1234
// 0  ┌───────────────────────┐
// 1  │ Help Menu             │
// 2  ├───────────────────────┤
// 3  │ [q] Quick Start       │
// 4  │ [k] Keys              │
// 5  │ [u] User Guide        │
// 6  │ [a] About             │
// 7  │ [. or esc] Back       │
// 8  └───────────────────────┘
//
void
MenuHelp::fillWindow()
{
    box(pWin_, 0, 0);

    // Horizontal separator below the title
    mvwhline(pWin_, 2, 1, ACS_HLINE, winSize_.cols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, winSize_.cols - 1, ACS_RTEE);

    mvwaddstr(pWin_,  1, 2, "Help Menu");
    mvwaddstr(pWin_,  3, 2, "[q] Quick Start");
    mvwaddstr(pWin_,  4, 2, "[k] Keys");
    mvwaddstr(pWin_,  5, 2, "[u] User Guide");
    mvwaddstr(pWin_,  6, 2, "[a] About");
    mvwaddstr(pWin_,  7, 2, "[. or esc] Back");
}

//----------------------------------------------------------------
//
// SurfaceManager wants our window size and more.
// This occurs in context of SurfaceManager::pushSurface()
// SurfaceManager informs us shortly of our screen position.
// See setLocation() below.
//
LocationRequest
MenuHelp::getLocationRequest() const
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
MenuHelp::setLocation(WindowPosition pos)
{
    winPos_ = pos;   // MenuHelp is fixed size, no resizing needed
    repos(winPos_);  // Just need to re-position it
}

//----------------------------------------------------------------

void
MenuHelp::draw()
{
    LOG_TRACE("MenuHelp::draw()");

    touchwin(pWin_);   // ncurses problem? Have to force content refresh.
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------
//
// Override surface base class
//
bool
MenuHelp::handleKey(int ch)
{
    bool handled = true;
    switch(ch)
    {
    case 'q': doQuickStart();   break;
    case 'k': doKeys();         break;
    case 'u': doUserGuide();    break;
    case 'a': doAbout();        break;
    case '.':
    case 27 : back();           break;
    default : handled = false;  break;
    }
    return handled;
}

//----------------------------------------------------------------

void
MenuHelp::doQuickStart()
{
    showText("Quick Start", HelpText::quickStart());
}

//----------------------------------------------------------------

void
MenuHelp::doKeys()
{
    showText("Keys", HelpText::keys());
}

//----------------------------------------------------------------

void
MenuHelp::doUserGuide()
{
    showText("User Guide", HelpText::userGuide(docsUrl()));
}

//----------------------------------------------------------------

void
MenuHelp::doAbout()
{
    showText("About", HelpText::about(Gbl::pBuildInfo->shortInfo(), docsUrl()));
}

//----------------------------------------------------------------

void
MenuHelp::showText(const std::string& title, const std::string& text)
{
    DialogMessage::MessageText m;
    m.label  = DialogMessage::MessageLabel::None;
    m.brief  = title;
    m.detail = text;
    DialogMessage::instance().configure(m);
    SurfaceManager::instance().pushSurface(&DialogMessage::instance());
}

//----------------------------------------------------------------

void
MenuHelp::back()
{
    // Set our own state in base class to reflect cancel.
    // Also informs parent surfaces of the state of operation.
    // In turn, parent menus can decide if they are skipped
    // when unwinding the menu stack.
    //
    setOperationResult(OperationResult::Cancel);  // base class
    SurfaceManager::instance().popSurfaces();
}

//----------------------------------------------------------------

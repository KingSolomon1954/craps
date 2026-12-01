//----------------------------------------------------------------
//
// File: ScreenStats.cpp
//
//----------------------------------------------------------------

#include <cui/screens/ScreenStats.h>
#include <cui/core/CuiUtils.h>
#include <cui/managers/ColorManager.h>
#include <cui/layouts/LayoutConsole.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/panels/WindowNavBar.h>
#include <gen/Logger.h>
#include <algorithm>
#include <string>

using namespace Cui;

namespace {

// The screen covers rows 0 through 38, down to and including the rule above
// the WindowNavBar, which it draws itself so no mark of the table screen's
// nav bar is left in it. The WindowNavBar below stays in view.
constexpr int Rows      = LayoutConsole::navBorderTopRow + 1;  // 39
constexpr int TitleRow  = 1;
constexpr int TabRow    = 3;
constexpr int BodyTop   = 5;
constexpr int BodyBot   = Rows - 3;                        // 36
constexpr int InnerCols = LayoutConsole::width - 2;        // 98

// Put text at a row and column, cut to what fits before the right border.
void
put(WINDOW* pWin, int row, int col, const std::string& text)
{
    const int room = LayoutConsole::width - 1 - col;
    if (room <= 0) return;
    mvwaddnstr(pWin, row, col, text.c_str(), room);
}

} // namespace

//----------------------------------------------------------------

ScreenStats::ScreenStats()
    : ScreenBase("ScreenStats")
{
    newWindow(Rows, LayoutConsole::width,
              LayoutConsole::topRow, LayoutConsole::leftCol);
}

//----------------------------------------------------------------

ScreenStats&
ScreenStats::instance()
{
    static ScreenStats screen;
    return screen;
}

//----------------------------------------------------------------

LocationRequest
ScreenStats::getLocationRequest() const
{
    LocationRequest req;
    req.kind      = LocationKind::FullScreen;
    req.size.rows = Rows;
    req.size.cols = LayoutConsole::width;
    return req;
}

//----------------------------------------------------------------

void
ScreenStats::setLocation(WindowPosition pos)
{
    winPos_ = pos;      // Always 0,0: the screen is the whole terminal
    repos(winPos_);
}

//----------------------------------------------------------------

void
ScreenStats::open(StatsKind kind, std::vector<StatsSubject> subjects,
                  std::size_t index)
{
    nav_.open(kind, std::move(subjects), index);
}

//----------------------------------------------------------------

void
ScreenStats::draw()
{
    werase(pWin_);
    drawFrame();
    drawTitle();
    drawTabs();
    drawBody();

    touchwin(pWin_);
    CuiUtils::transfer(pWin_);

    drawNavBar();
}

//----------------------------------------------------------------
//
// The border, and horizontal rules under the title, under the tabs and
// above the key line.
//
void
ScreenStats::drawFrame()
{
    const int last = LayoutConsole::width - 1;

    // Top border, the sides, and the rule above the WindowNavBar.
    mvwhline(pWin_, 0, 1, ACS_HLINE, InnerCols);
    mvwaddch(pWin_, 0, 0,    ACS_ULCORNER);
    mvwaddch(pWin_, 0, last, ACS_URCORNER);
    mvwvline(pWin_, 1, 0,    ACS_VLINE, Rows - 2);
    mvwvline(pWin_, 1, last, ACS_VLINE, Rows - 2);

    for (int row : {TitleRow + 1, TabRow + 1, Rows - 1})
    {
        mvwhline(pWin_, row, 1, ACS_HLINE, InnerCols);
        mvwaddch(pWin_, row, 0,    ACS_LTEE);
        mvwaddch(pWin_, row, last, ACS_RTEE);
    }
}

//----------------------------------------------------------------
//
// "Player Statistics: Lefty the Gambler (2 of 5)             [ Session ]"
//
void
ScreenStats::drawTitle()
{
    const std::string kind = StatsNavigator::kindName(nav_.kind());

    wattron(pWin_, A_BOLD);
    put(pWin_, TitleRow, 2, kind + " Statistics");
    wattroff(pWin_, A_BOLD);

    int col = 2 + static_cast<int>(kind.size()) + 11 + 2;   // After the label

    if (nav_.hasSubject())
    {
        const auto& s = nav_.subject();
        const bool isPlayer = (nav_.kind() == StatsKind::Player);

        // Only a player at the table has a color.
        attr_t attrs = A_BOLD;
        if (isPlayer)
        {
            if (const auto color = ColorManager::instance().getPlayerColor(s.id))
            {
                attrs |= COLOR_PAIR(ColorManager::instance().pair(*color));
            }
        }
        wattron(pWin_, attrs);
        put(pWin_, TitleRow, col, s.name);
        wattroff(pWin_, attrs);

        col += static_cast<int>(s.name.size()) + 1;
        put(pWin_, TitleRow, col,
            "(" + std::to_string(nav_.subjectIndex() + 1) + " of " +
            std::to_string(nav_.numSubjects()) + ")");
    }
    else
    {
        put(pWin_, TitleRow, col, "(none)");
    }

    // Session or All-Time at the right.
    const std::string view = std::string("[ ") +
                             StatsNavigator::viewName(nav_.view()) + " ]";
    wattron(pWin_, A_REVERSE);
    put(pWin_, TitleRow,
        LayoutConsole::width - 2 - static_cast<int>(view.size()), view);
    wattroff(pWin_, A_REVERSE);
}

//----------------------------------------------------------------
//
// One tab for each screen, the current one in reverse video.
//
void
ScreenStats::drawTabs()
{
    int col = 2;
    const auto& pages = StatsNavigator::pages(nav_.kind());

    for (std::size_t i = 0; i < pages.size(); i++)
    {
        const std::string label = " " + pages[i].tab + " ";
        const bool current = (i == nav_.pageIndex());

        if (current) wattron(pWin_, A_REVERSE | A_BOLD);
        put(pWin_, TabRow, col, label);
        if (current) wattroff(pWin_, A_REVERSE | A_BOLD);

        col += static_cast<int>(label.size()) + 1;
    }
}

//----------------------------------------------------------------
//
// Stage 1: say which screen this will be. The screens themselves come
// in later stages.
//
void
ScreenStats::drawBody()
{
    int row = BodyTop;
    wattron(pWin_, A_BOLD);
    put(pWin_, row, 2,
        nav_.page().name + "  (screen " +
        std::to_string(nav_.pageIndex() + 1) + " of " +
        std::to_string(nav_.numPages()) + ")");
    wattroff(pWin_, A_BOLD);
    row += 2;

    if (!nav_.hasSubject())
    {
        put(pWin_, row, 2, std::string("There is no ") +
            (nav_.kind() == StatsKind::Table ? "table" : "player") +
            " to show.");
        return;
    }

    const auto& s = nav_.subject();
    put(pWin_, row++, 2, "Subject: " + s.name);
    put(pWin_, row++, 2, std::string("Showing: ") +
                         StatsNavigator::viewName(nav_.view()) +
                         " statistics");
    row++;
    put(pWin_, row, 2, "The statistics for this screen are not shown yet.");
    (void) BodyBot;
}

//----------------------------------------------------------------

//
// The keys go in the WindowNavBar, as on the table screen: the keys of this
// screen to the left of the bar, Help and Quit to the right, where they are
// on the table screen.
//
void
ScreenStats::drawNavBar()
{
    constexpr std::size_t LeftWidth = 68;   // Columns, to the divider

    std::string left =
        " [← →] Screen  [Tab] Session/All-Time [n] Next [p] Prev"
        "  [Esc] Back";

    // Pad by columns, not bytes: each arrow is three bytes and one column.
    std::size_t columns = 0;
    for (unsigned char c : left)
    {
        if ((c & 0xC0) != 0x80) columns++;      // Not a continuation byte
    }
    if (columns < LeftWidth) left.append(LeftWidth - columns, ' ');

    auto& nav = WindowNavBar::instance();
    nav.configure(left + "|         [H] Help   [Q] Quit");
    nav.draw();
}

//----------------------------------------------------------------

bool
ScreenStats::handleKey(int ch)
{
    switch (ch)
    {
    case KEY_LEFT:   nav_.prevPage();    break;
    case KEY_RIGHT:  nav_.nextPage();    break;
    case '\t':       nav_.toggleView();  break;
    case 'n':        nav_.nextSubject(); break;
    case 'p':        nav_.prevSubject(); break;
    case 'H':
    case 'Q':        // Help and Quit are the table screen's, kept here
        return WindowNavBar::instance().handleKey(ch);
    case '.':
    case 27:         back();             return true;
    default:         return false;
    }

    SurfaceManager::instance().draw(this);
    return true;
}

//----------------------------------------------------------------

void
ScreenStats::back()
{
    setOperationResult(OperationResult::Cancel);
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

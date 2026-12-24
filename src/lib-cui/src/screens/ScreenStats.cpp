//----------------------------------------------------------------
//
// File: ScreenStats.cpp
//
//----------------------------------------------------------------

#include <cui/screens/ScreenStats.h>
#include <cui/core/CuiUtils.h>
#include <cui/managers/ColorManager.h>
#include <cui/core/StatsFormat.h>
#include <cui/core/ShownRolls.h>
#include <cui/core/StatsReports.h>
#include <controller/core/CrapsReaders.h>
#include <gen/ErrorPass.h>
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
    scroll_ = 0;
    load();
}

//----------------------------------------------------------------

void
ScreenStats::load()
{
    loadError_.clear();
    tableSnap_  = {};
    playerSnap_ = {};
    if (!nav_.hasSubject()) return;

    Gen::ErrorPass ep;
    Gen::ReturnCode rc = Gen::ReturnCode::Fail;
    if (nav_.kind() == StatsKind::Table)
    {
        rc = Ctrl::CrapsReaders::readTableStatsSnapshot(
                 nav_.subject().id, tableSnap_, ep);
    }
    else
    {
        rc = Ctrl::CrapsReaders::readPlayerStatsSnapshot(
                 nav_.subject().id, playerSnap_, ep);
    }

    if (rc != Gen::ReturnCode::Success)
    {
        loadError_ = ep.fullDesc();
        if (loadError_.empty()) loadError_ = "Reason unknown.";
        LOG_ERROR("ScreenStats::load(): " + loadError_);
    }
}

//----------------------------------------------------------------

StatsLines
ScreenStats::buildLines() const
{
    if (!loadError_.empty())
    {
        return StatsReports::unavailable(loadError_);
    }

    const std::string& page = nav_.page().name;
    if (page == "Overview")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableOverview (tableSnap_,  nav_.view())
            : StatsReports::playerOverview(playerSnap_, nav_.view());
    }
    if (page == "Dice" && nav_.kind() == StatsKind::Table)
    {
        return StatsReports::tableDice(tableSnap_, nav_.view());
    }
    if (page == "Roll History" && nav_.kind() == StatsKind::Table)
    {
        // The rolls the table in play has made, as far as they were shown.
        const bool inPlay = nav_.hasSubject() && nav_.subject().atTable &&
                            !tableSnap_.fromFile;
        return StatsReports::rollHistory(ShownRolls::instance().rolls(),
                                         inPlay, nav_.view());
    }
    if (page == "Bank And Sessions")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableBank (tableSnap_,  nav_.view(), scroll_)
            : StatsReports::playerBank(playerSnap_, nav_.view(), scroll_);
    }
    if (page == "Bets")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableBets (tableSnap_,  nav_.view())
            : StatsReports::playerBets(playerSnap_, nav_.view());
    }
    if (page == "Progressive")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableProgressive (tableSnap_,  nav_.view())
            : StatsReports::playerProgressive(playerSnap_, nav_.view());
    }
    if (page == "Proposition And Hardways")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tablePropsHard (tableSnap_,  nav_.view())
            : StatsReports::playerPropsHard(playerSnap_, nav_.view());
    }
    if (page == "Line Bets")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableLineBets (tableSnap_,  nav_.view())
            : StatsReports::playerLineBets(playerSnap_, nav_.view());
    }
    if (page == "Repeaters")
    {
        return (nav_.kind() == StatsKind::Table)
            ? StatsReports::tableRepeaters (tableSnap_,  nav_.view())
            : StatsReports::playerRepeaters(playerSnap_, nav_.view());
    }
    if (page == "Streaks" && nav_.kind() == StatsKind::Table)
    {
        return StatsReports::tableStreaks(tableSnap_, nav_.view());
    }
    return StatsReports::notBuilt(page);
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
// The name of the screen, then its lines.
//
void
ScreenStats::drawBody()
{
    wattron(pWin_, A_BOLD);
    put(pWin_, BodyTop, 2,
        nav_.page().name + "  (screen " +
        std::to_string(nav_.pageIndex() + 1) + " of " +
        std::to_string(nav_.numPages()) + ")");
    wattroff(pWin_, A_BOLD);

    if (!nav_.hasSubject())
    {
        put(pWin_, BodyTop + 2, 2, std::string("There is no ") +
            (nav_.kind() == StatsKind::Table ? "table" : "player") +
            " to show.");
        return;
    }

    const StatsLines lines = buildLines();
    scroll_ = lines.scrollPos();   // As the report clamped it
    drawLines(lines);
}

//----------------------------------------------------------------

namespace {

// Columns on the screen. Each UTF-8 character is one.
int
columnsOf(const std::string& s)
{
    int n = 0;
    for (unsigned char c : s)
    {
        if ((c & 0xC0) != 0x80) n++;
    }
    return n;
}

attr_t
attrFor(StatsStyle style)
{
    auto& cm = ColorManager::instance();
    switch (style)
    {
    case StatsStyle::Bold:      return A_BOLD;
    case StatsStyle::Dim:       return A_DIM;
    case StatsStyle::Win:       return COLOR_PAIR(cm.pair(Color::MessageWin));
    case StatsStyle::Lose:      return COLOR_PAIR(cm.pair(Color::MessageLose));
    case StatsStyle::Highlight: return COLOR_PAIR(cm.pair(Color::MessageHighlight)) | A_BOLD;
    case StatsStyle::RollSevenOut:
        return A_BOLD | COLOR_PAIR(cm.pair(Color::SevenOut));
    case StatsStyle::RollPassWin:
        return A_BOLD | COLOR_PAIR(cm.pair(Color::PassLineWinner));
    case StatsStyle::RollPoint:
        return A_BOLD | COLOR_PAIR(cm.pair(Color::Point));
    case StatsStyle::Plain:     break;
    }
    return A_NORMAL;
}

constexpr int LeftCol    = StatsLayout::PairLeftCol;
constexpr int RightCol   = StatsLayout::PairRightCol;
constexpr int PairWidth  = StatsLayout::PairWidth;
constexpr int FirstLine  = BodyTop + 2;

} // namespace

//----------------------------------------------------------------

void
ScreenStats::drawLines(const StatsLines& lines)
{
    int row = FirstLine;
    for (const auto& line : lines.lines())
    {
        if (row > BodyBot) break;

        switch (line.kind)
        {
        case StatsLine::Kind::Blank:
            break;
        case StatsLine::Kind::Heading:
            wattron(pWin_, A_BOLD | A_UNDERLINE);
            put(pWin_, row, LeftCol, line.text);
            wattroff(pWin_, A_BOLD | A_UNDERLINE);
            break;
        case StatsLine::Kind::Note:
            wattron(pWin_, A_DIM);
            put(pWin_, row, LeftCol, line.text);
            wattroff(pWin_, A_DIM);
            break;
        case StatsLine::Kind::Pairs:
            drawPair(row, LeftCol, PairWidth, line.left);
            if (line.hasRight)
            {
                drawPair(row, RightCol, PairWidth, line.right);
            }
            break;
        case StatsLine::Kind::Cells:
            for (const auto& cell : line.cells)
            {
                drawCell(row, cell);
            }
            break;
        case StatsLine::Kind::Bars:
            drawBar(row, StatsLayout::GraphLeftCol, line.leftBar);
            if (line.hasRightBar)
            {
                drawBar(row, StatsLayout::GraphRightCol, line.rightBar);
            }
            break;
        }
        row++;
    }
}

//----------------------------------------------------------------

void
ScreenStats::drawCell(int row, const StatsCell& cell)
{
    const int cols  = columnsOf(cell.text);
    const int start = cell.alignRight ? cell.col - cols + 1 : cell.col;

    const attr_t attrs = attrFor(cell.style);
    wattron(pWin_, attrs);
    put(pWin_, row, start, cell.text);
    wattroff(pWin_, attrs);
}

//----------------------------------------------------------------
//
// "6  ████████████░  1,234  13.9%  13.9%", from the origin column.
//
void
ScreenStats::drawBar(int row, int origin, const StatsBar& b)
{
    using namespace StatsLayout;

    drawCell(row, {b.label, origin + 1, true, StatsStyle::Plain});

    const std::string bar =
        StatsFormat::bar(b.fraction, GraphBarWidth);
    wattron(pWin_, A_BOLD);
    put(pWin_, row, origin + GraphBarOff, bar);
    wattroff(pWin_, A_BOLD);

    drawCell(row, {b.count,    origin + GraphCountEnd, true,
                   StatsStyle::Plain});
    drawCell(row, {b.share,    origin + GraphShareEnd, true,
                   StatsStyle::Plain});
    drawCell(row, {b.expected, origin + GraphExpEnd,   true,
                   StatsStyle::Dim});
}

//----------------------------------------------------------------
//
// "Label ............. value", the value ending at the right edge of the
// width.
//
void
ScreenStats::drawPair(int row, int col, int width, const StatsPair& pair)
{
    const int valueCols = columnsOf(pair.value);
    int labelCols       = columnsOf(pair.label);

    const int maxLabel = width - valueCols - 2;
    std::string label  = pair.label;
    if (labelCols > maxLabel && maxLabel > 0)
    {
        label.resize(static_cast<std::size_t>(maxLabel));   // ASCII labels
        labelCols = maxLabel;
    }

    put(pWin_, row, col, label);

    const int dotsFrom = col + labelCols + 1;
    const int dotsTo   = col + width - valueCols - 1;
    if (dotsTo > dotsFrom)
    {
        wattron(pWin_, A_DIM);
        put(pWin_, row, dotsFrom,
            std::string(static_cast<std::size_t>(dotsTo - dotsFrom), '.'));
        wattroff(pWin_, A_DIM);
    }

    const attr_t attrs = attrFor(pair.style);
    wattron(pWin_, attrs);
    put(pWin_, row, col + width - valueCols, pair.value);
    wattroff(pWin_, attrs);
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
    case KEY_LEFT:   nav_.prevPage();    scroll_ = 0; break;
    case KEY_RIGHT:  nav_.nextPage();    scroll_ = 0; break;
    case '\t':       nav_.toggleView();  scroll_ = 0; break;
    case 'n':        nav_.nextSubject(); scroll_ = 0; load(); break;
    case 'p':        nav_.prevSubject(); scroll_ = 0; load(); break;
    case KEY_UP:     scroll_ = std::max(0, scroll_ - 1);  break;
    case KEY_DOWN:   scroll_++;                           break;
    case KEY_PPAGE:  scroll_ = std::max(0, scroll_ - 10); break;
    case KEY_NPAGE:  scroll_ += 10;                       break;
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

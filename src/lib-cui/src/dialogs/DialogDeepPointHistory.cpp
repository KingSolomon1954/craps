//----------------------------------------------------------------
//
// File: DialogDeepPointHistory.cpp
//
//----------------------------------------------------------------

#include <cui/dialogs/DialogDeepPointHistory.h>
#include <cui/managers/ColorManager.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <cui/core/ShownRolls.h>
#include <gen/Logger.h>
#include <string>

using namespace Cui;

//----------------------------------------------------------------

DialogDeepPointHistory::DialogDeepPointHistory()
    : DialogBase("DialogDeepPointHistory")
{
    winSize_.rows = WinRows;
    winSize_.cols = WinCols;
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
}

//----------------------------------------------------------------

DialogDeepPointHistory&
DialogDeepPointHistory::instance()
{
    static DialogDeepPointHistory d;
    return d;
}

//----------------------------------------------------------------

void
DialogDeepPointHistory::show()
{
    SurfaceManager::instance().pushSurface(this);
}

//----------------------------------------------------------------

LocationRequest
DialogDeepPointHistory::getLocationRequest() const
{
    LocationRequest req;
    req.kind      = LocationKind::Dialog;
    req.size.rows = WinRows;
    req.size.cols = WinCols;
    req.direction = Direction::Right;
    return req;
}

//----------------------------------------------------------------

void
DialogDeepPointHistory::setLocation(WindowPosition pos)
{
    winPos_ = pos;
    repos(winPos_);        // Fixed size; only needs placing
}

//----------------------------------------------------------------

std::string
DialogDeepPointHistory::centered(const std::string& text, int width)
{
    const int len = static_cast<int>(text.size());
    if (len >= width) return text;
    const int left = (width - len) / 2;
    return std::string(left, ' ') + text + std::string(width - len - left, ' ');
}

//----------------------------------------------------------------

std::string
DialogDeepPointHistory::resultText(const Craps::PointRecord& e)
{
    return e.winner ? "Winner" : "7-out";
}

//----------------------------------------------------------------
//
//      0123456789 123456789 123456789 1
//  0   ┌─────────────────────────────┐
//  1   │ Deep Point History          │
//  2   ├────┬───────┬───────┬────────┤
//  3   │    │ Point │ Span  │ Result │
//  4   ├────┼───────┼───────┼────────┤
//  5   │  1 │   4   │   8   │ 7-out  │
//  .   │ ...                         │
// 24   │ 20 │   8   │   1   │ 7-out  │
// 25   ├────┴───────┴───────┴────────┤
// 26   │ [. or esc] Back             │
// 27   └─────────────────────────────┘
//
void
DialogDeepPointHistory::draw()
{
    werase(pWin_);

    drawBorders();
    mvwaddstr(pWin_, 1, 2, "Deep Point History");
    mvwaddstr(pWin_, WinRows - 2, 2, "[. or esc] Back");

    // Column heads
    int x = 1 + NumW + 1;
    mvwaddstr(pWin_, 3, x + 1, "Point");
    x += PointW + 1;
    mvwaddstr(pWin_, 3, x + 1, "Span");
    x += SpanW + 1;
    mvwaddstr(pWin_, 3, x + 1, "Result");

    drawRows();

    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

void
DialogDeepPointHistory::drawBorders()
{
    box(pWin_, 0, 0);

    const int topSep  = 2;
    const int headSep = 4;
    const int botSep  = WinRows - 3;

    for (const int row : {topSep, headSep, botSep})
    {
        mvwhline(pWin_, row, 1, ACS_HLINE, WinCols - 2);
        mvwaddch(pWin_, row, 0, ACS_LTEE);
        mvwaddch(pWin_, row, WinCols - 1, ACS_RTEE);
    }

    // The three vertical lines between the four columns
    const int xs[3] = {1 + NumW,
                       1 + NumW + 1 + PointW,
                       1 + NumW + 1 + PointW + 1 + SpanW};
    for (const int x : xs)
    {
        mvwvline(pWin_, topSep + 1, x, ACS_VLINE, botSep - topSep - 1);
        mvwaddch(pWin_, topSep,  x, ACS_TTEE);
        mvwaddch(pWin_, headSep, x, ACS_PLUS);
        mvwaddch(pWin_, botSep,  x, ACS_BTEE);
    }
}

//----------------------------------------------------------------

void
DialogDeepPointHistory::drawRows()
{
    const auto entries = ShownRolls::instance().points();
    auto& colors = ColorManager::instance();

    for (int i = 0; i < Rows; i++)
    {
        const int row = 5 + i;

        // The number of the row, always
        std::string num = std::to_string(i + 1);
        num.insert(0, NumW - 1 - num.size(), ' ');
        mvwaddstr(pWin_, row, 1, num.c_str());

        if (static_cast<std::size_t>(i) >= entries.size()) continue;

        const Craps::PointRecord& e = entries[i];
        const attr_t attrs = A_BOLD | COLOR_PAIR(colors.pair(
            e.winner ? Color::PassLineWinner : Color::SevenOut));

        int x = 1 + NumW + 1;
        wattron(pWin_, attrs);
        mvwaddstr(pWin_, row, x, centered(std::to_string(e.point), PointW).c_str());
        x += PointW + 1;
        mvwaddstr(pWin_, row, x, centered(std::to_string(e.span), SpanW).c_str());
        x += SpanW + 1;
        mvwaddstr(pWin_, row, x, (" " + resultText(e)).c_str());
        wattroff(pWin_, attrs);
    }
}

//----------------------------------------------------------------

bool
DialogDeepPointHistory::handleKey(int ch)
{
    switch (ch)
    {
    case 10 :  // enter key
    case 27 :  // escape key
    case '.': back(); return true;
    default : return false;
    }
}

//----------------------------------------------------------------

void
DialogDeepPointHistory::back()
{
    setOperationResult(OperationResult::Acknowledged);
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

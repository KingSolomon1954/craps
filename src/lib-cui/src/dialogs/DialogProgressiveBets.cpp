//----------------------------------------------------------------
//
// File: DialogProgressiveBets.cpp
//
//----------------------------------------------------------------

#include <cui/dialogs/DialogProgressiveBets.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <controller/core/CrapsReaders.h>
#include <craps/ProgressiveMessages.h>
#include <fmt/format.h>
#include <gen/Logger.h>
#include <gen/MoneyUtils.h>
#include <algorithm>

using namespace Cui;
using Craps::ProgressiveKind;
namespace PM = Craps::ProgressiveMessages;

//----------------------------------------------------------------

namespace {

std::string
clip(std::string s, std::size_t width)
{
    if (s.size() > width) s.resize(width);
    return s;
}

} // namespace

//----------------------------------------------------------------

DialogProgressiveBets::DialogProgressiveBets()
    : DialogBase("DialogProgressiveBets")
{
    newWindow(winSize_.rows, winSize_.cols, winPos_.row, winPos_.col);
}

//----------------------------------------------------------------

DialogProgressiveBets&
DialogProgressiveBets::instance()
{
    static DialogProgressiveBets d;
    return d;
}

//----------------------------------------------------------------

void
DialogProgressiveBets::show(Page page)
{
    page_ = page;
    top_  = 0;
    SurfaceManager::instance().pushSurface(this);
}

//----------------------------------------------------------------

LocationRequest
DialogProgressiveBets::getLocationRequest() const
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
DialogProgressiveBets::setLocation(WindowPosition pos)
{
    winPos_ = pos;
    repos(winPos_);        // Fixed size; only needs placing
}

//----------------------------------------------------------------
//
// The player's bets, one row each, oldest first:
//
// Bet                Wager  Count  Pays now    Next tier        Notes
// PassLine Run         $10      2  -           3:4.7 (1 more)   royal
// Hardway Run 8         $5      1  3.3 to 1    2:39 (1 more)    locked
//
std::vector<DialogProgressiveBets::Row>
DialogProgressiveBets::myBetsRows() const
{
    using Reader = Ctrl::CrapsReaders;

    Gen::ErrorPass ep;
    std::vector<Reader::ProgressiveBetInfo> bets;
    (void) Reader::readProgressiveBets(Reader::getUserPlayerId(), bets, ep);

    std::vector<Row> rows;
    if (bets.empty())
    {
        rows.push_back({"You have no progressive bets. Press [p] to see what they pay.", 0});
        return rows;
    }

    rows.push_back({fmt::format("{:<18}{:>7}{:>7}  {:<12}{:<17}{}",
                                "Bet", "Wager", "Count", "Pays now",
                                "Next tier", "Notes"),
                    A_BOLD});

    for (const auto& b : bets)
    {
        const std::string pays = b.paying
            ? PM::oddsText(b.centiNow) + " to 1" : "-";
        const std::string next = b.hasNext
            ? fmt::format("{}:{} ({} more)", b.nextCount,
                          PM::oddsText(b.nextCenti), b.nextCount - b.count)
            : "at the top";

        std::string notes;
        if (b.royalAlive) notes += "royal";
        if (!b.removable) notes += std::string(notes.empty() ? "" : ", ") + "locked";

        rows.push_back({fmt::format("{:<18}{:>7}{:>7}  {:<12}{:<17}{}",
                            PM::label(b.kind, b.number),
                            Gen::MoneyUtils::toStringNoCommas(b.wager),
                            b.count, pays, next, notes),
                        b.paying ? A_BOLD : 0});
    }
    return rows;
}

//----------------------------------------------------------------
//
// Every bet and its ladder as this table has set it. A bet that takes a
// number has a row for each number.
//
std::vector<DialogProgressiveBets::Row>
DialogProgressiveBets::payoutRows() const
{
    const auto rules = Ctrl::CrapsReaders::readTableRules().progressive;

    std::vector<Row> rows;
    rows.push_back({"count:payout, to 1. 4:11 means a count of 4 pays 11 to 1.",
                    A_BOLD});
    for (const ProgressiveKind kind : Craps::EnumProgressiveKind::enumerators)
    {
        for (unsigned n = 0; n <= 10; ++n)
        {
            if (!Craps::EnumProgressiveKind::validNumber(kind, n)) continue;
            if (n != 0 && !Craps::EnumProgressiveKind::needsNumber(kind)) continue;
            rows.push_back({fmt::format("{:<18}{}", PM::label(kind, n),
                                PM::ladderText(rules.ladderFor(kind, n))), 0});
        }
    }
    return rows;
}

//----------------------------------------------------------------
//
//      0123456789 123456789 123456789 123456789 123456789 123456789 123456789 12345678
//  0   ┌──────────────────────────────────────────────────────────────────────────────┐
//  1   │ Progressive Bets                                                  Point 6    │
//  2   ├──────────────────────────────────────────────────────────────────────────────┤
//  3   │ Bet                Wager  Count  Pays now    Next tier        Notes          │
//  .   │ ...                                                                          │
// 22   │                                                                              │
// 23   ├──────────────────────────────────────────────────────────────────────────────┤
// 24   │ [p] Payouts  Up/Down scroll  [. or esc] Back                                 │
// 25   └──────────────────────────────────────────────────────────────────────────────┘
//
void
DialogProgressiveBets::draw()
{
    touchwin(pWin_);
    werase(pWin_);
    drawBorders();

    const bool mine = page_ == Page::MyBets;
    mvwaddstr(pWin_, 1, 2, mine ? "Progressive Bets" : "Progressive Payouts");

    if (mine)
    {
        const unsigned point = Ctrl::CrapsReaders::readProgressivePoint();
        const std::string where = point == 0
            ? "Come out roll" : "Point " + std::to_string(point);
        mvwaddstr(pWin_, 1, WinCols - 2 - static_cast<int>(where.size()),
                  where.c_str());
    }

    const auto rows = mine ? myBetsRows() : payoutRows();
    numRows_ = rows.size();
    drawRows(rows);

    mvwaddstr(pWin_, WinRows - 2, 2,
              mine ? "[p] Payouts   Up/Down scroll   [. or esc] Back"
                   : "[m] My Bets   Up/Down scroll   [. or esc] Back");

    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

void
DialogProgressiveBets::drawBorders()
{
    box(pWin_, 0, 0);

    for (const int row : {2, WinRows - 3})
    {
        mvwhline(pWin_, row, 1, ACS_HLINE, WinCols - 2);
        mvwaddch(pWin_, row, 0, ACS_LTEE);
        mvwaddch(pWin_, row, WinCols - 1, ACS_RTEE);
    }
}

//----------------------------------------------------------------

void
DialogProgressiveBets::drawRows(const std::vector<Row>& rows)
{
    // Keep the top in range if the page got shorter
    const std::size_t most =
        rows.size() > static_cast<std::size_t>(ListRows)
            ? rows.size() - ListRows : 0;
    top_ = std::min(top_, most);

    for (int line = 0; line < ListRows; ++line)
    {
        const std::size_t i = top_ + static_cast<std::size_t>(line);
        if (i >= rows.size()) break;

        wattron(pWin_, rows[i].attr);
        mvwaddstr(pWin_, 3 + line, 2,
                  clip(rows[i].text, InnerCols).c_str());
        wattroff(pWin_, rows[i].attr);
    }

    // Say so when there is more above or below
    if (top_ > 0)
        mvwaddch(pWin_, 3, WinCols - 2, ACS_UARROW);
    if (top_ < most)
        mvwaddch(pWin_, 3 + ListRows - 1, WinCols - 2, ACS_DARROW);
}

//----------------------------------------------------------------

void
DialogProgressiveBets::scrollBy(int delta)
{
    const long most = numRows_ > static_cast<std::size_t>(ListRows)
        ? static_cast<long>(numRows_) - ListRows : 0;
    const long next = std::clamp(static_cast<long>(top_) + delta, 0L, most);
    top_ = static_cast<std::size_t>(next);
    draw();
    doupdate();         // These keys bypass the normal redraw
}

//----------------------------------------------------------------

bool
DialogProgressiveBets::handleKey(int ch)
{
    switch (ch)
    {
    case KEY_UP:    scrollBy(-1);        return true;
    case KEY_DOWN:  scrollBy(+1);        return true;
    case KEY_PPAGE: scrollBy(-ListRows); return true;
    case KEY_NPAGE: scrollBy(+ListRows); return true;
    case KEY_HOME:  scrollBy(-100000);   return true;
    case KEY_END:   scrollBy(+100000);   return true;
    case 'p':
        page_ = Page::Payouts; top_ = 0;
        draw(); doupdate();
        return true;
    case 'm':
        page_ = Page::MyBets;  top_ = 0;
        draw(); doupdate();
        return true;
    case 10 :  // enter key
    case 27 :  // escape key
    case '.': back(); return true;
    default : return false;
    }
}

//----------------------------------------------------------------

void
DialogProgressiveBets::back()
{
    SurfaceManager::instance().popSurface();
}

//----------------------------------------------------------------

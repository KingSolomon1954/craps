//----------------------------------------------------------------
//
// File: DialogProgressiveBets.cpp
//
//----------------------------------------------------------------

#include <cui/dialogs/DialogProgressiveBets.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/core/CuiUtils.h>
#include <cui/CuiMain.h>
#include <cui/managers/ColorManager.h>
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
    fromMyBets_ = false;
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
// The whole page. Both pages share the frame and the footer.
//
void
DialogProgressiveBets::draw()
{
    touchwin(pWin_);
    werase(pWin_);
    drawBorders();
    if (page_ == Page::MyBets) drawMyBets();
    else                       drawPayouts();
    drawFooter();
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

namespace {

using Craps::ProgressiveKind;
using Reader = Ctrl::CrapsReaders;

/// What a bet's amount looks like in a box: $-- when there is no bet
std::string
amountText(const Reader::ProgressiveBetInfo* bet)
{
    if (bet == nullptr) return "$--";
    if (bet->wager > 99) return "99+";      // The field is two digits
    return "$" + std::to_string(bet->wager);
}

const Reader::ProgressiveBetInfo*
findBet(const std::vector<Reader::ProgressiveBetInfo>& bets,
        ProgressiveKind kind, unsigned number)
{
    for (const auto& b : bets)
        if (b.kind == kind && b.number == number) return &b;
    return nullptr;
}

bool
isPayingCount(const Craps::ProgressiveLadder& ladder, unsigned count)
{
    for (const auto& t : ladder.tiers())
        if (t.count == count) return true;
    return false;
}

std::string
padTo(std::string s, std::size_t width)
{
    if (s.size() > width) s.resize(width);
    return s + std::string(width - s.size(), ' ');
}

/// One box of a row of boxes
struct BoxCell
{
    int         width = 0;      ///< Inside, in columns
    std::string text;
    attr_t      attr  = 0;
    std::vector<int> ticks;  ///< Marks on the top and bottom only: counts that pay nothing
};

int
boxWidth(const std::vector<BoxCell>& cells)
{
    int w = 1;
    for (const auto& c : cells) w += c.width + 1;
    return w;
}

attr_t
winnerAttr()
{
    return COLOR_PAIR(Cui::ColorManager::instance().pair(
        Cui::Color::PassLineWinner)) | A_BOLD;
}

/// Three rows of boxes, side by side, sharing their borders
void
drawBoxes(WINDOW* w, int y, int x, const std::vector<BoxCell>& cells,
          attr_t border)
{
    auto edge = [&](int row, chtype left, chtype tee, chtype right)
    {
        wattron(w, border);
        wmove(w, row, x);
        waddch(w, left);
        for (std::size_t i = 0; i < cells.size(); ++i)
        {
            for (int k = 0; k < cells[i].width; ++k)
            {
                const bool tick = std::find(cells[i].ticks.begin(),
                    cells[i].ticks.end(), k) != cells[i].ticks.end();
                waddch(w, tick ? tee : ACS_HLINE);
            }
            waddch(w, i + 1 < cells.size() ? tee : right);
        }
        wattroff(w, border);
    };

    edge(y, ACS_ULCORNER, ACS_TTEE, ACS_URCORNER);

    wmove(w, y + 1, x);
    wattron(w, border);
    waddch(w, ACS_VLINE);
    wattroff(w, border);
    for (const auto& c : cells)
    {
        wattron(w, c.attr);
        waddstr(w, padTo(c.text, static_cast<std::size_t>(c.width)).c_str());
        wattroff(w, c.attr);
        wattron(w, border);
        waddch(w, ACS_VLINE);
        wattroff(w, border);
    }

    edge(y + 2, ACS_LLCORNER, ACS_BTEE, ACS_LRCORNER);
}

/// The boxes of one Run or Ratchet: the amount, then a box for each count
/// that pays. The counts below the lowest tier pay nothing but have to be
/// got through, so they are part of the amount box, with no border between.
std::vector<BoxCell>
runCells(const Craps::ProgressiveLadder& ladder,
         const Reader::ProgressiveBetInfo* bet)
{
    std::vector<BoxCell> cells;
    if (ladder.empty()) return cells;

    const unsigned first = ladder.tiers().front().count;
    const unsigned lead  = first - 1;
    const unsigned cap   = ladder.cap();
    const unsigned count = bet != nullptr ? bet->count : 0;
    const std::vector<unsigned> none;
    const auto& hits = bet != nullptr ? bet->hits : none;

    auto hitText = [&](unsigned c, bool tail)
    {
        if (c > hits.size()) return std::string(tail ? 4u : 3u, ' ');
        std::string t = fmt::format("{:^3}", hits[c - 1]);
        return tail ? t + " " : t;
    };

    // The counts below the lowest tier pay nothing but have to be got
    // through. They are open boxes: marks on the top and bottom, no sides,
    // inside the amount box.
    BoxCell amount;
    amount.width = static_cast<int>(5 + 4 * lead);
    amount.text  = fmt::format(" {:<3} ", amountText(bet));
    for (unsigned c = 1; c <= lead; ++c)
    {
        amount.ticks.push_back(static_cast<int>(1 + 4 * c));
        amount.text += " " + hitText(c, false);
    }
    amount.attr  = bet != nullptr ? A_BOLD : 0;
    cells.push_back(std::move(amount));

    for (unsigned c = first; c <= cap; ++c)
    {
        BoxCell cell;
        cell.width = 3;
        cell.text  = hitText(c, false);
        if (bet != nullptr && count >= c)
            cell.attr = isPayingCount(ladder, c) ? winnerAttr() : A_BOLD;
        cells.push_back(std::move(cell));
    }
    return cells;
}

/// A name above its boxes, then the boxes. The boxes start at x, or end at
/// it if fromRight.
void
drawRun(WINDOW* w, int y, int x, bool fromRight, ProgressiveKind kind,
        const Craps::ProgressiveRules& rules,
        const std::vector<Reader::ProgressiveBetInfo>& bets)
{
    const auto* bet = findBet(bets, kind, 0);
    const auto cells = runCells(rules.ladderFor(kind, 0), bet);
    const std::string label = Craps::ProgressiveMessages::label(kind, 0);

    if (cells.empty())
    {
        wattron(w, A_DIM);
        mvwaddstr(w, y, x, (label + " is not offered").c_str());
        wattroff(w, A_DIM);
        return;
    }

    const int left = fromRight ? x - boxWidth(cells) + 1 : x;
    const attr_t labelAttr = bet == nullptr ? 0
                           : bet->removable ? A_BOLD : A_BOLD | A_UNDERLINE;
    wattron(w, labelAttr);
    mvwaddstr(w, y, left, label.c_str());
    wattroff(w, labelAttr);
    drawBoxes(w, y + 1, left, cells, bet != nullptr ? A_BOLD : A_DIM);

    // How far to go, for a bet that is in play
    if (bet != nullptr)
    {
        const auto& ladder = rules.ladderFor(kind, 0);
        if (const auto next = ladder.nextTier(bet->count))
        {
            const unsigned togo = next->count - bet->count;
            const bool paying = bet->count >= ladder.minCount();
            const std::string note = paying
                ? fmt::format("(win, +{} next)", togo)
                : fmt::format("({} more to go)", togo);
            // Right column: the note ends at the right edge of the boxes
            const int nx = fromRight
                ? left + boxWidth(cells) - static_cast<int>(note.size())
                : left + static_cast<int>(label.size()) + 2;
            mvwaddstr(w, y, nx, note.c_str());
        }
    }
}

void
drawPip(WINDOW* w, int y, int x, attr_t attr)
{
    wattron(w, attr);
    if (Cui::CuiMain::instance().useUnicodePips())
        mvwaddwstr(w, y, x, L"\u25CF");
    else
        mvwaddch(w, y, x, '*');
    wattroff(w, attr);
}

/// The widest ladder of a kind over its numbers
unsigned
tableCap(const Craps::ProgressiveRules& rules, ProgressiveKind kind,
         const std::vector<unsigned>& numbers)
{
    unsigned cap = 0;
    for (unsigned n : numbers)
        cap = std::max(cap, rules.ladderFor(kind, n).cap());
    return cap;
}

/// The table for the bets that take a number: a row for each number and a
/// column for each count. Starts at row y, column x. Returns the width.
///
/// Num  Place Run         DontPlace Run
///        1 2 3 4         1 2 3 4 5 6 7 8 9
///  4   $--  - - - -      $--  - - - - - - - - -
///
int
drawNumberTable(WINDOW* w, int y, int x,
                const std::vector<ProgressiveKind>& kinds,
                const std::vector<unsigned>& numbers,
                const Craps::ProgressiveRules& rules,
                const std::vector<Reader::ProgressiveBetInfo>& bets)
{
    std::vector<int> widths = {3};
    std::vector<unsigned> caps;
    for (auto k : kinds)
    {
        caps.push_back(tableCap(rules, k, numbers));
        widths.push_back(std::max<int>(
            static_cast<int>(2 * caps.back() + 6),
            static_cast<int>(
                Craps::EnumProgressiveKind::displayName(k).size() + 2)));
    }

    auto rule = [&](int row, chtype left, chtype tee, chtype right)
    {
        wmove(w, row, x);
        waddch(w, left);
        for (std::size_t i = 0; i < widths.size(); ++i)
        {
            for (int k = 0; k < widths[i]; ++k) waddch(w, ACS_HLINE);
            waddch(w, i + 1 < widths.size() ? tee : right);
        }
    };
    auto column = [&](std::size_t i)
    {
        int col = x + 1;
        for (std::size_t k = 0; k < i; ++k) col += widths[k] + 1;
        return col;
    };
    auto verticals = [&](int row)
    {
        wmove(w, row, x);
        waddch(w, ACS_VLINE);
        for (int wd : widths)
        {
            wmove(w, row, getcurx(w) + wd);
            waddch(w, ACS_VLINE);
        }
    };

    const int rows = static_cast<int>(numbers.size());
    rule(y, ACS_ULCORNER, ACS_TTEE, ACS_URCORNER);
    for (int r = y + 1; r <= y + 3 + rows; ++r) if (r != y + 3) verticals(r);
    rule(y + 3, ACS_LTEE, ACS_PLUS, ACS_RTEE);
    rule(y + 4 + rows, ACS_LLCORNER, ACS_BTEE, ACS_LRCORNER);

    mvwaddstr(w, y + 1, column(0), "Num");
    for (std::size_t i = 0; i < kinds.size(); ++i)
    {
        const int col = column(i + 1);
        wattron(w, A_BOLD);
        mvwaddstr(w, y + 1, col + 1,
                  Craps::EnumProgressiveKind::displayName(kinds[i]).c_str());
        wattroff(w, A_BOLD);
        for (unsigned c = 1; c <= caps[i]; ++c)
        {
            // The counts that pay nothing are dim
            const bool pays = isPayingCount(rules.ladderFor(kinds[i], numbers[0]), c);
            wattron(w, pays ? A_BOLD : A_DIM);
            mvwaddstr(w, y + 2, col + 6 + 2 * static_cast<int>(c - 1),
                      std::to_string(c).c_str());
            wattroff(w, pays ? A_BOLD : A_DIM);
        }
    }

    for (int r = 0; r < rows; ++r)
    {
        const int row = y + 4 + r;
        mvwaddstr(w, row, column(0), fmt::format("{:>2}", numbers[r]).c_str());
        for (std::size_t i = 0; i < kinds.size(); ++i)
        {
            const int col = column(i + 1);
            const auto ladder = rules.ladderFor(kinds[i], numbers[r]);
            if (ladder.empty())
            {
                wattron(w, A_DIM);
                mvwaddstr(w, row, col + 1, "not offered");
                wattroff(w, A_DIM);
                continue;
            }
            const auto* bet = findBet(bets, kinds[i], numbers[r]);
            wattron(w, bet != nullptr ? A_BOLD : 0);
            mvwaddstr(w, row, col + 1, amountText(bet).c_str());
            wattroff(w, bet != nullptr ? A_BOLD : 0);
            for (unsigned c = 1; c <= ladder.cap(); ++c)
            {
                const int cx = col + 6 + 2 * static_cast<int>(c - 1);
                const bool hit  = bet != nullptr && bet->count >= c;
                const bool pays = isPayingCount(ladder, c);
                if (hit)
                    drawPip(w, row, cx, pays ? winnerAttr()
                                             : A_DIM);
                else
                    mvwaddch(w, row, cx, '-');
            }
        }
    }

    int total = 1;
    for (int wd : widths) total += wd + 1;
    return total;
}

} // namespace

//----------------------------------------------------------------
//
// Every progressive bet, the player's or not, with the player's bets filled
// in. The rows are:
//
//  1   PassLine Run          Progressive Bets          Point Ratchet
//  2   boxes (3 rows)                                  boxes
//  5   DontPass Run                                    Edge Ratchet
//  9   Craps Run                                       Rainbow Ratchet
// 13   Natural Run
// 17   Field Run                                       DontField Run
// 21
// 22   Place Run and DontPlace Run, Hardway Run and Easyway Run, by number
//
void
DialogProgressiveBets::drawMyBets()
{
    using Craps::ProgressiveKind;
    const auto rules = Ctrl::CrapsReaders::readTableRules().progressive;

    Gen::ErrorPass ep;
    std::vector<Reader::ProgressiveBetInfo> bets;
    (void) Reader::readProgressiveBets(Reader::getUserPlayerId(), bets, ep);

    constexpr int left  = 2;
    constexpr int right = WinCols - 3;

    // The title shares the first row with the first two names
    const std::string title = "Progressive Bets";
    wattron(pWin_, A_BOLD);
    mvwaddstr(pWin_, 1, (WinCols - static_cast<int>(title.size())) / 2,
              title.c_str());
    wattroff(pWin_, A_BOLD);

    struct Pair { ProgressiveKind l; ProgressiveKind r; };
    const Pair pairs[] = {
        {ProgressiveKind::PassLineRun, ProgressiveKind::PointRatchet},
        {ProgressiveKind::DontPassRun, ProgressiveKind::EdgeRatchet},
        {ProgressiveKind::CrapsRun,    ProgressiveKind::RainbowRatchet},
        {ProgressiveKind::NaturalRun,  ProgressiveKind::Invalid},
        {ProgressiveKind::FieldRun,    ProgressiveKind::DontFieldRun},
    };
    int y = 1;
    for (const auto& p : pairs)
    {
        drawRun(pWin_, y, left, false, p.l, rules, bets);
        if (p.r != ProgressiveKind::Invalid)
            drawRun(pWin_, y, right, true, p.r, rules, bets);
        y += 4;
    }

    const std::vector<unsigned> placeNumbers  = {4, 5, 6, 8, 9, 10};
    const std::vector<unsigned> hardNumbers   = {4, 6, 8, 10};
    y += 1;
    const int w1 = drawNumberTable(pWin_, y, left,
        {ProgressiveKind::PlaceRun, ProgressiveKind::DontPlaceRun},
        placeNumbers, rules, bets);
    drawNumberTable(pWin_, y, left + w1 + 2,
        {ProgressiveKind::HardwayRun, ProgressiveKind::EasywayRun},
        hardNumbers, rules, bets);
}

//----------------------------------------------------------------

void
DialogProgressiveBets::drawPayouts()
{
    mvwaddstr(pWin_, 1, 2, "Progressive Payouts");
    mvwhline(pWin_, 2, 1, ACS_HLINE, WinCols - 2);
    mvwaddch(pWin_, 2, 0, ACS_LTEE);
    mvwaddch(pWin_, 2, WinCols - 1, ACS_RTEE);

    const auto rows = payoutRows();
    numRows_ = rows.size();
    drawRows(rows);
}

//----------------------------------------------------------------

void
DialogProgressiveBets::drawFooter()
{
    const bool mine = page_ == Page::MyBets;
    mvwaddstr(pWin_, WinRows - 2, 2,
              mine ? "[p] Payouts   [. or esc] Back"
                   : "[m] My Bets   Up/Down scroll   [. or esc] Back");

    // Where the table is, since some bets can come down only on a come-out
    const unsigned point = Ctrl::CrapsReaders::readProgressivePoint();
    const std::string where = point == 0
        ? "Come out roll" : "Point " + std::to_string(point);
    mvwaddstr(pWin_, WinRows - 2, WinCols - 2 - static_cast<int>(where.size()),
              where.c_str());
}

//----------------------------------------------------------------

void
DialogProgressiveBets::drawBorders()
{
    box(pWin_, 0, 0);

    for (const int row : {WinRows - 3})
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
        if (page_ == Page::Payouts) return true;
        fromMyBets_ = true;
        page_ = Page::Payouts; top_ = 0;
        draw(); doupdate();
        return true;
    case 'm':
        fromMyBets_ = false;
        page_ = Page::MyBets;  top_ = 0;
        draw(); doupdate();
        return true;
    case 10 :  // enter key
    case 27 :  // escape key
    case '.':
        if (page_ == Page::Payouts && fromMyBets_)
        {
            // Back to the status window, not out of the dialog
            fromMyBets_ = false;
            page_ = Page::MyBets; top_ = 0;
            draw(); doupdate();
            return true;
        }
        back(); return true;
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

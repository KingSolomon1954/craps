//----------------------------------------------------------------
//
// File: WindowMessageArea.cpp
//
//----------------------------------------------------------------

#include <cui/panels/WindowMessageArea.h>
#include <cui/managers/ColorManager.h>
#include <cui/core/CuiUtils.h>
#include <gen/Logger.h>

using namespace Cui;
using Ctrl::MessageCategory;
using Ctrl::MessageStyle;

//----------------------------------------------------------------

WindowMessageArea::WindowMessageArea()
    : PanelBase("WindowMessageArea")
{
    newWindow(Layout::height,           // In base class
              Layout::width,
              Layout::topRow,
              Layout::leftCol);

    MessageLog::instance().setViewport(Layout::textWidth, Layout::height);
}

//----------------------------------------------------------------

WindowMessageArea&
WindowMessageArea::instance()
{
    static WindowMessageArea wma;
    return wma;
}

//----------------------------------------------------------------

void
WindowMessageArea::post(const Ctrl::GameMessage& msg)
{
    MessageLog::instance().post(msg);
}

//----------------------------------------------------------------

void
WindowMessageArea::clear()
{
    MessageLog::instance().clear();
}

//----------------------------------------------------------------

bool
WindowMessageArea::handleKey(int ch)
{
    auto& log = MessageLog::instance();
    switch (ch)
    {
    case KEY_UP:    log.scrollNewer();      return true;
    case KEY_DOWN:  log.scrollOlder();      return true;
    case KEY_PPAGE: log.pageNewer();        return true;
    case KEY_NPAGE: log.pageOlder();        return true;
    case KEY_HOME:  log.scrollToNewest();   return true;
    case KEY_END:   log.scrollToOldest();   return true;
    default:                                return false;
    }
}

//----------------------------------------------------------------

attr_t
WindowMessageArea::attrFor(MessageCategory cat,
                           const Ctrl::MessageSegment& seg) const
{
    auto& cm = ColorManager::instance();
    auto color = [&](Color c) { return COLOR_PAIR(cm.pair(c)); };

    switch (seg.style)
    {
    case MessageStyle::Bold:      return A_BOLD;
    case MessageStyle::Win:       return A_BOLD | color(Color::MessageWin);
    case MessageStyle::Lose:      return A_BOLD | color(Color::MessageLose);
    case MessageStyle::Info:      return color(Color::MessageInfo);
    case MessageStyle::Highlight: return A_BOLD | color(Color::MessageHighlight);
    case MessageStyle::Brand:     return A_BOLD | color(Color::MessageBrand);
    case MessageStyle::Player:
        if (seg.playerId)
        {
            if (auto pc = cm.getPlayerColor(*seg.playerId))
                return A_BOLD | COLOR_PAIR(cm.pair(*pc));
        }
        return A_BOLD;
    case MessageStyle::Plain:
        break;
    }

    // Plain text takes its look from the category
    switch (cat)
    {
    case MessageCategory::Feedback:  return color(Color::MessageInfo);
    case MessageCategory::Table:     return color(Color::MessageHighlight);
    case MessageCategory::Milestone: return A_BOLD | color(Color::MessageWin);
    case MessageCategory::Bet:
    case MessageCategory::Buddy:     break;
    }
    return A_NORMAL;
}

//----------------------------------------------------------------

void
WindowMessageArea::draw()
{
    werase(pWin_);

    const auto& log = MessageLog::instance();
    int row = 0;
    for (const auto& r : log.visibleRows())
    {
        int col = Layout::textCol;
        for (const auto& seg : r)
        {
            const attr_t a = attrFor(r.category, seg);
            wattron(pWin_, a);
            mvwaddstr(pWin_, row, col, seg.text.c_str());
            wattroff(pWin_, a);
            col += static_cast<int>(seg.text.size());
        }
        ++row;
    }

    const int arrowCol = Layout::width - 1;
    if (log.newerAbove())
        mvwaddch(pWin_, 0, arrowCol, ACS_UARROW);
    if (log.olderBelow())
        mvwaddch(pWin_, Layout::height - 1, arrowCol, ACS_DARROW);

    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------

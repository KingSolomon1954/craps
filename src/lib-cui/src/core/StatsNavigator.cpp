//----------------------------------------------------------------
//
// File: StatsNavigator.cpp
//
//----------------------------------------------------------------

#include <cui/core/StatsNavigator.h>
#include <cassert>

using namespace Cui;

//----------------------------------------------------------------

const std::vector<StatsPageInfo>&
StatsNavigator::pages(StatsKind kind)
{
    static const std::vector<StatsPageInfo> tablePages = {
        {"Overview",                 "Overview"},
        {"Dice",                     "Dice"},
        {"Streaks",                  "Streaks"},
        {"Repeaters",                "Repeaters"},
        {"Line Bets",                "Line Bets"},
        {"Proposition And Hardways", "Props/Hard"},
        {"Bets",                     "Bets"},
        {"Progressive",              "Prog"},
        {"Bank And Sessions",        "Bank"},
        {"Roll History",             "History"},
    };
    static const std::vector<StatsPageInfo> playerPages = {
        {"Overview",                 "Overview"},
        {"Line Bets",                "Line Bets"},
        {"Proposition And Hardways", "Props/Hard"},
        {"Bets",                     "Bets"},
        {"Progressive",              "Progressive"},
        {"Repeaters",                "Repeaters"},
        {"Bank And Sessions",        "Bank/Sessions"},
    };
    return (kind == StatsKind::Table) ? tablePages : playerPages;
}

//----------------------------------------------------------------

const char*
StatsNavigator::viewName(StatsView view)
{
    return (view == StatsView::Session) ? "Session" : "All-Time";
}

//----------------------------------------------------------------

const char*
StatsNavigator::kindName(StatsKind kind)
{
    return (kind == StatsKind::Table) ? "Table" : "Player";
}

//----------------------------------------------------------------

void
StatsNavigator::open(StatsKind kind, std::vector<StatsSubject> subjects,
                     std::size_t index)
{
    kind_     = kind;
    subjects_ = std::move(subjects);
    subject_  = (index < subjects_.size()) ? index : 0;
    page_     = 0;
}

//----------------------------------------------------------------

const StatsSubject&
StatsNavigator::subject() const
{
    assert(!subjects_.empty());
    return subjects_[subject_];
}

//----------------------------------------------------------------

std::size_t
StatsNavigator::numPages() const
{
    return pages(kind_).size();
}

//----------------------------------------------------------------

const StatsPageInfo&
StatsNavigator::page() const
{
    return pages(kind_)[page_];
}

//----------------------------------------------------------------

void
StatsNavigator::nextSubject()
{
    if (subjects_.empty()) return;
    subject_ = (subject_ + 1) % subjects_.size();
}

//----------------------------------------------------------------

void
StatsNavigator::prevSubject()
{
    if (subjects_.empty()) return;
    subject_ = (subject_ + subjects_.size() - 1) % subjects_.size();
}

//----------------------------------------------------------------

void
StatsNavigator::nextPage()
{
    page_ = (page_ + 1) % numPages();
}

//----------------------------------------------------------------

void
StatsNavigator::prevPage()
{
    page_ = (page_ + numPages() - 1) % numPages();
}

//----------------------------------------------------------------

void
StatsNavigator::toggleView()
{
    view_ = (view_ == StatsView::Session) ? StatsView::AllTime
                                          : StatsView::Session;
}

//----------------------------------------------------------------

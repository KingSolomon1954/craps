//----------------------------------------------------------------
//
// File: StatsNavigator.h
//
//----------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace Cui {

/// Which kind of thing the statistics describe.
enum class StatsKind { Table, Player };

/// Which statistics: those of the current session or the saved all-time.
enum class StatsView { Session, AllTime };

/// One table or player whose statistics can be viewed.
struct StatsSubject
{
    std::string id;           ///< TableId or PlayerId
    std::string name;
    bool        atTable = false;   ///< The player sits at the table now
    bool        isBuddy = false;
    bool        isUser  = false;
};

/// One screen of statistics.
struct StatsPageInfo
{
    std::string name;   ///< Title of the screen
    std::string tab;    ///< Short label for the tab line
};

/*-----------------------------------------------------------*//**
@class StatsNavigator
@brief Where the person is in the Statistics screens.

Keeps the kind (Table or Player), the list of subjects, which subject and
which screen are showing, and Session or All-Time. It has no display and
no ncurses, so it can be tested alone.

@li nextSubject() and prevSubject() change the subject and keep the screen,
    wrapping at either end.
@li nextPage() and prevPage() change the screen and keep the subject,
    wrapping at either end.
@li toggleView() switches Session and All-Time. The choice stays while
    moving between screens and subjects, and between openings.

The screens of each kind are listed in pages(). See "Statistics" in the
design document.
*/
class StatsNavigator
{
public:
    /// Begin looking at the statistics of a kind of thing.
    /// The screen goes back to the first. The view stays as it was.
    void open(StatsKind kind, std::vector<StatsSubject> subjects,
              std::size_t index);

    /// @name Modifiers
    /// @{
    void nextSubject();
    void prevSubject();
    void nextPage();
    void prevPage();
    void toggleView();
    /// @}

    /// @name Observers
    /// @{
    StatsKind            kind()          const { return kind_; }
    StatsView            view()          const { return view_; }
    bool                 hasSubject()    const { return !subjects_.empty(); }
    const StatsSubject&  subject()       const;
    std::size_t          subjectIndex()  const { return subject_; }
    std::size_t          numSubjects()   const { return subjects_.size(); }
    std::size_t          pageIndex()     const { return page_; }
    std::size_t          numPages()      const;
    const StatsPageInfo& page()          const;
    /// The screens of a kind, in order.
    static const std::vector<StatsPageInfo>& pages(StatsKind kind);
    /// "Session" or "All-Time"
    static const char*   viewName(StatsView view);
    /// "Table" or "Player"
    static const char*   kindName(StatsKind kind);
    /// @}

private:
    StatsKind                 kind_    = StatsKind::Table;
    StatsView                 view_    = StatsView::Session;
    std::vector<StatsSubject> subjects_;
    std::size_t               subject_ = 0;
    std::size_t               page_    = 0;
};

} // namespace Cui
//----------------------------------------------------------------

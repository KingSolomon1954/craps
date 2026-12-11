//----------------------------------------------------------------
//
// File: MessageLog.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameMessage.h>
#include <cstddef>
#include <deque>
#include <vector>

namespace Cui {

/// @brief One screen row of a message
///
/// Messages are styled runs that fit the viewport width.  Remembers its
/// message's category so plain text can be colored by it.
struct MessageRow : std::vector<Ctrl::MessageSegment>
{
    Ctrl::MessageCategory category = Ctrl::MessageCategory::Feedback;
};

/*-----------------------------------------------------------*//**

@class MessageLog

@brief The Message Area's memory: recent messages, newest first, with
       word wrapping and a scroll position

@li Holds at most Capacity messages; the oldest fall off. Not
    persistent: it starts empty each run.
@li Newest message is at the top. Scrolling moves toward older ones.
@li Wraps each message to the viewport width. Most messages fit on one
    row; longer ones continue on indented rows.
@li Scroll position is in rows. While scrolled back, a new message does
    not move what the player is reading.
@li No ncurses. WindowMessageArea draws what this class returns.
@li Used from the CUI thread only.
*/
class MessageLog
{
public:
    /// Most messages kept. Easy to change.
    static constexpr std::size_t Capacity = 200;

    /// Spaces that start each continuation row of a wrapped message.
    static constexpr int ContinuationIndent = 2;

    static MessageLog& instance();

    /// @name Modifiers
    /// @{

    /// Rows are @p width characters wide and @p height rows are visible.
    void setViewport(int width, int height);

    /// Add a message at the top. Messages with no text are ignored.
    void post(const Ctrl::GameMessage& msg);

    void clear();

    void scrollOlder(int rows = 1);
    void scrollNewer(int rows = 1);
    void pageOlder()  { scrollOlder(height_); }
    void pageNewer()  { scrollNewer(height_); }
    void scrollToOldest();
    void scrollToNewest();
    /// @}

    /// @name Observers
    /// @{

    /// The rows on screen now, top row first. May be fewer than height.
    std::vector<MessageRow> visibleRows() const;

    std::size_t size() const         { return messages_.size(); }
    bool        empty() const        { return messages_.empty(); }
    int         offset() const       { return offset_; }
    bool        newerAbove() const   { return offset_ > 0; }
    bool        olderBelow() const;
    int         totalRows() const;

    /// Wrap one message to @p width. Public so it can be tested alone.
    static std::vector<MessageRow> wrap(const Ctrl::GameMessage& msg, int width);
    /// @}

    // Static-only singleton, but tests make their own.
    MessageLog() = default;

private:
    int  maxOffset() const;
    void clamp();

    std::deque<Ctrl::GameMessage> messages_;   // newest first
    int width_  = 66;
    int height_ = 13;
    int offset_ = 0;                           // rows scrolled past the top
};

} // namespace Cui

//----------------------------------------------------------------

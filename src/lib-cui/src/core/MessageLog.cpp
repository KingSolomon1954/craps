//----------------------------------------------------------------
//
// File: MessageLog.cpp
//
//----------------------------------------------------------------

#include <cui/core/MessageLog.h>
#include <algorithm>

using namespace Cui;
using Ctrl::GameMessage;
using Ctrl::MessageSegment;

//----------------------------------------------------------------

namespace {

// Builds wrapped rows, merging neighbors that look the same.
class Wrapper
{
public:
    Wrapper(int width, Ctrl::MessageCategory cat)
        : width_(std::max(width, 4)), cat_(cat) { newRow(false); }

    void word(const MessageSegment& seg, const std::string& w)
    {
        std::size_t pos = 0;
        while (pos < w.size())
        {
            const int room = width_ - used_;
            const int left = static_cast<int>(w.size() - pos);

            if (left <= room)
            {
                append(seg, w.substr(pos));
                return;
            }
            // Doesn't fit. Start a fresh row if this one has content;
            // otherwise the word is longer than a row and is split.
            if (used_ > rowStart_)
            {
                newRow(true);
                continue;
            }
            append(seg, w.substr(pos, static_cast<std::size_t>(room)));
            pos += static_cast<std::size_t>(room);
            if (pos < w.size()) newRow(true);
        }
    }

    void spaces(const MessageSegment& seg, const std::string& s)
    {
        if (used_ == rowStart_) return;                 // never lead a row
        if (used_ + static_cast<int>(s.size()) >= width_) return; // wrap point
        append(seg, s);
    }

    std::vector<MessageRow> take()
    {
        for (auto& row : rows_)                         // trim trailing blanks
        {
            while (!row.empty())
            {
                auto& t = row.back().text;
                const auto end = t.find_last_not_of(' ');
                t.erase(end == std::string::npos ? 0 : end + 1);
                if (!t.empty()) break;
                row.pop_back();
            }
        }
        while (rows_.size() > 1 && rows_.back().empty()) rows_.pop_back();
        return std::move(rows_);
    }

private:
    void newRow(bool continuation)
    {
        rows_.emplace_back();
        rows_.back().category = cat_;
        used_ = rowStart_ = 0;
        if (continuation)
        {
            rows_.back().push_back({std::string(MessageLog::ContinuationIndent, ' '), Ctrl::MessageStyle::Plain, std::nullopt});
            used_ = rowStart_ = MessageLog::ContinuationIndent;
        }
    }

    void append(const MessageSegment& seg, const std::string& text)
    {
        auto& row = rows_.back();
        if (!row.empty() && row.back().style == seg.style &&
            row.back().playerId == seg.playerId)
        {
            row.back().text += text;
        }
        else
        {
            row.push_back({text, seg.style, seg.playerId});
        }
        used_ += static_cast<int>(text.size());
    }

    int width_;
    Ctrl::MessageCategory cat_;
    int used_     = 0;
    int rowStart_ = 0;
    std::vector<MessageRow> rows_;
};

} // namespace

//----------------------------------------------------------------

MessageLog&
MessageLog::instance()
{
    static MessageLog log;
    return log;
}

//----------------------------------------------------------------

std::vector<MessageRow>
MessageLog::wrap(const GameMessage& msg, int width)
{
    Wrapper w(width, msg.category);
    for (const auto& seg : msg.segments)
    {
        const std::string& t = seg.text;
        std::size_t i = 0;
        while (i < t.size())
        {
            const bool space = (t[i] == ' ');
            std::size_t j = i;
            while (j < t.size() && (t[j] == ' ') == space) ++j;
            const std::string run = t.substr(i, j - i);
            if (space) w.spaces(seg, run); else w.word(seg, run);
            i = j;
        }
    }
    return w.take();
}

//----------------------------------------------------------------

void
MessageLog::setViewport(int width, int height)
{
    width_  = std::max(width, 4);
    height_ = std::max(height, 1);
    clamp();
}

//----------------------------------------------------------------

void
MessageLog::post(const GameMessage& msg)
{
    if (msg.text().find_first_not_of(' ') == std::string::npos) return;

    // Keep the player's place when they have scrolled back
    if (offset_ > 0)
    {
        offset_ += static_cast<int>(wrap(msg, width_).size());
    }
    messages_.push_back(msg);
    if (messages_.size() > Capacity) messages_.pop_front();
    clamp();
}

//----------------------------------------------------------------

void
MessageLog::clear()
{
    messages_.clear();
    offset_ = 0;
}

//----------------------------------------------------------------

void MessageLog::scrollOlder(int rows) { offset_ += std::max(rows, 0); clamp(); }
void MessageLog::scrollNewer(int rows) { offset_ -= std::max(rows, 0); clamp(); }
void MessageLog::scrollToOldest()      { offset_ = maxOffset(); }
void MessageLog::scrollToNewest()      { offset_ = 0; }

//----------------------------------------------------------------

int
MessageLog::totalRows() const
{
    int n = 0;
    for (const auto& m : messages_) n += static_cast<int>(wrap(m, width_).size());
    return n;
}

//----------------------------------------------------------------

int
MessageLog::maxOffset() const
{
    return std::max(0, totalRows() - height_);
}

//----------------------------------------------------------------

bool
MessageLog::olderAbove() const
{
    return offset_ < maxOffset();
}

//----------------------------------------------------------------

void
MessageLog::clamp()
{
    offset_ = std::clamp(offset_, 0, maxOffset());
}

//----------------------------------------------------------------

std::vector<MessageRow>
MessageLog::visibleRows() const
{
    // Walk from the newest row backward, then flip to top-first order.
    std::vector<MessageRow> out;
    int skip = offset_;
    for (auto m = messages_.rbegin(); m != messages_.rend(); ++m)
    {
        auto rows = wrap(*m, width_);
        for (auto r = rows.rbegin(); r != rows.rend(); ++r)
        {
            if (skip > 0) { --skip; continue; }
            out.push_back(std::move(*r));
            if (static_cast<int>(out.size()) == height_)
            {
                std::reverse(out.begin(), out.end());
                return out;
            }
        }
    }
    std::reverse(out.begin(), out.end());
    return out;
}

//----------------------------------------------------------------

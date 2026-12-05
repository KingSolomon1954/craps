//----------------------------------------------------------------
//
// File: GameMessage.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/CrapsTypes.h>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Ctrl {

/// What a message is about. A View may use it to pick colors, icons
/// or a filter. It carries no severity: the message area is not for
/// errors or logging.
enum class MessageCategory
{
    Bet,            ///< Who made, removed or won a bet, and how much
    Feedback,       ///< Acknowledges something the player did
    Buddy,          ///< What a buddy did or is doing
    Table,          ///< Table state: come out, point, seven-out, joins
    Milestone       ///< Records and thresholds crossed
};

/// How a piece of text should stand out. A View maps these to its own
/// colors and fonts.
enum class MessageStyle
{
    Plain,          ///< The category's normal look
    Bold,           ///< Emphasis, no color change
    Player,         ///< A player name, in that player's color
    Win,            ///< Good news: winnings, a pass, a record
    Lose,           ///< Bad news: losses, seven-out
    Info,           ///< Neutral highlight, such as a bet name
    Highlight,      ///< Draws the eye, such as a point number
    Brand           ///< The product name, in royal blue
};

/// One run of text with one style.
struct MessageSegment
{
    std::string                   text;
    MessageStyle                  style = MessageStyle::Plain;
    std::optional<Craps::PlayerId> playerId;   ///< For MessageStyle::Player
};

/*-----------------------------------------------------------*//**

@class GameMessage

@brief One entry for the Message Area, built from styled segments

@li Plain data with no knowledge of any View. The Controller sends it
    inside UslGameMessage, and the CUI builds the same thing locally.
@li Typically one short line. A View wraps longer entries.
@li Build with the chainable helpers:
    @code
    GameMessage(MessageCategory::Bet)
        .player(id, "Alice").plain(" bets ").win("$25")
        .plain(" on ").info("Pass Line");
    @endcode
*/
struct GameMessage
{
    MessageCategory            category = MessageCategory::Feedback;
    std::vector<MessageSegment> segments;

    GameMessage() = default;
    explicit GameMessage(MessageCategory c) : category(c) {}

    GameMessage& add(std::string t, MessageStyle s)
    {
        segments.push_back({std::move(t), s, std::nullopt});
        return *this;
    }
    GameMessage& plain    (std::string t) { return add(std::move(t), MessageStyle::Plain); }
    GameMessage& bold     (std::string t) { return add(std::move(t), MessageStyle::Bold); }
    GameMessage& win      (std::string t) { return add(std::move(t), MessageStyle::Win); }
    GameMessage& lose     (std::string t) { return add(std::move(t), MessageStyle::Lose); }
    GameMessage& info     (std::string t) { return add(std::move(t), MessageStyle::Info); }
    GameMessage& highlight(std::string t) { return add(std::move(t), MessageStyle::Highlight); }
    GameMessage& brand    (std::string t) { return add(std::move(t), MessageStyle::Brand); }

    GameMessage& player(const Craps::PlayerId& id, std::string name)
    {
        segments.push_back({std::move(name), MessageStyle::Player, id});
        return *this;
    }

    /// All the text with styles removed. For logs and tests.
    std::string text() const
    {
        std::string s;
        for (const auto& seg : segments) s += seg.text;
        return s;
    }
};

} // namespace Ctrl

//----------------------------------------------------------------

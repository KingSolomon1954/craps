//----------------------------------------------------------------
//
// File: ShownStats.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownDice.h>
#include <gui/model/ShownRepeats.h>
#include <controller/core/MoneyRecorder.h>
#include <craps/EnumBetName.h>
#include <craps/SessionHistory.h>
#include <gen/MoneyUtils.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class BetStats; struct TableRules; }  // fwd

namespace Gui {

/// What the statistics window can show. Dice, Hands and Streaks are only for a table.
enum class StatsPage { Money, Bets, Numbers, Dice, Hands, Streaks, Repeats, Sessions };

/// Whose statistics to show
struct StatsSubject
{
    enum class Kind { Player, Table };

    Kind        kind = Kind::Table;
    std::string id{};             ///< Empty for the table in play

    bool operator==(const StatsSubject&) const = default;
};

/// What a menu asks for
struct StatsRequest
{
    StatsSubject             subject;
    std::optional<StatsPage> page{};  ///< Or stay where it is

    bool operator==(const StatsRequest&) const = default;
};

/// What became of the bets of one kind, or of one kind on one number
struct BetResult
{
    BetName    name   = BetName::Invalid;   ///< Invalid for all progressive bets
    unsigned   number = 0;        ///< 0 for all, or for the come out roll
    unsigned   won    = 0;
    unsigned   lost   = 0;
    Gen::Money bet    = 0;        ///< On those, with the odds
    Gen::Money odds   = 0;        ///< Their part of it
    int        net     = 0;
    int        oddsNet = 0;       ///< The part of net from the odds
    std::optional<double> expectedWon{};  ///< How many, for fair dice
    std::optional<double> expectedNet{};  ///< In dollars, for the same bets

    unsigned decided() const { return won + lost; }
};

struct BetResults
{
    std::vector<BetResult> bets;      ///< Each kind that was decided, the best first
    std::vector<BetResult> numbers;   ///< The same of bets with a number, for each number
};

/// How the money went, after every roll of the session or after every session
struct MoneyStory
{
    struct Moment
    {
        unsigned    roll     = 0;
        unsigned    total    = 0;       ///< Of the dice
        unsigned    point    = 0;       ///< Before the roll, 0 on a come out roll
        bool        sevenOut = false;
        std::string day{};              ///< Of a session
    };
    struct Line
    {
        std::string id{};               ///< Of the player, empty for the house
        bool        subject = false;    ///< Whose statistics they are
        std::vector<std::optional<int>> net{};  ///< After each moment, when there
    };

    bool                byRoll = true;
    std::vector<Moment> moments{};      ///< Oldest first
    std::vector<Line>   lines{};
    int                 before = 0;     ///< The net before the first moment

    std::optional<Gen::Money> start{};  ///< The balance, when it was kept
    Gen::Money          added = 0;      ///< To the balance, when it ran out
    Gen::Money          now   = 0;      ///< The balance and the bets on the table
    int                 net   = 0;      ///< Without the bets on the table
};

/// The sessions that were played, with the one that goes on now. Those without a bet are
/// left out.
struct SessionStory
{
    struct Session
    {
        std::string day{};
        std::string time{};
        int         net     = 0;
        unsigned    bets    = 0;
        long long   seconds = 0;     ///< It took
        bool        now     = false;
    };
    std::vector<Session> sessions{}; ///< The last ones, oldest first

    // Of all there ever were
    unsigned               count = 0;
    std::string            first{};  ///< Its day
    std::optional<Session> best{};   ///< Only the day and the net, as of the worst
    std::optional<Session> worst{};
    long long              longest = 0;  ///< In seconds
};

/// What the statistics window shows of one player or table
struct ShownStats
{
    StatsSubject subject;
    std::string  error;               ///< Why there is nothing, or empty
    bool         played = true;       ///< In this session, or there is only all time
    BetResults   session;
    BetResults   allTime;             ///< This session too
    MoneyStory   sessionMoney{};
    MoneyStory   allTimeMoney{};
    std::optional<ShownDice> sessionDice{};   ///< Only of a table
    std::optional<ShownDice> allTimeDice{};
    std::vector<ShownRepeats> sessionRepeats{};   ///< One for each way to count
    std::vector<ShownRepeats> allTimeRepeats{};
    SessionStory sessions{};
};

/// The kinds of bets that have a number, in the order of BetResults::numbers
constexpr std::array<BetName, 8> numberBets
{
    BetName::PassLine, BetName::Come, BetName::DontPass, BetName::DontCome,
    BetName::Place, BetName::Buy, BetName::Lay, BetName::Hardway
};

/// Works them out. Without rules nothing is said about the money to expect.
/// For the house, what the players won is lost.
BetResults betResults(const Craps::BetStats& stats, const Craps::TableRules* rules,
                      bool house);

/// The moments and lines of a session. The line of the subject comes first. The line of
/// the house is only for the house.
MoneyStory storyOf(const Ctrl::MoneyTrail& trail, const StatsSubject& subject);

/// The same for all time, without the sessions that had no bets. net is that of everything, and session is the part of it
/// from this session, if there is one.
MoneyStory storyOf(const Craps::SessionHistory::Sessions& sessions, int net,
                   std::optional<int> session);

/// The sessions in the history and the one of now, if there is one
SessionStory sessionsOf(const Craps::SessionHistory& history,
                        const std::optional<SessionStory::Session>& now);

} // namespace Gui

//----------------------------------------------------------------

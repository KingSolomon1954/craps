//----------------------------------------------------------------
//
// File: ShownStats.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownDice.h>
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

/// What the statistics window can show. Those from Dice on are only for a table.
enum class StatsPage { Money, Bets, Numbers, Dice, Hands, Streaks };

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

/// The same for all time. net is that of everything, and session is the part of it
/// from this session, if there is one.
MoneyStory storyOf(const Craps::SessionHistory::Sessions& sessions, int net,
                   std::optional<int> session);

} // namespace Gui

//----------------------------------------------------------------

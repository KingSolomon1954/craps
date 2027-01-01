//----------------------------------------------------------------
//
// File: ShownStats.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/EnumBetName.h>
#include <gen/MoneyUtils.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class BetStats; struct TableRules; }  // fwd

namespace Gui {

/// Whose statistics to show
struct StatsSubject
{
    enum class Kind { Player, Table };

    Kind        kind = Kind::Table;
    std::string id{};             ///< Empty for the table in play

    bool operator==(const StatsSubject&) const = default;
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

/// What the statistics window shows of one player or table
struct ShownStats
{
    StatsSubject subject;
    std::string  error;               ///< Why there is nothing, or empty
    bool         played = true;       ///< In this session, or there is only all time
    BetResults   session;
    BetResults   allTime;             ///< This session too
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

} // namespace Gui

//----------------------------------------------------------------

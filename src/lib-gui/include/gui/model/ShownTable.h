//----------------------------------------------------------------
//
// File: ShownTable.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/BuddyFollow.h>
#include <controller/configuration/RollHistoryFormat.h>
#include <controller/core/BetFlags.h>
#include <craps/EnumBetName.h>
#include <craps/ProgressiveKind.h>
#include <gen/MoneyUtils.h>
#include <gui/model/ShownStats.h>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Craps { class CrapsTable; }  // fwd

namespace Gui {

/// One bet on the felt. Progressive bets are not among them.
struct ShownBet
{
    BetName    name   = BetName::Invalid;
    unsigned   number = 0;        ///< The number it is on, 0 if on none
    Gen::Money amount = 0;        ///< Without the odds
    Gen::Money odds   = 0;
    bool       off    = false;    ///< Not on the next roll. For a bet with odds, the odds.
    std::string flags;            ///< How the player set that, if not left to the table
};

/// One progressive bet
struct ShownProgressive
{
    Craps::ProgressiveKind kind = Craps::ProgressiveKind::Invalid;
    unsigned   number = 0;        ///< 0 for the kinds that take none
    Gen::Money wager  = 0;
    unsigned   count  = 0;        ///< How far it has come
    std::vector<unsigned> hits;   ///< The numbers that counted, in order
    unsigned   paysNow   = 0;     ///< Hundredths to 1 if it ended now, 0 for a loss
    Gen::Money winsNow   = 0;     ///< The same in dollars
    unsigned   nextCount = 0;     ///< The next that pays more, 0 if none
    unsigned   nextPays  = 0;
    unsigned   bonus     = 0;     ///< Hundredths to 1, while it can still be won
};

/// What a progressive bet pays at this table
struct ShownLadder
{
    struct Tier
    {
        unsigned count = 0;
        unsigned pays  = 0;       ///< Hundredths to 1
    };
    Craps::ProgressiveKind kind = Craps::ProgressiveKind::Invalid;
    unsigned          number = 0; ///< 0 for the kinds that take none
    std::vector<Tier> tiers;      ///< Lowest first
    unsigned          bonus  = 0; ///< The royal bonus, 0 if it has none
    bool              offComeOut = false;  ///< Come out rolls do nothing to it
    bool              standard   = false;  ///< Pays what it does at most tables
};

struct ShownPlayer
{
    std::string name;
    std::string id;
    Gen::Money  balance = 0;
    int         net     = 0;      ///< Since the session started
    unsigned    numBets = 0;      ///< On the table, progressive bets too
    Gen::Money  onTable = 0;
    unsigned    numProgressive = 0;  ///< Those of numBets that are progressive
    Gen::Money  progressive    = 0;  ///< Their part of onTable
    unsigned    won     = 0;      ///< Bets, this session
    unsigned    lost    = 0;
    Gen::Money  lastWon  = 0;     ///< On the last roll
    Gen::Money  lastLost = 0;
    bool        isUser    = false;
    bool        isShooter = false;
    std::vector<ShownBet> bets;
    std::vector<ShownProgressive> progressives;
};

struct ShownRoll
{
    enum class What { Plain, Point, Winner, SevenOut };

    unsigned die1 = 0;
    unsigned die2 = 0;
    What     what = What::Plain;
};

/// Seen from the house's side: it wins what the players lose.
struct ShownHouse
{
    int        net     = 0;       ///< Since the session started
    unsigned   numBets = 0;       ///< On the table now
    Gen::Money onTable = 0;
    Gen::Money lastIn  = 0;       ///< Won on the last roll
    Gen::Money lastOut = 0;       ///< Paid on the last roll
    unsigned   won     = 0;       ///< Bets, this session
    unsigned   lost    = 0;
};

/// What a bet pays. Nothing when to is 0.
struct ShownPays
{
    unsigned pays = 0;
    unsigned to   = 0;
};

/// A part of the bet, or of what it wins, that the house keeps
struct ShownFee
{
    unsigned hundredths = 0;      ///< Of a percent, so 500 is 5%. 0 for no fee.
    bool     ofWin      = false;  ///< Or of the bet
    bool     atOnce     = false;  ///< Or only when it wins
};

/// The mathematics of a bet, and how it did this session
struct ShownBetStats
{
    double     winRate   = 0.0;   ///< What to expect, 0 to 1
    double     houseEdge = 0.0;   ///< Of the whole bet, without odds, 0 to 1
    double     profit    = 0.0;   ///< Expected for each dollar, without odds
    unsigned   against   = 0;     ///< True odds, 6 to 5 against. 0 when there are none.
    unsigned   infavor   = 0;
    ShownFee   fee;
    unsigned   won       = 0;     ///< The user's bets
    unsigned   lost      = 0;
    Gen::Money wagered   = 0;     ///< On those, with the odds
    Gen::Money odds      = 0;     ///< Their part of it
    int        net       = 0;
    unsigned   diceWon   = 0;     ///< Had the bet been made on every roll
    unsigned   diceLost  = 0;
};

/// Where a bet can be made: a location of the felt, or a progressive bet
struct BetPlace
{
    BetName  name   = BetName::Invalid;   ///< Or a progressive bet, never both
    unsigned number = 0;                  ///< 0 if it has none
    Craps::ProgressiveKind progressive = Craps::ProgressiveKind::Invalid;

    bool isProgressive() const { return progressive != Craps::ProgressiveKind::Invalid; }
    bool operator==(const BetPlace&) const = default;
};

/// What the user can do at one place right now.
struct ShownOffer
{
    BetName     name     = BetName::Invalid;
    unsigned    number   = 0;     ///< Of the location, 0 if it has none
    Craps::ProgressiveKind progressive = Craps::ProgressiveKind::Invalid;
    unsigned    point    = 0;     ///< The number the bet wins or loses on
    bool        odds     = false; ///< A click is for the odds, not the bet
    std::string whyNot;           ///< Empty when a bet is allowed
    Gen::Money  minimum  = 0;
    Gen::Money  maximum  = 0;
    Gen::Money  multiple = 1;
    Gen::Money  current  = 0;     ///< Already bet, or already on the odds
    Gen::Money  lastFill = 0;     ///< 0 when there is none
    ShownPays   pays;             ///< Nothing when it depends on the roll
    unsigned    betId    = 0;     ///< Of the user's bet there, 0 if none
    Gen::Money  betNow   = 0;     ///< The user's bet there, without the odds
    Gen::Money  oddsNow  = 0;
    Gen::Money  returns    = 0;   ///< What the user gets back for taking it down
    bool        removable  = false;
    bool        undoable   = true;   ///< Undo can put it back once it is down
    bool        takesFlags = false;   ///< The bet, or its odds, can be turned off
    std::vector<Ctrl::BetFlags::Change> flags;  ///< Those in effect
    unsigned    autoPoint = 0;    ///< The number its AutoOdds are for, 0 if none
    std::string autoOdds;         ///< "3x", "$50" or "max", empty when not set
    ShownBetStats stats;

    BetPlace place() const { return {name, number, progressive}; }
};

/// A QuickBet of the user
struct ShownQuickBet
{
    struct Bet
    {
        BetPlace    place;
        std::string words;        ///< "Place 6 $24"
        Gen::Money  amount = 0;
    };
    std::string name;
    std::string bets;             ///< "Place 6 $24, Place 8 $24"
    std::vector<Bet> each{};      ///< The same bets
};

/// The user's AutoOdds
struct ShownAutoOdds
{
    static constexpr std::array<unsigned, 6> points{4, 5, 6, 8, 9, 10};

    struct Bet
    {
        BetName     name = BetName::Invalid;
        std::string all;                    ///< "4:3x 5:4x", or "none"
        std::array<std::string, 6> each{};  ///< "3x", "$50", "max" or "none"
    };
    bool             on     = false;
    bool             anySet = false;
    std::vector<Bet> bets;        ///< The four that can have odds
};

/// What the dice did, in one session or in all of them
struct ShownDice
{
    struct Hardway
    {
        unsigned made   = 0;
        unsigned easy   = 0;      ///< Lost to the number made the easy way
        unsigned sevens = 0;      ///< Lost to a seven
    };
    unsigned rolls = 0;
    unsigned hands = 0;           ///< Ended by a seven out
    unsigned made  = 0;           ///< Points
    std::array<unsigned, 13> all{};      ///< By the total of the dice
    std::array<unsigned, 13> pointOn{};  ///< Only rolls with the point on
    std::array<unsigned, 13> since{};    ///< Rolls since the total. Only for a session.
    std::array<Hardway, 11>  hardways{}; ///< At 4, 6, 8 and 10
};

/// A player who is not at the table but can come
struct ShownCandidate
{
    std::string id;
    std::string name;
    std::string about;            ///< A few words, or nothing
    bool        playing = false;  ///< A buddy who makes bets, not one who only watches
};

/// A table the user can go to, or is at
struct ShownPlace
{
    std::string id;
    std::string name;
    std::string about;
    bool        here = false;
};

struct ShownTable
{
    static constexpr std::size_t numSeats = 6;
    static constexpr std::size_t userSeat = 1;  ///< Lower left

    using Pays = ShownPays;

    std::string name;
    std::string userId;
    unsigned    minBet  = 0;
    unsigned    maxBet  = 0;
    unsigned    maxOdds = 0;
    unsigned    point   = 0;      ///< 0 on a come out roll
    unsigned    rolls   = 0;      ///< This session. The dice say nothing at 0.
    unsigned    die1    = 0;
    unsigned    die2    = 0;
    std::array<Pays, 13>     field{};   ///< By the total of the dice
    std::array<std::optional<ShownPlayer>, numSeats> seats;
    ShownHouse               house;
    std::vector<ShownRoll>   history;   ///< Newest first
    ShownDice                dice;      ///< This session
    ShownDice                diceAllTime;  ///< This session too
    std::vector<ShownOffer>  offers;    ///< One for each place, see copyOffers()
    std::vector<ShownQuickBet> quickBets;
    ShownAutoOdds              autoOdds;
    std::vector<ShownLadder>   ladders;  ///< One for each progressive bet and number
    std::vector<ShownCandidate> others;     ///< Whom the user can switch to
    std::vector<ShownCandidate> buddies;    ///< Who can join
    std::vector<ShownCandidate> seated;     ///< The buddies at the table
    std::vector<ShownPlace>     tables;     ///< All of them
    Ctrl::BuddyFollow           buddyFollow = Ctrl::BuddyFollow::Follow;
    std::vector<std::string>    takenNames; ///< Of everybody but the user
    bool                     canUndo = false;  ///< The user, a bet since the roll
    Ctrl::RollHistoryFormat  rollFormat = Ctrl::RollHistoryFormat::Spaced;
    std::optional<ShownStats> stats;   ///< While the statistics window is open

    // Not from the table: what the user wants to see of it
    std::optional<std::size_t> focus;   ///< Only the bets of this seat, or of all
    std::vector<BetPlace>      fresh;   ///< The user's bets there are shown all the same

    bool shows(std::size_t seat, const BetPlace& place) const;
};

/// Where a player sits, nothing for one who is not at the table
std::optional<std::size_t> seatOf(const ShownTable& table, const std::string& playerId);

/// Nothing when there is none for the place
const ShownOffer*  findOffer(const ShownTable& table, const BetPlace& place);
const ShownLadder* findLadder(const ShownTable& table, const BetPlace& place);

/// Copies a table. Only for the event thread, where nothing else changes it.
/// rollFormat, offers, quickBets, autoOdds, canUndo and who can come need more
/// than the table, and are left to the caller.
ShownTable copyTable(const Craps::CrapsTable& table, const std::string& userId);

/*-----------------------------------------------------------*//**

@struct ShownTable

@brief The copy of the table that everything on the screen is drawn from.

Nothing that draws reads the engine, so nothing can show the result of
a roll early. The user always has the same seat, and the others follow in
the order they shoot, from the last seat on to the first. See "Keeping the Result Secret" in the GUI part of the
design document.

*/

} // namespace Gui

//----------------------------------------------------------------

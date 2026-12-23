//----------------------------------------------------------------
//
// File: PlayerAreaOnePlayer.h
//
// Manages the OnePlayer view within the WindowPlayerArea class.
//
//----------------------------------------------------------------

#pragma once

#include <craps/CrapsTypes.h>
#include <craps/EnumBetName.h>
#include <cui/core/CuiUtils.h>
#include <gen/MoneyUtils.h>
#include <ncurses.h>
#include <array>
#include <vector>

namespace Cui
{

/// Manage the PlayerAreaOnePlayer window
class PlayerAreaOnePlayer
{
public:
    /// @name Lifecycle
    /// @{
    PlayerAreaOnePlayer(int winHeight, int winWidth);
   ~PlayerAreaOnePlayer() = default;
    /// @}

    /// @name Modifiers
    /// @{
    void init(WINDOW* pWin);
    void drawInternalBorders();
    void drawStaticContent();
    void advancePlayer(bool next);

    void onBetMade(const Craps::PlayerId& playerId,
                   Craps::BetId           betId,
                   BetName                betName,
                   Gen::Money             contractAmount,
                   Gen::Money             oddsAmount,
                   unsigned               pivot);

    void onBetChanged(const Craps::PlayerId& playerId,
                      Craps::BetId           betId,
                      BetName                betName,
                      Gen::Money             contractAmount,
                      Gen::Money             oddsAmount,
                      unsigned               pivot);

    void onBetResolved(const Craps::PlayerId& playerId,
                       BetName                betName,
                       Craps::BetId           betId,
                       Gen::Money             amountWin,
                       Gen::Money             amountLose);

    void onBetResolved();
    void onResolveBetsEnd();
    void onBetRemoved(const Craps::PlayerId& playerId, Craps::BetId betId);

    /// The player's progressive bets changed. Learn the count again.
    void onPlayerBetsChanged(const Craps::PlayerId& playerId);

    void rebuild();
    void onPlayerJoinedTable(const Craps::PlayerId& playerId);
    void onPlayerLeftTable  (const Craps::PlayerId& playerId);
    /// @}

    /// @name Observers
    /// @{
    /// @}

private:
    struct Layout
    {
        static constexpr int rowsNumbers  = 9;
        static constexpr int rowsField    = 3;
        static constexpr int rowsCraps    = 2;
        static constexpr int rowsLineBets = 2;

        // These are WINDOW 0,0 coordinates inside of border
        static constexpr int col4_5  = 18;     // vertical line between numbers
        static constexpr int col5_6  = 28;
        static constexpr int col6_8  = 38;
        static constexpr int col8_9  = 48;
        static constexpr int col9_10 = 58;
        static constexpr int colComeDont2 = 35;  // between come and dont come

        // Top to bottom: numbers, line bets, field, craps/props
        static constexpr int lineBetsBorderTopRow = 9;
        static constexpr int fieldBorderTopRow    = 12;
        static constexpr int crapsBorderTopRow    = 16;

        static constexpr int fieldLabelRow   = 13;   // "Field"
        static constexpr int fieldNumbersRow = 14;   // name + 2 3 4 9 ...
        static constexpr int fieldBetRow     = 15;

        // The Progressive Bets box takes the right of the Field area
        static constexpr int colProgressive = 48;   // its left side
        static constexpr int progressiveWidth = 19; // inside, to the border

        static constexpr int betLabelWidth  = 8;
        static constexpr int betAmountWidth = 8;
    };

    struct Player
    {
        Craps::PlayerId playerId;
        std::string name;
        short colorPair;
    };

    struct BetLabel
    {
        std::string_view label;
        int row;
        int col;
    };

    std::array<BetLabel, 28> labels_{
        "4",         0, 13,
        "5",         0, 23,
        "6",         0, 33,
        "8",         0, 43,
        "9",         0, 53,
        "10",        0, 63,
        "Place",     1, 1,
        "Come",      2, 1,
        "Odds",      3, 1,
        "DontCome",  4, 1,
        "Odds",      5, 1,
        "Buy",       6, 1,
        "Lay",       7, 1,
        "Hardways",  8, 1,
        "Field",    13, 33,
        "2  3  4  9  10  11  12", 14, 24,
        "C&E",      17, 1,
        "Any7",     17, 29,
        "Horn",     17, 54,
        "AnyCraps", 18, 1,
        "Any711",   18, 29,
        "World",    18, 54,
        "Come",     11, 1,
        "DontCome", 11, 37,
        "PassLine", 10, 1,
        "Odds",     10, 20,
        "DontPass", 10, 37,
        "Odds",     10, 55
    };

    struct Bet
    {
        Craps::BetId betId = 0;
        CuiUtils::CuiBetName betName;
        int row;
        int col;
        Gen::Money amount = 0;
    };

    // Bet Flags look of each entry of bets_, same index. Kept apart so
    // bets_ can keep its flat initializer.
    struct BetLook
    {
        bool dim       = false;   ///< Not live on the next roll
        bool underline = false;   ///< Has a flag or override set
    };

    std::array<Bet, 59> bets_{
        0, CuiUtils::CuiBetName::Place4,        1, 10, 0,
        0, CuiUtils::CuiBetName::Place5,        1, 20, 0,
        0, CuiUtils::CuiBetName::Place6,        1, 30, 0,
        0, CuiUtils::CuiBetName::Place8,        1, 40, 0,
        0, CuiUtils::CuiBetName::Place9,        1, 50, 0,
        0, CuiUtils::CuiBetName::Place10,       1, 60, 0,
        0, CuiUtils::CuiBetName::Come4,         2, 10, 0,
        0, CuiUtils::CuiBetName::Come5,         2, 20, 0,
        0, CuiUtils::CuiBetName::Come6,         2, 30, 0,
        0, CuiUtils::CuiBetName::Come8,         2, 40, 0,
        0, CuiUtils::CuiBetName::Come9,         2, 50, 0,
        0, CuiUtils::CuiBetName::Come10,        2, 60, 0,
        0, CuiUtils::CuiBetName::ComeOdds4,     3, 10, 0,
        0, CuiUtils::CuiBetName::ComeOdds5,     3, 20, 0,
        0, CuiUtils::CuiBetName::ComeOdds6,     3, 30, 0,
        0, CuiUtils::CuiBetName::ComeOdds8,     3, 40, 0,
        0, CuiUtils::CuiBetName::ComeOdds9,     3, 50, 0,
        0, CuiUtils::CuiBetName::ComeOdds10,    3, 60, 0,
        0, CuiUtils::CuiBetName::DontCome4,     4, 10, 0,
        0, CuiUtils::CuiBetName::DontCome5,     4, 20, 0,
        0, CuiUtils::CuiBetName::DontCome6,     4, 30, 0,
        0, CuiUtils::CuiBetName::DontCome8,     4, 40, 0,
        0, CuiUtils::CuiBetName::DontCome9,     4, 50, 0,
        0, CuiUtils::CuiBetName::DontCome10,    4, 60, 0,
        0, CuiUtils::CuiBetName::DontOdds4,     5, 10, 0,
        0, CuiUtils::CuiBetName::DontOdds5,     5, 20, 0,
        0, CuiUtils::CuiBetName::DontOdds6,     5, 30, 0,
        0, CuiUtils::CuiBetName::DontOdds8,     5, 40, 0,
        0, CuiUtils::CuiBetName::DontOdds9,     5, 50, 0,
        0, CuiUtils::CuiBetName::DontOdds10,    5, 60, 0,
        0, CuiUtils::CuiBetName::Buy4,          6, 10, 0,
        0, CuiUtils::CuiBetName::Buy5,          6, 20, 0,
        0, CuiUtils::CuiBetName::Buy6,          6, 30, 0,
        0, CuiUtils::CuiBetName::Buy8,          6, 40, 0,
        0, CuiUtils::CuiBetName::Buy9,          6, 50, 0,
        0, CuiUtils::CuiBetName::Buy10,         6, 60, 0,
        0, CuiUtils::CuiBetName::Lay4,          7, 10, 0,
        0, CuiUtils::CuiBetName::Lay5,          7, 20, 0,
        0, CuiUtils::CuiBetName::Lay6,          7, 30, 0,
        0, CuiUtils::CuiBetName::Lay8,          7, 40, 0,
        0, CuiUtils::CuiBetName::Lay9,          7, 50, 0,
        0, CuiUtils::CuiBetName::Lay10,         7, 60, 0,
        0, CuiUtils::CuiBetName::Hard4,         8, 10, 0,
        0, CuiUtils::CuiBetName::Hard6,         8, 30, 0,
        0, CuiUtils::CuiBetName::Hard8,         8, 40, 0,
        0, CuiUtils::CuiBetName::Hard10,        8, 60, 0,
        0, CuiUtils::CuiBetName::Field,        15, 32, 0,
        0, CuiUtils::CuiBetName::CandE,        17, 10, 0,
        0, CuiUtils::CuiBetName::Any7,         17, 36, 0,
        0, CuiUtils::CuiBetName::Horn,         17, 60, 0,
        0, CuiUtils::CuiBetName::AnyCraps,     18, 10, 0,
        0, CuiUtils::CuiBetName::Any711,       18, 36, 0,
        0, CuiUtils::CuiBetName::World,        18, 60, 0,
        0, CuiUtils::CuiBetName::Come,         11, 10, 0,
        0, CuiUtils::CuiBetName::DontCome,     11, 46, 0,
        0, CuiUtils::CuiBetName::PassLine,     10, 10, 0,
        0, CuiUtils::CuiBetName::PassLineOdds, 10, 25, 0,
        0, CuiUtils::CuiBetName::DontPass,     10, 46, 0,
        0, CuiUtils::CuiBetName::DontPassOdds, 10, 60, 0
    };

    std::array<BetLook, 59> looks_{};

private:
    WINDOW* pWin_    = nullptr;
    int winHeight_   = 0;
    int winWidth_    = 0;
    int playerIndex_ = 0;
    // Learned when the events are shown, not each time the window is drawn,
    // so a roll's results are not given away before the dice land.
    unsigned progressiveCount_ = 0;
    std::vector<Player> players_;

private:
    void buildPlayerInfo();
    void buildBetInfo();
    std::size_t removePlayer(const Craps::PlayerId& id);
    void drawName();
    void drawLabels();
    void drawProgressive();
    unsigned readProgressiveCount() const;
    void refreshProgressiveCount() { progressiveCount_ = readProgressiveCount(); }
    void drawBets();
    void drawOneBet(const Bet& b);
    BetLook& lookOf(const Bet& b) { return looks_[&b - bets_.data()]; }

    struct Slot
    {
        CuiUtils::CuiBetName name;
        Gen::Money           amount;
    };
    static int slotsFor(BetName betName, unsigned pivot,
                        Gen::Money contractAmount, Gen::Money oddsAmount,
                        std::array<Slot, 2>& slots);
    void applyBet(Craps::BetId betId, BetName betName, unsigned pivot,
                  Gen::Money contractAmount, Gen::Money oddsAmount);
    void clearBetId(Craps::BetId betId);
    int getBetIndex(BetName betName, unsigned pivot) const;
    void refreshAllBets();
    void clearBets();
    BetName getBetName(Craps::BetId betId) const;
    unsigned getPivot(Craps::BetId betId) const;
    Gen::Money getContractAmount(Craps::BetId betId) const;
    Gen::Money getOddsAmount(Craps::BetId betId) const;
    void nextPlayerIndex();
    void prevPlayerIndex();
};

} // namespace Cui

//----------------------------------------------------------------

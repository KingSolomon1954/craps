//----------------------------------------------------------------
//
// File: WindowPlayerBrief.cpp
//
//----------------------------------------------------------------

#include <cui/panels/WindowPlayerBrief.h>
#include <cui/core/CuiUtils.h>
#include <controller/core/CrapsReaders.h>
#include <craps/LastRollStats.h>
#include <craps/PlayerStats.h>
#include <cui/core/CuiStructs.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/managers/ColorManager.h>
#include <gen/ErrorPass.h>
#include <gen/Logger.h>
#include <iomanip>
#include <sstream>
#include <string>

using namespace Cui;

//----------------------------------------------------------------

WindowPlayerBrief::WindowPlayerBrief()
    : PanelBase("WindowPlayerBrief")
{
    newWindow(Layout::playerBriefHeight,           // In base class
              Layout::playerBriefWidth,
              Layout::playerBriefTopRow,
              Layout::playerBriefLeftCol);
    initPlayer();
}

//----------------------------------------------------------------

WindowPlayerBrief&
WindowPlayerBrief::instance()
{
    static WindowPlayerBrief hb;
    return hb;
}

//----------------------------------------------------------------

void
WindowPlayerBrief::initPlayer()
{
    Gen::ErrorPass ep;
    auto rc = Ctrl::CrapsReaders::getUserPlayer(playerId_, ep);
    assert(rc == Gen::ReturnCode::Success);
    
    playerName_ = Ctrl::CrapsReaders::getUserPlayerName();
    (void) Ctrl::CrapsReaders::readPlayerBalance(playerId_, balance_, ep);
}

//----------------------------------------------------------------
//
// The user player is a different player, or has a new name. Learn
// everything about him from the controller instead of from events.
//
void
WindowPlayerBrief::reload()
{
    initPlayer();     // id, name, balance

    Gen::ErrorPass ep;
    int net = 0;
    if (Ctrl::CrapsReaders::readPlayerSessionNet(playerId_, net, ep) ==
        Gen::ReturnCode::Success)
    {
        netBalance_ = net;
    }

    Craps::PlayerStats stats;
    if (Ctrl::CrapsReaders::readPlayerCurrentStats(playerId_, stats, ep) ==
        Gen::ReturnCode::Success)
    {
        numBetsPlayerWins_  = stats.betStats.totNumWinsAllBets;
        numBetsPlayerLoses_ = stats.betStats.totNumLoseAllBets;
    }

    Craps::LastRollStats lrs;
    if (Ctrl::CrapsReaders::readPlayerLastRollStats(playerId_, lrs, ep) ==
        Gen::ReturnCode::Success)
    {
        playerIntakeLastRoll_ = lrs.amountWin;
        playerOutputLastRoll_ = lrs.amountLose;
    }

    (void) Ctrl::CrapsReaders::readPlayerNumBetsOnTable(
               playerId_, numBetsOnTable_, ep);
    (void) Ctrl::CrapsReaders::readPlayerAmountOnTable(
               playerId_, amtOnTable_, ep);

    Craps::PlayerId shooterId;
    shooter_.clear();
    if (Ctrl::CrapsReaders::readTableCurrentShooter(
            CuiUtils::activeTableId(), shooterId, ep) ==
        Gen::ReturnCode::Success &&
        shooterId == playerId_)
    {
        shooter_ = " (shooter)";
    }
}

//----------------------------------------------------------------
//
//  ┬─────────────────────────────┐
//  │ Player: Nathan (shooter)    │
//  │ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ │
//  │ Bal: $2,000 Net: +$1,044    │
//  │ NumBets: 55 (21W, 34L)      │
//  │ Bets: 38.18% W, 61.81% L    │
//  │ Last: 180W,100L,+$80,       │
//  │ On table: 3 bets, $320      │
//  ├─────────────────────────────┤
//
void
WindowPlayerBrief::draw()
{
    werase(pWin_);

    drawExternalJunctions();
    drawInternalBorders();
    drawStaticContent();
    populate();
    
    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------
//
// We need to touch up border junctions to mate with our internal
// lines. But the border is outside of our window. Ask LayoutCrapsTable
// to take of it.
//
void
WindowPlayerBrief::drawExternalJunctions()
{
    // Have none
}

//----------------------------------------------------------------

void
WindowPlayerBrief::drawInternalBorders()
{
    std::string s(" ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~");
    mvwaddstr(pWin_, 1, 0, s.c_str());
}

//----------------------------------------------------------------
//
// Draw static field contents
//
void
WindowPlayerBrief::drawStaticContent()
{
    // Have none
}

//----------------------------------------------------------------
//
// Updates all dynamic field content.
//
void
WindowPlayerBrief::populate()
{
    populateName();
    populateBalance();
    populateNumBets();
    populatePct();
    populateOnTable();
    populateLast();
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populateName()
{
    std::string n = playerName_;
    n += shooter_;

    PlayerColor pc = PlayerColor::One;
    const auto pColor = ColorManager::instance().getPlayerColor(playerId_);
    assert(pColor.has_value());
    if (pColor.has_value())
    {
        pc = *pColor;
    }
    
    wattron(pWin_, COLOR_PAIR(ColorManager::instance().pair(pc)));
    mvwaddstr(pWin_, 0, 1, n.c_str());
    wattroff(pWin_, COLOR_PAIR(ColorManager::instance().pair(pc)));
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populateBalance()
{
    //  │ Bal: $2,000 Net: +$8,280       │

    int positiveNum = netBalance_;
    
    std::string plusOrMinus("+");
    if (netBalance_ < 0)
    {
        positiveNum = -netBalance_;
        plusOrMinus = "-";
    }

    const std::string label = "Bal: " + Gen::MoneyUtils::toString(balance_) + " (";
    const std::string value = plusOrMinus + Gen::MoneyUtils::toString(
                                            static_cast<unsigned>(positiveNum));

    mvwaddstr(pWin_, 2, 1, label.c_str());

    // Win (green) / lose (red) / even (default).
    int attr = A_NORMAL;
    if (netBalance_ > 0)
        attr = COLOR_PAIR(ColorManager::instance().pair(Color::MessageWin));
    else if (netBalance_ < 0)
        attr = COLOR_PAIR(ColorManager::instance().pair(Color::MessageLose));

    wattron(pWin_, attr);
    waddstr(pWin_, value.c_str());
    wattroff(pWin_, attr);
    waddstr(pWin_, ")");
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populateNumBets()
{
    std::string s = "NumBets: ";
    s += std::to_string(numBetsPlayerWins_ + numBetsPlayerLoses_) + " ";
    s += std::to_string(numBetsPlayerWins_)  + "W,";
    s += std::to_string(numBetsPlayerLoses_) + "L";
    
    mvwaddstr(pWin_, 3, 1, s.c_str());
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populatePct()
{
    std::string s = playerWinPercentages();
    mvwaddstr(pWin_, 4, 1, s.c_str());
}

//----------------------------------------------------------------

std::string
WindowPlayerBrief::playerWinPercentages() const
{
    const unsigned total = numBetsPlayerWins_ + numBetsPlayerLoses_;

    if (total == 0)
    {
        return "Bets: 0.00% W, 0.00% L";
    }

    const double winPercent =
        100.0 * static_cast<double>(numBetsPlayerWins_) / total;

    const double losePercent =
        100.0 * static_cast<double>(numBetsPlayerLoses_) / total;

    std::ostringstream out;
    out << "Bets: "
        << std::fixed << std::setprecision(2)
        << winPercent << "% W, "
        << losePercent << "% L";

    return out.str();
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populateLast()
{
    std::string s = "Last: ";
    std::string plusOrMinus("+");
    
    int total = playerIntakeLastRoll_ - playerOutputLastRoll_;
    
    if (total < 0)
    {
        plusOrMinus = "-";
        total = -total;    // avoid to_string() adding its own "-"
    }

    s += plusOrMinus + "$" + std::to_string(total) + " ";
    s += std::to_string(playerIntakeLastRoll_) + "W,";
    s += std::to_string(playerOutputLastRoll_) + "L";

    // Yellow for a net win, red for a net loss, normal for even.
    // The same colors the roll history uses for winners and seven-outs.
    short pair = 0;
    if (playerIntakeLastRoll_ > playerOutputLastRoll_)
    {
        pair = ColorManager::instance().pair(Color::PassLineWinner);
    }
    else if (playerIntakeLastRoll_ < playerOutputLastRoll_)
    {
        pair = ColorManager::instance().pair(Color::SevenOut);
    }

    if (pair != 0) wattron(pWin_, COLOR_PAIR(pair));
    mvwaddstr(pWin_, 5, 1, s.c_str());
    if (pair != 0) wattroff(pWin_, COLOR_PAIR(pair));
}

//----------------------------------------------------------------

void
WindowPlayerBrief::populateOnTable()
{
    std::string               b = " bets, ";
    if (numBetsOnTable_ == 1) b = " bet, ";
    
    std::string s = "On table: ";
    s += std::to_string(numBetsOnTable_) + b;
    s += Gen::MoneyUtils::toString(amtOnTable_);

    mvwaddstr(pWin_, 6, 1, s.c_str());
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onResolveBetsEnd()
{
    // Empty
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onNewShooter(const Craps::PlayerId& playerId)
{
    if (playerId == playerId_)
    {
        shooter_ = " (shooter)";
    }
    else
    {
        shooter_.clear();
    }
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onPlayerBetsChanged(
    const Craps::PlayerId& playerId,
    unsigned numBetsOnTable,
    Gen::Money amountOnTable)
{
    if (playerId != playerId_) return;

    numBetsOnTable_ = numBetsOnTable;
    amtOnTable_     = amountOnTable;
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onPlayerSessionStatsChanged(
    const Craps::PlayerId& playerId,
    unsigned numBetsWon,
    unsigned numBetsLost)
{
    if (playerId != playerId_) return;

    numBetsPlayerWins_  = numBetsWon;
    numBetsPlayerLoses_ = numBetsLost;
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onPlayerLastRollStatsChanged(
    const Craps::PlayerId& playerId,
    const Craps::LastRollStats& lrs)
{
    if (playerId != playerId_) return;

    playerIntakeLastRoll_ = lrs.amountWin;
    playerOutputLastRoll_ = lrs.amountLose;
}

//----------------------------------------------------------------

void
WindowPlayerBrief::onPlayerBalanceChanged(
    const Craps::PlayerId& playerId,
    Gen::Money             balance,     // how much left in wallet
    int                    netBalance)  // profit/loss this session
{
    if (playerId != playerId_) return;
    
    balance_    = balance;    
    netBalance_ = netBalance;
}

//----------------------------------------------------------------

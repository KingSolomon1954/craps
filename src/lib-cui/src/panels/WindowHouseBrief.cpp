//----------------------------------------------------------------
//
// File: WindowHouseBrief.cpp
//
//----------------------------------------------------------------

#include <cui/panels/WindowHouseBrief.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/core/CuiUtils.h>
#include <cui/core/CuiStructs.h>
#include <cui/managers/ColorManager.h>
#include <craps/CrapsTypes.h>
#include <gen/ErrorPass.h>
#include <gen/Logger.h>
#include <gen/ReturnCode.h>
#include <iomanip>
#include <sstream>
#include <string>

using namespace Cui;

//----------------------------------------------------------------

WindowHouseBrief::WindowHouseBrief()
    : PanelBase("WindowHouseBrief")
{
    newWindow(Layout::houseBriefHeight,           // In base class
              Layout::houseBriefWidth,
              Layout::houseBriefTopRow,
              Layout::houseBriefLeftCol);
}

//----------------------------------------------------------------

WindowHouseBrief&
WindowHouseBrief::instance()
{
    static WindowHouseBrief hb;
    return hb;
}

//----------------------------------------------------------------
//
//  ┬─────────────────────────────┐
//  │ House Bal: +$2,050          │
//  │ NumBets: 128 (68W, 60L)     │
//  │ Bets: 53.12% W, 46.87% L    │
//  │ Last: -$100 300W,200L       │
//  │ On table: 12 bets, $1,520   │
//  ├─────────────────────────────┤
//
void
WindowHouseBrief::draw()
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
WindowHouseBrief::drawExternalJunctions()
{
    // Have none
}

//----------------------------------------------------------------

void
WindowHouseBrief::drawInternalBorders()
{
    // Have none
}

//----------------------------------------------------------------
//
// Draw static field contents
//
void
WindowHouseBrief::drawStaticContent()
{
    // Have none
}

//----------------------------------------------------------------
//
// Updates all dynamic field content.
//
void
WindowHouseBrief::populate()
{
    populateNetBalance();
    populateNumBets();
    populatePct();
    populateOnTable();
    populateLast();
}

//----------------------------------------------------------------

void
WindowHouseBrief::populateNetBalance()
{
    int positiveNum = netBalance_;
    
    std::string plusOrMinus("+");
    if (netBalance_ < 0)
    {
        positiveNum = -netBalance_;
        plusOrMinus = "-";
    }
    const std::string label = "House Net: ";
    const std::string value = plusOrMinus +
        Gen::MoneyUtils::toString(static_cast<unsigned>(positiveNum));

    mvwaddstr(pWin_, 0, 1, label.c_str());

    // Win (green) / lose (red) / even (default).
    int attr = A_NORMAL;
    if (netBalance_ > 0)
        attr = COLOR_PAIR(ColorManager::instance().pair(Color::MessageWin));
    else if (netBalance_ < 0)
        attr = COLOR_PAIR(ColorManager::instance().pair(Color::MessageLose));

    wattron(pWin_, attr);
    waddstr(pWin_, value.c_str());
    wattroff(pWin_, attr);
}

//----------------------------------------------------------------

void
WindowHouseBrief::populateNumBets()
{
    std::string s = "NumBets: ";
    s += std::to_string(numBetsTableWins_ + numBetsTableLoses_) + " ";
    s += std::to_string(numBetsTableWins_)  + "W,";
    s += std::to_string(numBetsTableLoses_) + "L";

    mvwaddstr(pWin_, 1, 1, s.c_str());
}

//----------------------------------------------------------------

void
WindowHouseBrief::populatePct()
{
    std::string s = tableWinPercentages();
    mvwaddstr(pWin_, 2, 1, s.c_str());
}

//----------------------------------------------------------------

std::string
WindowHouseBrief::tableWinPercentages() const
{
    const unsigned total = numBetsTableWins_ + numBetsTableLoses_;

    if (total == 0)
    {
        return "Bets: 0.00% W, 0.00% L";
    }

    const double winPercent =
        100.0 * static_cast<double>(numBetsTableWins_) / total;

    const double losePercent =
        100.0 * static_cast<double>(numBetsTableLoses_) / total;

    std::ostringstream out;
    out << "Bets: "
        << std::fixed << std::setprecision(2)
        << winPercent << "% W, "
        << losePercent << "% L";

    return out.str();
}

//----------------------------------------------------------------

void
WindowHouseBrief::populateLast()
{
    std::string s = "Last: ";
    std::string plusOrMinus("+");

    int total = tableIntakeLastRoll_ - tableOutputLastRoll_;

    if (total < 0)
    {
        plusOrMinus = "-";
        total = -total;    // avoid to_string() adding its own "-"
    }

    s += plusOrMinus + "$" + std::to_string(total) + " ";
    s += std::to_string(tableIntakeLastRoll_) + "W,";
    s += std::to_string(tableOutputLastRoll_) + "L";

    mvwaddstr(pWin_, 3, 1, s.c_str());
}

//----------------------------------------------------------------

void
WindowHouseBrief::populateOnTable()
{
    std::string               b = " bets, ";
    if (numBetsOnTable_ == 1) b = " bet, ";
    
    std::string s = "On table: ";
    s += std::to_string(numBetsOnTable_) + b;
    s += Gen::MoneyUtils::toString(amtOnTable_);

    mvwaddstr(pWin_, 4, 1, s.c_str());
}

//----------------------------------------------------------------

void
WindowHouseBrief::onTableBetsChanged(
    unsigned   numBetsOnTable,
    Gen::Money amountOnTable)
{
    numBetsOnTable_  = numBetsOnTable;
    amtOnTable_      = amountOnTable;
}

//----------------------------------------------------------------

void
WindowHouseBrief::onTableSessionStatsChanged(
    unsigned numBetsWon,
    unsigned numBetsLost)
{
    numBetsTableWins_  = numBetsWon;
    numBetsTableLoses_ = numBetsLost;
}

//----------------------------------------------------------------

void
WindowHouseBrief::onTableBalanceChanged(
    Gen::Money balance,              // how much left in bank
    int netBalance)                  // profit/loss session start
{
    balance_    = balance;
    netBalance_ = netBalance;
}

//----------------------------------------------------------------

void
WindowHouseBrief::onTableLastRollStatsChanged(const Craps::LastRollStats& lrs)
{
    tableIntakeLastRoll_ = lrs.amountWin;
    tableOutputLastRoll_ = lrs.amountLose;
}

//----------------------------------------------------------------

void
WindowHouseBrief::onResolveBetsEnd()
{
    // empty
}

//----------------------------------------------------------------

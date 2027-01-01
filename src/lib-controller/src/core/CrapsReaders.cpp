//----------------------------------------------------------------
//
// File: CrapsReaders.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/ConfigManager.h>
#include <controller/core/CrapsReaders.h>
#include <controller/core/Globals.h>
#include <controller/core/PlayerManager.h>
#include <controller/core/TableManager.h>
#include <controller/core/UndoManager.h>
#include <craps/BankStats.h>
#include <craps/CrapsTable.h>
#include <craps/Dice.h>
#include <craps/LastRollStats.h>
#include <craps/Player.h>
#include <craps/PlayerStats.h>
#include <craps/SessionHistory.h>
#include <craps/TableStats.h>
#include <gen/Logger.h>
#include <cassert>

using namespace Ctrl;

//----------------------------------------------------------------
//
// Player related
//
//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerHaveBet(
    const Craps::PlayerId& playerId,
    const Craps::BetId& betId,
    bool& haveBet,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("playerHaveBet", "retrieve player bet"));
        haveBet = false;
        return Gen::ReturnCode::Fail;
    }
    haveBet = (pBet->player().getPlayerId() == playerId);
    return Gen::ReturnCode::Success;    
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readProgressiveBets(
    const Craps::PlayerId& playerId,
    std::vector<ProgressiveBetInfo>& bets,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("progressiveBets", "retrieve progressive bets"));
        return Gen::ReturnCode::Fail;
    }

    const unsigned point = Gbl::pTable->getPoint();
    bets.clear();
    for (const auto& e : p->getProgressiveBets().entries())
    {
        ProgressiveBetInfo info;
        info.id        = e.id;
        info.kind      = e.bet.kind();
        info.number    = e.bet.number();
        info.wager     = e.wager;
        info.count     = e.bet.count();
        info.removable = !e.rolled || e.bet.canRemove(point);
        info.hits.assign(e.bet.hits().begin(), e.bet.hits().end());
        if (const auto now = e.bet.centiNow())
        {
            info.paying   = true;
            info.centiNow = *now;
        }
        if (const auto next = e.bet.ladder().nextTier(e.bet.count()))
        {
            info.hasNext   = true;
            info.nextCount = next->count;
            info.nextCenti = next->centi;
        }
        info.royalCenti  = e.bet.ladder().royalCenti();
        info.royalAlive  = info.royalCenti != 0 && e.bet.royalAlive();
        bets.push_back(info);
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

std::deque<Craps::RollRecord>
CrapsReaders::readRollRecords(unsigned upToRoll)
{
    return Gbl::pTable->getRollRecorder().upTo(upToRoll);
}

//----------------------------------------------------------------

std::deque<Craps::PointRecord>
CrapsReaders::readPointRecords(unsigned upToRoll)
{
    return Gbl::pTable->getPointRecorder().upTo(upToRoll);
}

//----------------------------------------------------------------

unsigned
CrapsReaders::readNewestRoll()
{
    return Gbl::pTable->getRollRecorder().newest();
}

//----------------------------------------------------------------

unsigned
CrapsReaders::readProgressivePoint()
{
    return Gbl::pTable->getPoint();
}

//----------------------------------------------------------------

std::string
CrapsReaders::readProgressiveCheck(
    const Craps::PlayerId& playerId,
    Craps::ProgressiveKind kind,
    unsigned number)
{
    Gen::ErrorPass ep;
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
        return "No such player.";
    if (!Gbl::pTable->isBettingOpen())
        return "Betting is closed.";

    const auto& rules = Gbl::pTable->getTableRules().progressive;

    // The same bet again, before it has been rolled, replaces its wager
    if (const auto* have = p->getProgressiveBets().find(kind, number);
        have != nullptr && !have->rolled)
    {
        return {};
    }
    return p->getProgressiveBets().checkPlace(
        kind, number, rules.wager.minimum, Gbl::pTable->getPoint(), rules);
}

//----------------------------------------------------------------
//
// What the wager prompt starts with: the wager of the bet as it is, if it
// can still be changed, otherwise the last fill. 0 if there is neither.
//
Gen::Money
CrapsReaders::readProgressivePrefill(
    const Craps::PlayerId& playerId,
    Craps::ProgressiveKind kind,
    unsigned number)
{
    Gen::ErrorPass ep;
    if (Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep))
    {
        if (const auto* have = p->getProgressiveBets().find(kind, number);
            have != nullptr && !have->rolled)
        {
            return have->wager;
        }
    }

    LastFill::LastFillEntry lfe;
    lfe.progressive = kind;
    lfe.pivot       = number;
    return Gbl::pPlayerMgr->userPrefs().lastFill().getLastFill(lfe) ==
           Gen::ReturnCode::Success ? lfe.amount : 0;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerGetBets(
    const Craps::PlayerId& playerId,
    Craps::BetIds& betIds,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerName", "retrieve player bets"));
        return Gen::ReturnCode::Fail;
    }

    auto playerBets = p->getBets();  // Grab player's bets
    betIds.clear();
    for (auto b : playerBets)        // Build a list of BetIds
    {
        betIds.push_back(b->betId());
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerGetOddsBets(
    const Craps::PlayerId& playerId,
    Craps::BetIds& betIds,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerName", "retrieve player bets"));
        return Gen::ReturnCode::Fail;
    }

    auto playerBets = p->getOddsBets();  // Grab player's odds bets
    betIds.clear();
    for (auto b : playerBets)            // Build a list of BetIds
    {
        betIds.push_back(b->betId());
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerHaveAnyOddsCapableBet(
    const Craps::PlayerId& playerId,
    bool& haveBets,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerName", "retrieve player bets"));
        return Gen::ReturnCode::Fail;
    }

    haveBets = p->haveAnyOddsCapableBet();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerName(
    const Craps::PlayerId& playerId,
    std::string& playerName,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerName", "retrieve player name"));
        return Gen::ReturnCode::Fail;
    }
    playerName = p->getName();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerAmountOnTable(
    const Craps::PlayerId& playerId,
    Gen::Money& amount,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerAmountOnTable", "retrieve amount on table"));
        return Gen::ReturnCode::Fail;
    }
    amount = p->getAmountOnTable();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerNumBetsOnTable(
    const Craps::PlayerId& playerId,
    unsigned& numBets,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerAmountOnTable", "retrieve amount on table"));
        return Gen::ReturnCode::Fail;
    }
    numBets = p->getNumBetsOnTable();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerSessionNet(
    const Craps::PlayerId& playerId,
    int& netBalance,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerSessionNet", "retrieve player session net"));
        return Gen::ReturnCode::Fail;
    }
    netBalance = p->getSessionNet();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerBalance(
    const Craps::PlayerId& playerId,
    Gen::Money& balance,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerBalance", "retrieve player balance"));
        return Gen::ReturnCode::Fail;
    }
    balance = p->getBalance();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerLastRollStats(
    const Craps::PlayerId& playerId,
    Craps::LastRollStats& lastRollStats,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerLastRollStats", "retrieve last roll stats"));
        return Gen::ReturnCode::Fail;
    }
    lastRollStats = p->getLastRollStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerCurrentStats(
    const Craps::PlayerId& playerId,
    Craps::PlayerStats& playerCurrentStats,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerCurrentStats", "retrieve player current stats"));
        return Gen::ReturnCode::Fail;
    }
    playerCurrentStats = p->getCurrentStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerAlltimeStats(
    const Craps::PlayerId& playerId,
    Craps::PlayerStats& playerAlltimeStats,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerAlltimeStats", "retrieve player alltime stats"));
        return Gen::ReturnCode::Fail;
    }
    playerAlltimeStats = p->getAlltimeStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerCurrentStatsBank(
    const Craps::PlayerId& playerId,
    Craps::BankStats& playerCurrentStatsBank,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerCurrentStatsBank", "retrieve player currennt bank stats"));
        return Gen::ReturnCode::Fail;
    }
    playerCurrentStatsBank = p->getBankCurrentStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerSessionHistory(
    const Craps::PlayerId& playerId,
    Craps::SessionHistory::Sessions& playerSessionHistory,
    Gen::ErrorPass& ep)
{
    Craps::Player* p = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (p == nullptr)
    {
        ep.prepend(diagPrefix("playerSessionHistory", "retrieve player session history"));
        return Gen::ReturnCode::Fail;
    }
    playerSessionHistory = p->getSessionHistory();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readPlayerStatsSnapshot(
    const Craps::PlayerId& playerId,
    PlayerStatsSnapshot& snapshot,
    Gen::ErrorPass& ep)
{
    return Gbl::pPlayerMgr->readStatsSnapshot(playerId, snapshot, ep);
}

//----------------------------------------------------------------

const PlayerManifest::PlayerList&
CrapsReaders::readPlayerList()
{
    return Gbl::pPlayerMgr->getPlayerList();
}

//----------------------------------------------------------------
//
// Every known player with kind, whether he is the user and whether he
// is at the table.
//
std::vector<PlayerManager::PlayerInfo>
CrapsReaders::readPlayerRoster()
{
    return Gbl::pPlayerMgr->listPlayers();
}

//----------------------------------------------------------------
//
// Bet related
//
//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetIsAllowed(
    const BetName& betName,
    bool& isBetAllowed,
    std::string& str)
{
    isBetAllowed = Gbl::pTable->isBetAllowed(betName, str);
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetIsRemovable(
    const Craps::BetId& betId,
    bool& isRemovable,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("beIsRemovable", "retrieve bet"));
        return Gen::ReturnCode::Fail;
    }
    isRemovable = Gbl::pTable->isBetRemovable(pBet);
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetPivot(
    const Craps::BetId& betId,
    unsigned& pivot,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betPivot", "retrieve pivot"));
        return Gen::ReturnCode::Fail;
    }
    pivot = pBet->pivot();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetPlayerId(
    const Craps::BetId& betId,
    Craps::PlayerId& playerId,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betPlayerId", "retrieve playerId from bet"));
        return Gen::ReturnCode::Fail;
    }
    playerId = pBet->player().getPlayerId();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetName(
    const Craps::BetId& betId,
    BetName& betName,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betName", "retrieve bet name"));
        return Gen::ReturnCode::Fail;
    }
    betName = pBet->betName();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetContractAmount(
    const Craps::BetId& betId,
    Gen::Money& contractAmount,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betContractAmount", "retrieve contract amount"));
        return Gen::ReturnCode::Fail;
    }
    contractAmount = pBet->contractAmount();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetOddsAmount(
    const Craps::BetId& betId,
    Gen::Money& oddsAmount,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betContractAmount", "retrieve odds amount"));
        return Gen::ReturnCode::Fail;
    }
    oddsAmount = pBet->oddsAmount();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetAmountLimits(
    const Craps::PlayerId& playerId,
    BetName betName,
    unsigned pivot,
    bool oddsBet,
    Gen::Money contractAmount,
    Craps::BetAmountLimits& limits,
    Gen::ErrorPass& ep)
{
    auto pPlayer = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (pPlayer == nullptr)
    {
        ep.prepend(diagPrefix("betAmountLimits", "retrieve player"));
        return Gen::ReturnCode::Fail;
    }

    // A player's matching contract bet supplies both the current amount and,
    // for odds, the contract amount used to calculate the odds ceiling.
    const auto betId = pPlayer->getBet(betName, pivot, ep);
    Craps::BetPtr pBet;
    if (betId != 0)
    {
        pBet = pPlayer->getBet(betId, ep);
        if (pBet == nullptr)
        {
            ep.prepend(diagPrefix("betAmountLimits", "retrieve existing bet"));
            return Gen::ReturnCode::Fail;
        }
        limits.currentAmount = oddsBet ? pBet->oddsAmount() : pBet->contractAmount();
        if (oddsBet && contractAmount == 0)
            contractAmount = pBet->contractAmount();
    }
    else
        limits.currentAmount = 0;

    limits.minimum = 0;
    limits.maximum = 0;
    limits.increment = 1;
    const auto modelLimits = Gbl::pTable->getBetAmountLimits(
        betName, pivot, oddsBet, contractAmount);
    limits.minimum = modelLimits.minimum;
    limits.maximum = modelLimits.maximum;
    limits.increment = modelLimits.increment;
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetOffComeOutRoll(
    const Craps::BetId& betId,
    bool& offComeOutRoll,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betOffComeOutRoll", "retrieve comeout roll flag"));
        return Gen::ReturnCode::Fail;
    }
    offComeOutRoll = pBet->offComeOutRoll();
    return Gen::ReturnCode::Success;
    
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetHardwayWorking(
    const Craps::BetId& betId,
    bool& hardwayWorking,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betHardwayWorking", "retrieve hardway working flag"));
        return Gen::ReturnCode::Fail;
    }
    hardwayWorking = pBet->hardwayWorking();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetDistance(
    const Craps::BetId& betId,
    unsigned& distance,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betDistance", "retrieve distance"));
        return Gen::ReturnCode::Fail;
    }
    distance = pBet->distance();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetWhenCreated(
    const Craps::BetId& betId,
    Gen::Timepoint& whenCreated,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betWhenCreated", "retrieve when created"));
        return Gen::ReturnCode::Fail;
    }
    whenCreated = pBet->whenCreated();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readBetWhenDecided(
    const Craps::BetId& betId,
    Gen::Timepoint& whenDecided,
    Gen::ErrorPass& ep)
{
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr)
    {
        ep.prepend(diagPrefix("betWhenDecided", "retrieve when decided"));
        return Gen::ReturnCode::Fail;
    }
    whenDecided = pBet->whenDecided();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------
//
// Table related
//
//----------------------------------------------------------------

std::string
CrapsReaders::readTableName()
{
    Craps::TableId tid;
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep);

    auto pTable = Gbl::pTableMgr->getTable(tid, ep);
    assert(pTable);
    return pTable->getTableName();
}

//----------------------------------------------------------------
//
// What the user's buddies do when the user changes tables.
//
BuddyFollow
CrapsReaders::readBuddyFollow()
{
    return Gbl::pPlayerMgr->userPrefs().buddyFollow();
}

//----------------------------------------------------------------

CrapsReaders::TableMinMaxRules
CrapsReaders::readTableMinMaxRules()
{
    Craps::TableId tid;
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep);

    auto pTable = Gbl::pTableMgr->getTable(tid, ep);
    assert(pTable);
    TableMinMaxRules rules{.minLineBet = pTable->getMinLineBet(),
                           .maxLineBet = pTable->getMaxLineBet(),
                           .maxOdds    = pTable->getMaxOdds()};
    return rules;
}

//----------------------------------------------------------------

Craps::TableRules
CrapsReaders::readTableRules()
{
    Craps::TableId tid;
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep);

    auto pTable = Gbl::pTableMgr->getTable(tid, ep);
    assert(pTable);
    return pTable->getTableRules();
}

//----------------------------------------------------------------

Gen::Money
CrapsReaders::readHouseBalance()
{
    Craps::TableId tid;
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep);

    auto pTable = Gbl::pTableMgr->getTable(tid, ep);
    assert(pTable);
    return pTable->getBalance();
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableNumPlayers(
    const Craps::TableId& tableId,
    unsigned& numPlayers,
    Gen::ErrorPass& ep)
{
    auto pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableNumPlayers", "retrieve num players"));
        return Gen::ReturnCode::Fail;
    }
    numPlayers = pTable->getNumPlayers();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTablePoint(
    const Craps::TableId& tableId,
    unsigned& point,
    Gen::ErrorPass& ep)
{
    auto pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tablePoint", "retrieve point"));
        return Gen::ReturnCode::Fail;
    }
    point = pTable->getPoint();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableCurrentRoll(
    const Craps::TableId& tableId,
    Craps::Dice& dice,
    Gen::ErrorPass& ep)
{
    auto pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableCurrentRoll", "retrieve current roll"));
        return Gen::ReturnCode::Fail;
    }
    dice = pTable->getCurrentRoll();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableNumRolls(
    const Craps::TableId& tableId,
    unsigned& numRolls,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableNumRolls", "retrieve num rolls"));
        return Gen::ReturnCode::Fail;
    }
    numRolls = pTable->getNumRolls();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableAmountOnTable(
    const Craps::TableId& tableId,
    Gen::Money& amount,
    Gen::ErrorPass& ep)
{
    auto pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableAmountOnTable", "retrieve amount"));
        return Gen::ReturnCode::Fail;
    }
    amount = pTable->getAmountOnTable();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableNumBetsOnTable(
    const Craps::TableId& tableId,
    unsigned& numBets,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableNumBetsOnTable", "retrieve num bets"));
        return Gen::ReturnCode::Fail;
    }
    numBets = pTable->getNumBetsOnTable();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTablePlayers(
    const Craps::TableId& tableId,
    Craps::PlayerIds& playerIds,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tablePlayers", "retrieve table players"));
        return Gen::ReturnCode::Fail;
    }
    const auto playerPtrs  = pTable->getPlayers();
    for (const auto p : playerPtrs)
    {
        playerIds.push_back(p->getPlayerId());
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableCurrentShooter(
    const Craps::TableId& tableId,
    Craps::PlayerId& playerId,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableCurrentShooter", "retrieve current shooter"));
        return Gen::ReturnCode::Fail;
    }
    Craps::Player* pShooter = pTable->getCurrentShooter();
    if (pShooter == nullptr)
    {
        ep.setDescription("There is no current shooter.");
        ep.prepend(diagPrefix("tableCurrentShooter", "retrieve current shooter"));
        return Gen::ReturnCode::Fail;
    }
    playerId = pShooter->getPlayerId();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableRecentRolls(
    const Craps::TableId& tableId,
    Craps::RecentRolls& recentRolls,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableRecentRolls", "retrieve recent rolls"));
        return Gen::ReturnCode::Fail;
    }
    recentRolls = pTable->getRecentRolls();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableCurrentStats(
    const Craps::TableId& tableId,
    Craps::TableStats& currentTableStats,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableCurrentStats", "retrieve current stats"));
        return Gen::ReturnCode::Fail;
    }
    currentTableStats = pTable->getCurrentStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableAlltimeStats(
    const Craps::TableId& tableId,
    Craps::TableStats& alltimeTableStats,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableAlltimeStats", "retrieve alltime stats"));
        return Gen::ReturnCode::Fail;
    }
    alltimeTableStats = pTable->getAlltimeStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableCurrentStatsBank(
    const Craps::TableId& tableId,
    Craps::BankStats& currentStatsBank,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableCurrentStatsBank", "retrieve current bank stats"));
        return Gen::ReturnCode::Fail;
    }
    currentStatsBank = pTable->getBankCurrentStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableAlltimeStatsBank(
    const Craps::TableId& tableId,
    Craps::BankStats& alltimeStatsBank,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableAlltimeStatsBank", "retrieve alltime bank stats"));
        return Gen::ReturnCode::Fail;
    }
    alltimeStatsBank = pTable->getBankAlltimeStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableLastRollStats(
    const Craps::TableId& tableId,
    Craps::LastRollStats& lastRollStats,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableLastRollStats", "retrieve last roll stats"));
        return Gen::ReturnCode::Fail;
    }
    lastRollStats = pTable->getLastRollStats();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableStatsSnapshot(
    const Craps::TableId& tableId,
    TableStatsSnapshot& snapshot,
    Gen::ErrorPass& ep)
{
    return Gbl::pTableMgr->readStatsSnapshot(tableId, snapshot, ep);
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableSessionHistory(
    const Craps::TableId& tableId,
    Craps::SessionHistory::Sessions& tableSessionHistory,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableSessionHistory", "retrieve session history"));
        return Gen::ReturnCode::Fail;
    }
    tableSessionHistory = pTable->getSessionHistory();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableIsComeOutRoll(
    const Craps::TableId& tableId,
    bool& isComeOutRoll,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableComeOutRoll", "retrieve come out roll flag"));
        return Gen::ReturnCode::Fail;
    }
    isComeOutRoll = pTable->isComeOutRoll();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableIsBettingOpen(
    const Craps::TableId& tableId,
    bool& isBettingOpen,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableBettingOpen", "retrieve betting opne flag"));
        return Gen::ReturnCode::Fail;
    }
    isBettingOpen = pTable->isBettingOpen();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableHaveBet(
    const Craps::TableId& tableId,
    const Craps::BetId& betId,
    bool& haveBet,
    Gen::ErrorPass& ep)
{
    Craps::CrapsTable* pTable = Gbl::pTableMgr->getTable(tableId, ep);
    if (pTable == nullptr)
    {
        ep.prepend(diagPrefix("tableHaveBet", "retrieve table bet"));
        return Gen::ReturnCode::Fail;
    }
    auto pBet = Gbl::pTable->getBet(betId, ep);
    haveBet = (pBet != nullptr);
    return Gen::ReturnCode::Success;    
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::readTableHavePlayer(
    const Craps::TableId& tableId,
    const Craps::PlayerId& playerId,
    bool& havePlayer,
    Gen::ErrorPass& ep)
{
    auto pTable  = Gbl::pTableMgr->getTable  (tableId,  ep);
    auto pPlayer = Gbl::pPlayerMgr->getPlayer(playerId, ep);
    if (pTable == nullptr || pPlayer == nullptr)
    {
        ep.prepend(diagPrefix("tableHavePlayer", "retrieve table player"));
        return Gen::ReturnCode::Fail;
    }
    havePlayer = pTable->havePlayer(pPlayer);
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

const TableManifest::TableList&
CrapsReaders::readTableList()
{
    return Gbl::pTableMgr->getTableList();
}

//----------------------------------------------------------------
//
// Last Fill
//
//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::getLastFill(
    LastFill::LastFillEntry& lfe,
    Gen::ErrorPass& ep)
{
    if (Gbl::pPlayerMgr->userPrefs().lastFill().getLastFill(lfe)
        == Gen::ReturnCode::Fail)
    {
        ep.setDescription("No such last fill entry exists.");
        return Gen::ReturnCode::Fail;
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------
//
// QuickBets
//
//----------------------------------------------------------------

std::vector<BetPlan>
CrapsReaders::readQuickBets()
{
    return Gbl::pPlayerMgr->userPrefs().quickBets().plans();
}

//----------------------------------------------------------------

bool
CrapsReaders::readBetFlagLook(const Craps::BetId& betId, FlagLook& look)
{
    Gen::ErrorPass ep;
    auto pBet = Gbl::pTable->getBet(betId, ep);
    if (pBet == nullptr) return false;

    look.flaggable    = pBet->canTakeFlag();
    look.liveNextRoll = pBet->isLiveNextRoll(Gbl::pTable->getPoint());
    look.nonDefault   = !pBet->flagsAreDefault();
    return true;
}

//----------------------------------------------------------------

std::vector<CrapsReaders::FlagBet>
CrapsReaders::readFlagBets()
{
    std::vector<FlagBet> result;
    Craps::Player* pPlayer = Gbl::pPlayerMgr->getUserPlayer();
    if (pPlayer == nullptr)
    {
        return result;
    }
    for (const auto& bet : pPlayer->getBets())
    {
        if (!bet->canTakeFlag()) continue;
        FlagBet fb;
        fb.betId    = bet->betId();
        fb.category = BetFlags::categoryOf(bet->betName());
        fb.label    = BetFlags::betLabel(*bet);
        fb.flags    = BetFlags::flagText(*bet);
        result.push_back(std::move(fb));
    }
    return result;
}

//----------------------------------------------------------------

AutoOdds
CrapsReaders::readAutoOdds()
{
    return Gbl::pPlayerMgr->userPrefs().autoOdds();
}

//----------------------------------------------------------------
//
// Program related
//
//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::getActiveCrapsTable(
    Craps::TableId& tableId,
    Gen::ErrorPass& ep)
{
    auto* t = Gbl::pTable;
    if (t == nullptr)
    {
        ep.setDescription("CrapsReaders::getActiveCrapsTable(): nullptr for active table. Coding error.");
        return Gen::ReturnCode::Fail;
    }
    tableId = t->getTableId();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

Gen::ReturnCode
CrapsReaders::getUserPlayer(
    Craps::PlayerId& playerId,
    Gen::ErrorPass& ep)
{
    auto* p = Gbl::pPlayerMgr->getUserPlayer();
    if (p == nullptr)
    {
        EP_SET(ep, Gen::ErrorPass::ErrorName::NotFoundError,
                   Gen::ErrorPass::ErrorType::ProgrammingError,
                   Gen::ErrorPass::Severity::Critical,
                  "CrapsReaders::getUserPlayer(): "
                  "nullptr for UserPlayer. Coding error.");
        return Gen::ReturnCode::Fail;
    }
    playerId = p->getPlayerId();
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

std::string
CrapsReaders::getUserPlayerName()
{
    auto* p = Gbl::pPlayerMgr->getUserPlayer();
    if (p == nullptr)
    {
        return "getUserPlayerName():Error";
    }
    return p->getName();
}

//----------------------------------------------------------------

RollHistoryFormat
CrapsReaders::readRollHistoryFormat()
{
    return Gbl::pConfigMgr->rollHistoryFormat();
}

//----------------------------------------------------------------

const MoneyTrail&
CrapsReaders::readMoneyTrail()
{
    return MoneyRecorder::instance().trail();
}

//----------------------------------------------------------------

AnimationSpeed
CrapsReaders::readAnimationSpeed()
{
    return Gbl::pConfigMgr->animationSpeed();
}

//----------------------------------------------------------------

BuddyRollSettings
CrapsReaders::readBuddyRollSettings()
{
    return Gbl::pConfigMgr->buddyRollSettings();
}

//----------------------------------------------------------------

const Craps::PlayerId&
CrapsReaders::getUserPlayerId()
{
    auto* p = Gbl::pPlayerMgr->getUserPlayer();
    assert(p && "getUserPlayerName():Error");
    return p->getPlayerId();
}

//----------------------------------------------------------------

// Private helper
std::string
CrapsReaders::diagPrefix(
    const std::string& funcName,
    const std::string& unableToWhat)
{
    std::string d = "CrapsReaders::" + funcName + 
                    "(): unable to " + unableToWhat + "; ";
    return d;
}

//----------------------------------------------------------------


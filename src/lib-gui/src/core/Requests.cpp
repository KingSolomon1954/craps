//----------------------------------------------------------------
//
// File: Requests.cpp
//
//----------------------------------------------------------------

#include <gui/core/Requests.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>
#include <chrono>
#include <optional>

using namespace Gui;

namespace {

//----------------------------------------------------------------

void
sendBet(const BetOrder& bet, const std::string& userId)
{
    if (bet.place().isProgressive())
    {
        Ctrl::ReqMakeProgressiveBet request;
        request.playerId = userId;
        request.kind     = bet.progressive;
        request.number   = bet.number;
        request.wager    = bet.total;
        Gen::EventManager::instance().publish(request);
        return;
    }
    if (bet.odds)
    {
        Ctrl::ReqOddsBet request;
        request.playerId   = userId;
        request.betId      = bet.betId;
        request.oddsAmount = bet.total;
        Gen::EventManager::instance().publish(request);
        return;
    }
    Ctrl::ReqMakeBet request;
    request.playerId       = userId;
    request.betName        = bet.name;
    request.pivot          = bet.number;
    request.contractAmount = bet.total;
    Gen::EventManager::instance().publish(request);
}

//----------------------------------------------------------------

void
sendRemoval(const BetOrder& bet, const std::string& userId)
{
    if (bet.place().isProgressive())
    {
        Ctrl::ReqRemoveProgressiveBet request;
        request.playerId      = userId;
        request.progressiveId = bet.betId;
        Gen::EventManager::instance().publish(request);
        return;
    }
    Ctrl::ReqRemoveBet request;
    request.playerId = userId;
    request.betId    = bet.betId;
    Gen::EventManager::instance().publish(request);
}

//----------------------------------------------------------------
//
// The odds are a bet of their own in a QuickBet.
//
void
saveQuickBet(const BetOrder& bet, const QuickBetOrder& where, const std::string& userId)
{
    using Action = Ctrl::ReqEditQuickBets::Action;
    Ctrl::ReqEditQuickBets request;
    request.playerId     = userId;
    request.action       = where.isNew ? Action::Create : Action::AddBet;
    request.name         = where.entry;
    request.spec.betName = bet.name;
    request.spec.pivot   = bet.number;
    request.spec.amount  = bet.total;
    request.spec.progressive = bet.progressive;
    Gen::EventManager::instance().publish(request);
    if (where.odds == 0) return;
    request.action      = Action::AddBet;
    request.spec.isOdds = true;
    request.spec.amount = where.odds;
    Gen::EventManager::instance().publish(request);
}

//----------------------------------------------------------------

void
editQuickBet(Ctrl::ReqEditQuickBets::Action action, const QuickBetOrder& change,
             const std::string& userId)
{
    Ctrl::ReqEditQuickBets request;
    request.playerId = userId;
    request.action   = action;
    request.name     = change.entry;
    request.newName  = change.newName;
    request.index    = change.index;
    request.amount   = change.amount;
    Gen::EventManager::instance().publish(request);
}

//----------------------------------------------------------------

void
sendManage(Ctrl::PlayerAction action, const PlayerOrder& player)
{
    Ctrl::ReqManagePlayer request;
    request.action   = action;
    request.playerId = player.id;
    request.name     = player.name;
    request.description = player.about;
    Gen::EventManager::instance().publish(request);
}

} // namespace

//----------------------------------------------------------------

void
Gui::sendRequest(const TableAction& action, const std::string& userId)
{
    switch (action.what)
    {
        case TableAction::What::Nothing:
            return;
        case TableAction::What::Bet:
            sendBet(action.bet, userId);
            return;
        case TableAction::What::RemoveBet:
            sendRemoval(action.bet, userId);
            return;
        case TableAction::What::TakeDownAll:
        {
            Ctrl::ReqTakeDownAllBets request;
            request.playerId = userId;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SetFlags:
        {
            using Scope = Ctrl::BetFlags::Scope;
            Ctrl::ReqSetBetFlags request;
            request.playerId = userId;
            request.scope    = action.flags.allBets ? Scope::All : Scope::Bet;
            request.betId    = action.flags.allBets ? 0 : action.bet.betId;
            request.change   = action.flags.change;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SetAutoOdds:
        {
            Ctrl::ReqEditAutoOdds request;
            request.playerId = userId;
            request.action   = Ctrl::ReqEditAutoOdds::Action::Set;
            request.betName  = action.bet.name;
            request.point    = action.autoOdds.point;
            request.multiple = action.autoOdds.multiple;
            request.amount   = action.autoOdds.amount;
            request.maxOdds  = action.autoOdds.most;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SwitchAutoOdds:
        case TableAction::What::PresetAutoOdds:
        case TableAction::What::ClearAutoOdds:
        {
            using Action = Ctrl::ReqEditAutoOdds::Action;
            Ctrl::ReqEditAutoOdds request;
            request.playerId = userId;
            request.enabled  = action.autoOdds.on;
            request.action   =
                action.what == TableAction::What::SwitchAutoOdds ? Action::SetEnabled :
                action.what == TableAction::What::PresetAutoOdds ? Action::Preset345 :
                                                                   Action::Clear;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::ApplyQuickBet:
        {
            Ctrl::ReqApplyQuickBets request;
            request.playerId = userId;
            request.name     = action.quickBet.entry;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SaveQuickBet:
            saveQuickBet(action.bet, action.quickBet, userId);
            return;
        case TableAction::What::RenameQuickBet:
            editQuickBet(Ctrl::ReqEditQuickBets::Action::Rename, action.quickBet, userId);
            return;
        case TableAction::What::DeleteQuickBet:
            editQuickBet(Ctrl::ReqEditQuickBets::Action::Delete, action.quickBet, userId);
            return;
        case TableAction::What::SetQuickBetAmount:
            editQuickBet(Ctrl::ReqEditQuickBets::Action::SetAmount, action.quickBet, userId);
            return;
        case TableAction::What::RemoveFromQuickBet:
            editQuickBet(Ctrl::ReqEditQuickBets::Action::RemoveBet, action.quickBet, userId);
            return;
        case TableAction::What::SetRollFormat:
        {
            Ctrl::ReqSetRollHistoryFormat request;
            request.format = action.rollFormat;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SetAnimationSpeed:
        {
            Ctrl::ReqSetAnimationSpeed request;
            request.speed = action.animationSpeed;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SwitchPlayer:
        {
            Ctrl::ReqSwitchPlayer request;
            request.playerId = action.player.id;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::RenamePlayer:
            sendManage(Ctrl::PlayerAction::Rename, action.player);
            return;
        case TableAction::What::BuddyJoins:
            sendManage(Ctrl::PlayerAction::BuddyJoins, action.player);
            return;
        case TableAction::What::BuddyLeaves:
            sendManage(Ctrl::PlayerAction::BuddyLeaves, action.player);
            return;
        case TableAction::What::CreatePlayer:
            sendManage(Ctrl::PlayerAction::Create, action.player);
            return;
        case TableAction::What::DeletePlayer:
            sendManage(Ctrl::PlayerAction::Delete, action.player);
            return;
        case TableAction::What::BuddyPlays:
            sendManage(Ctrl::PlayerAction::BuddyPlays, action.player);
            return;
        case TableAction::What::BuddyWatches:
            sendManage(Ctrl::PlayerAction::BuddyWatches, action.player);
            return;
        case TableAction::What::SwitchTable:
        {
            Ctrl::ReqSwitchTable request;
            request.tableId       = action.table.id;
            request.buddiesFollow = action.table.buddiesFollow;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SetBuddyFollow:
        {
            Ctrl::ReqSetBuddyFollow request;
            request.value = action.table.follow;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::SetBuddyRolls:
        {
            Ctrl::ReqSetBuddyRollSettings request;
            request.settings = action.buddyRolls;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::PauseBuddyRolls:
        {
            Ctrl::ReqSetPaused request;
            request.kind   = Ctrl::PauseKind::User;
            request.paused = action.pause;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::Undo:
        {
            Ctrl::ReqUndoBet request;
            request.playerId = userId;
            Gen::EventManager::instance().publish(request);
            return;
        }
        case TableAction::What::Roll:
            Gen::EventManager::instance().publish(Ctrl::ReqRollDice{});
            return;
        case TableAction::What::Quit:
            Gen::EventManager::instance().publish(Ctrl::ReqTerminate{});
            return;
    }
}

//----------------------------------------------------------------

void
Gui::holdCountdown(bool hold)
{
    Ctrl::ReqSetPaused request;
    request.kind   = Ctrl::PauseKind::Surface;
    request.paused = hold;
    Gen::EventManager::instance().publish(request);
}

//----------------------------------------------------------------

void
Gui::readyForRoll()
{
    Gen::EventManager::instance().publish(Ctrl::ReqReadyForRoll{});
}

//----------------------------------------------------------------

void
Gui::userActive()
{
    using Clock = std::chrono::steady_clock;
    static std::optional<Clock::time_point> last;
    const auto now = Clock::now();
    if (last && now - *last < std::chrono::seconds(1)) return;
    last = now;
    Gen::EventManager::instance().publish(Ctrl::ReqUserActive{});
}

//----------------------------------------------------------------

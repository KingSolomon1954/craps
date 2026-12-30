//----------------------------------------------------------------
//
// File: Requests.cpp
//
//----------------------------------------------------------------

#include <gui/core/Requests.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>

using namespace Gui;

namespace {

//----------------------------------------------------------------

void
sendBet(const BetOrder& bet, const std::string& userId)
{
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
    }
}

//----------------------------------------------------------------

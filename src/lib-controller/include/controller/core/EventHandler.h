//----------------------------------------------------------------
//
// File: EventHandler.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoRoller.h>
#include <controller/automation/BuddyRunner.h>
#include <controller/core/GameEvents.h>
#include <craps/CrapsTypes.h>

namespace Ctrl {

class EventHandler
{
public:
    /// @name Lifecycle
    /// @{
    EventHandler();
   ~EventHandler() = default;
    /// @}

    /// @name Modifiers
    /// @{
    /// @}

    /// @name Observers
    /// @{
    /// @}

private:
    void onReqMakeBet  (const Ctrl::ReqMakeBet& ev)       const;
    void onReqOddsBet  (const Ctrl::ReqOddsBet& ev)       const;
    void onReqRemoveBet(const Ctrl::ReqRemoveBet& ev)     const;
    void onReqMakeProgressiveBet  (const Ctrl::ReqMakeProgressiveBet& ev)   const;
    void onReqRemoveProgressiveBet(const Ctrl::ReqRemoveProgressiveBet& ev) const;
    void onReqTakeDownAllBets(const Ctrl::ReqTakeDownAllBets& ev) const;
    void onReqUndoBet(const Ctrl::ReqUndoBet& ev)         const;
    void onReqSetBetFlags(const Ctrl::ReqSetBetFlags& ev) const;
    void onReqApplyQuickBets(const Ctrl::ReqApplyQuickBets& ev) const;
    void onReqEditQuickBets(const Ctrl::ReqEditQuickBets& ev) const;
    void onReqEditAutoOdds(const Ctrl::ReqEditAutoOdds& ev) const;
    void onUslBettingOpened(const Ctrl::UslBettingOpened& ev) const;
    void runUserAutoOdds() const;
    void onReqRollDice (const Ctrl::ReqRollDice& ev)      const;
    void onReqSetAnimationSpeed(const Ctrl::ReqSetAnimationSpeed& ev) const;
    void onReqSetRollHistoryFormat(const Ctrl::ReqSetRollHistoryFormat& ev) const;
    void onReqSwitchPlayer(const Ctrl::ReqSwitchPlayer& ev) const;
    void onReqSwitchTable(const Ctrl::ReqSwitchTable& ev) const;
    void onReqSetBuddyFollow(const Ctrl::ReqSetBuddyFollow& ev) const;
    void onReqSetBuddyRollSettings(const Ctrl::ReqSetBuddyRollSettings& ev) const;
    void onReqManagePlayer(const Ctrl::ReqManagePlayer& ev) const;
    void onReqTerminate(const Ctrl::ReqTerminate& ev)     const;
    void onReqReadyForRoll(const Ctrl::ReqReadyForRoll& ev) const;
    void onReqSetPaused(const Ctrl::ReqSetPaused& ev)     const;
    void onReqUserActive(const Ctrl::ReqUserActive& ev)   const;
    void onReqAutoRollDue(const Ctrl::ReqAutoRollDue& ev) const;
    void setLastFill(const Craps::PlayerId& playerId,
                     const Craps::CrapsBet& bet, bool isOddsBet) const;

    mutable BuddyRunner buddyRunner_;
    mutable AutoRoller  autoRoller_;
};

/*-----------------------------------------------------------*//**

@class EventHandler

@brief Processes GameEvents for lib-controller

Has these responsibilities:

@li Listens/subscribes to specific GameEvents.
@li Listens for certain events (requests) from the View then,
@li Invokes functions in model/craps, obtaining function return results.
@li Converts results into a GameEvent and publishes them for View to obtain
@li Also listens for certain events from the Model/Craps that
    lib-controller needs to handle itself, e.g. UslHouseLowOnFunds.
@li Takes various actions depending on the Craps event.
@li When betting opens, runs the user's AutoOdds and then lets the buddies
    bet by their strategies (BuddyRunner).
*/

} // namespace Ctrl

//----------------------------------------------------------------

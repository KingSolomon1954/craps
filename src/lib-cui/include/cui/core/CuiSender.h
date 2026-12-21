//----------------------------------------------------------------
//
// File: CuiSender.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/EnumBetName.h>
#include <gen/MoneyUtils.h>
#include <craps/CrapsTypes.h>
#include <controller/core/GameEvents.h>

namespace Cui {

class CuiSender
{
public:
    /// @name Lifecycle
    /// @{
    CuiSender() = default;
   ~CuiSender() = default;
    static CuiSender& instance();
    /// @}

    /// @name Modifiers
    /// @{
    void reqTerminate();
    void reqReadyForRoll();                      ///< Dice landed, table at rest
    void reqSetPaused(Ctrl::PauseKind kind, bool paused);
    void reqUserActive();                        ///< A key was pressed
    Ctrl::CorrelationId reqSwitchPlayer(const Craps::PlayerId& playerId);
    Ctrl::CorrelationId reqSwitchTable(const Craps::TableId& tableId,
                                       bool buddiesFollow);
    void reqSetBuddyFollow(Ctrl::BuddyFollow value);
    Ctrl::CorrelationId reqManagePlayer(Ctrl::PlayerAction action,
                                        const Craps::PlayerId& playerId,
                                        const std::string& name,
                                        const std::string& description = "");
    void reqRollDice();
    void reqSetAnimationSpeed(Ctrl::AnimationSpeed speed);
    void reqSetBuddyRollSettings(const Ctrl::BuddyRollSettings& settings);
    void reqSetRollHistoryFormat(Ctrl::RollHistoryFormat format);
    Ctrl::CorrelationId reqMakeBet(const Craps::PlayerId& playerId,
                                   BetName betName,
                                   Gen::Money contractAmount,
                                   unsigned pivot);
    /// undoJoinsPrevious: part of the same undo step as the request
    /// before it, such as the 2nd and later removals of Remove All.
    Ctrl::CorrelationId reqRemoveBet(const Craps::PlayerId& playerId,
                                     Craps::BetId betId,
                                     bool undoJoinsPrevious = false);
    Ctrl::CorrelationId reqOddsBet(const Craps::PlayerId& playerId,
                                   Craps::BetId betId,
                                   Gen::Money oddsAmount,
                                   bool undoJoinsPrevious = false);
    /// Progressive bets. number is 0 for the kinds that take none.
    Ctrl::CorrelationId reqMakeProgressiveBet(const Craps::PlayerId& playerId,
                                              Craps::ProgressiveKind kind,
                                              unsigned number,
                                              Gen::Money wager);
    Ctrl::CorrelationId reqRemoveProgressiveBet(const Craps::PlayerId& playerId,
                                                unsigned progressiveId);
    Ctrl::CorrelationId reqUndoBet(const Craps::PlayerId& playerId);
    Ctrl::CorrelationId reqSetBetFlags(const Craps::PlayerId& playerId,
                                       Ctrl::BetFlags::Scope scope,
                                       Craps::BetId betId,
                                       Ctrl::BetFlags::Change change);
    Ctrl::CorrelationId reqApplyQuickBets(const Craps::PlayerId& playerId,
                                          const std::string& name);
    Ctrl::CorrelationId reqEditQuickBets(Ctrl::ReqEditQuickBets request);
    Ctrl::CorrelationId reqEditAutoOdds(Ctrl::ReqEditAutoOdds request);
    /// @}

    /// @name Observers
    /// @{
    /// @}
        
private:
};

/*-----------------------------------------------------------*//**

@class CuiSender

@brief Publishes CUI-originated requests to the application EventManager

Responsibilities of CuiSender:

@li Publishes events to Controller EventManager
@li OperationManager calls CuiSender as needed to form/send 
    events, e.g. reqMakeBet, reqRollDice, reqRemoveBet, ...
@li Converts operations into GameEvents.
*/

} // namespace Cui

//----------------------------------------------------------------

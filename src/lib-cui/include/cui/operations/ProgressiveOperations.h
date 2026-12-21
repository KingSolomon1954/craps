//----------------------------------------------------------------
//
// File: ProgressiveOperations.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/operations/Operation.h>
#include <craps/ProgressiveKind.h>
#include <craps/ProgressiveRules.h>
#include <gen/MoneyUtils.h>
#include <vector>

namespace Cui {

/// @brief Place a progressive bet
///
/// For a kind that takes a number, a list to pick it from comes first.
/// Then the wager is asked for and one request is sent. On success the
/// betting menus unwind to the table. The Message Area line comes from
/// the Player, as for any bet.
class MakeProgressiveBetOperation : public Operation
{
public:
    explicit MakeProgressiveBetOperation(Craps::ProgressiveKind kind);

    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
    void onText(bool accepted, const std::string& text) override;
    void onTextAction(const std::string& text) override;
    void onRspMakeProgressiveBet(
        const Ctrl::RspMakeProgressiveBet& rsp) override;

private:
    void askNumber();
    void askWager();
    void refuse(const std::string& why);

    Craps::ProgressiveKind  kind_;
    Craps::PlayerId         playerId_;
    Craps::ProgressiveRules rules_;
    unsigned                number_ = 0;
    std::vector<unsigned>   numbers_;    // What the list offered, by tag
};

/// @brief Take a progressive bet off the table
///
/// Lists the player's progressive bets and sends one request for the one
/// picked. A bet that is locked until the next come-out is listed too, so
/// the person sees why it cannot come down; the Controller refuses it.
class RemoveProgressiveBetOperation : public Operation
{
public:
    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
    void onRspRemoveProgressiveBet(
        const Ctrl::RspRemoveProgressiveBet& rsp) override;

private:
    Craps::PlayerId       playerId_;
    std::vector<unsigned> ids_;      // Progressive ids, by tag
};

} // namespace Cui

//----------------------------------------------------------------

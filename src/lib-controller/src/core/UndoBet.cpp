//----------------------------------------------------------------
//
// File: UndoBet.cpp
//
//----------------------------------------------------------------

#include <controller/core/BetFlags.h>
#include <controller/core/UndoBet.h>
#include <craps/EnumBetName.h>
#include <craps/Player.h>
#include <craps/ProgressiveMessages.h>
#include <gen/MoneyUtils.h>

using namespace Ctrl;

namespace {

//----------------------------------------------------------------
//
// "$10 Place 6 bet", "$10 PassLine bet with $20 odds"
//
std::string
betText(const Craps::CrapsBet& bet)
{
    std::string s = Gen::MoneyUtils::toString(bet.contractAmount()) + " " +
                    EnumBetName::toString(bet.betName());
    if (bet.pivot() != 0)
    {
        s += " " + std::to_string(bet.pivot());
    }
    s += " bet";
    if (bet.oddsAmount() > 0)
    {
        s += " with " + Gen::MoneyUtils::toString(bet.oddsAmount()) + " odds";
    }
    return s;
}

} // namespace

//----------------------------------------------------------------

UndoBetAdded::UndoBetAdded(Craps::BetPtr pBet)
    : pBet_(std::move(pBet))
{
}

//----------------------------------------------------------------

Gen::ReturnCode
UndoBetAdded::undo(Gen::ErrorPass& ep)
{
    // The bet was added, so take it down the normal way. That returns
    // its money and sends the events that clear it from the screens.
    auto result = pBet_->player().removeBet(pBet_->betId());
    if (!result)
    {
        ep = std::move(result).error();
        return Gen::ReturnCode::Fail;
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

std::string
UndoBetAdded::describe() const
{
    return "Took down your " + betText(*pBet_);
}

//----------------------------------------------------------------

UndoBetRemoved::UndoBetRemoved(Craps::BetPtr pBet)
    : pBet_(std::move(pBet))
{
}

//----------------------------------------------------------------

Gen::ReturnCode
UndoBetRemoved::undo(Gen::ErrorPass& ep)
{
    return pBet_->player().restoreBet(pBet_, ep);
}

//----------------------------------------------------------------

std::string
UndoBetRemoved::describe() const
{
    return "Put back your " + betText(*pBet_);
}

//----------------------------------------------------------------

UndoBetModifiedAmount::UndoBetModifiedAmount(Craps::BetPtr pBet)
    : pBet_(std::move(pBet))
    , prevState_(*pBet_)
{
}

//----------------------------------------------------------------

Gen::ReturnCode
UndoBetModifiedAmount::undo(Gen::ErrorPass& ep)
{
    return pBet_->player().restoreAmounts(pBet_, prevState_, ep);
}

//----------------------------------------------------------------

std::string
UndoBetModifiedAmount::describe() const
{
    return "Changed your bet back to " + betText(prevState_);
}

//----------------------------------------------------------------

UndoBetFlagsChanged::UndoBetFlagsChanged(Craps::BetPtr pBet)
    : pBet_(std::move(pBet))
    , standing_(pBet_->flagStanding())
    , oneRoll_(pBet_->flagOneRoll())
{
}

//----------------------------------------------------------------

Gen::ReturnCode
UndoBetFlagsChanged::undo(Gen::ErrorPass& ep)
{
    return pBet_->player().setBetFlags(pBet_, standing_, oneRoll_, ep);
}

//----------------------------------------------------------------

std::string
UndoBetFlagsChanged::describe() const
{
    return "Put back the flags of your " + BetFlags::betLabel(*pBet_) + " bet";
}

//----------------------------------------------------------------

UndoProgressiveAdded::UndoProgressiveAdded(Craps::Player& player,
        Craps::ProgressiveKind kind, unsigned number, Gen::Money wager)
    : player_(player), kind_(kind), number_(number), wager_(wager)
{
}

Gen::ReturnCode
UndoProgressiveAdded::undo(Gen::ErrorPass& ep)
{
    const auto* e = player_.getProgressiveBets().find(kind_, number_);
    if (e == nullptr)
    {
        EP_SET(ep, Gen::ErrorPass::ErrorName::NotFoundError,
               Gen::ErrorPass::ErrorType::ProcessingError,
               Gen::ErrorPass::Severity::Indeterminate,
               "That progressive bet is no longer on the table.");
        return Gen::ReturnCode::Fail;
    }
    auto result = player_.removeProgressiveBet(e->id);
    if (!result)
    {
        ep = std::move(result).error();
        return Gen::ReturnCode::Fail;
    }
    return Gen::ReturnCode::Success;
}

std::string
UndoProgressiveAdded::describe() const
{
    return "Took down your " + Gen::MoneyUtils::toString(wager_) + " " +
           Craps::ProgressiveMessages::label(kind_, number_) + " bet";
}

//----------------------------------------------------------------

UndoProgressiveModified::UndoProgressiveModified(Craps::Player& player,
        Craps::ProgressiveKind kind, unsigned number, Gen::Money previousWager)
    : player_(player), kind_(kind), number_(number)
    , previousWager_(previousWager)
{
}

Gen::ReturnCode
UndoProgressiveModified::undo(Gen::ErrorPass& ep)
{
    const auto* e = player_.getProgressiveBets().find(kind_, number_);
    if (e == nullptr)
    {
        EP_SET(ep, Gen::ErrorPass::ErrorName::NotFoundError,
               Gen::ErrorPass::ErrorType::ProcessingError,
               Gen::ErrorPass::Severity::Indeterminate,
               "That progressive bet is no longer on the table.");
        return Gen::ReturnCode::Fail;
    }
    return player_.restoreProgressiveWager(e->id, previousWager_, ep);
}

std::string
UndoProgressiveModified::describe() const
{
    return "Changed your " + Craps::ProgressiveMessages::label(kind_, number_) +
           " bet back to " + Gen::MoneyUtils::toString(previousWager_);
}

//----------------------------------------------------------------

UndoProgressiveRemoved::UndoProgressiveRemoved(Craps::Player& player,
        Craps::ProgressiveKind kind, unsigned number, Gen::Money wager)
    : player_(player), kind_(kind), number_(number), wager_(wager)
{
}

Gen::ReturnCode
UndoProgressiveRemoved::undo(Gen::ErrorPass& ep)
{
    auto result = player_.makeProgressiveBet(kind_, number_, wager_);
    if (!result)
    {
        ep = std::move(result).error();
        return Gen::ReturnCode::Fail;
    }
    return Gen::ReturnCode::Success;
}

std::string
UndoProgressiveRemoved::describe() const
{
    return "Put back your " + Gen::MoneyUtils::toString(wager_) + " " +
           Craps::ProgressiveMessages::label(kind_, number_) + " bet";
}

//----------------------------------------------------------------

void
UndoGroup::add(std::unique_ptr<UndoBet> change)
{
    changes_.push_back(std::move(change));
}

//----------------------------------------------------------------
//
// Last change first. Stops at the first one that fails. The ones undone
// before it stay undone; the caller reports the failure.
//
Gen::ReturnCode
UndoGroup::undo(Gen::ErrorPass& ep)
{
    while (!changes_.empty())
    {
        if (changes_.back()->undo(ep) == Gen::ReturnCode::Fail)
        {
            return Gen::ReturnCode::Fail;
        }
        changes_.pop_back();
    }
    return Gen::ReturnCode::Success;
}

//----------------------------------------------------------------

std::string
UndoGroup::describe() const
{
    if (changes_.size() == 1)
    {
        return changes_.front()->describe();
    }
    return "Undid " + std::to_string(changes_.size()) + " bet changes";
}

//----------------------------------------------------------------

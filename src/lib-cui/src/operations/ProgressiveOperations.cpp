//----------------------------------------------------------------
//
// File: ProgressiveOperations.cpp
//
//----------------------------------------------------------------

#include <cui/operations/ProgressiveOperations.h>
#include <cui/core/CuiSender.h>
#include <cui/managers/OperationManager.h>
#include <controller/core/CrapsReaders.h>
#include <craps/ProgressiveMessages.h>
#include <gen/Logger.h>
#include <algorithm>
#include <cctype>

using namespace Cui;
using Craps::ProgressiveKind;
using Craps::EnumProgressiveKind::needsNumber;
using Craps::EnumProgressiveKind::validNumber;
namespace PM = Craps::ProgressiveMessages;

//----------------------------------------------------------------
//
// Place a progressive bet
//

MakeProgressiveBetOperation::MakeProgressiveBetOperation(ProgressiveKind kind)
    : kind_(kind)
{
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::start()
{
    playerId_ = Ctrl::CrapsReaders::getUserPlayerId();
    rules_    = Ctrl::CrapsReaders::readTableRules().progressive;

    if (needsNumber(kind_))
    {
        askNumber();
        return;
    }

    const std::string why =
        Ctrl::CrapsReaders::readProgressiveCheck(playerId_, kind_, 0);
    if (!why.empty())
    {
        refuse(why);
        return;
    }
    askWager();
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::askNumber()
{
    numbers_.clear();
    std::vector<DialogPicker::Item> items;
    for (unsigned n = 4; n <= 10; ++n)
    {
        if (!validNumber(kind_, n)) continue;

        DialogPicker::Item item;
        item.playerId    = playerId_;
        item.tag         = numbers_.size();
        item.key         = n == 10 ? '0' : static_cast<char>('0' + n);
        item.text        = std::to_string(n);
        item.description = PM::ladderText(rules_.ladderFor(kind_, n));
        items.push_back(std::move(item));
        numbers_.push_back(n);
    }
    pickFrom(Craps::EnumProgressiveKind::displayName(kind_) + ": which number",
             std::move(items));
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::onPick(bool accepted, const Craps::PlayerId&,
                                    Craps::BetId, std::size_t tag)
{
    if (!accepted || tag >= numbers_.size())
    {
        finish();       // Cancelled; stay on the menu
        return;
    }

    number_ = numbers_[tag];
    const std::string why =
        Ctrl::CrapsReaders::readProgressiveCheck(playerId_, kind_, number_);
    if (!why.empty())
    {
        refuse(why);
        return;
    }
    askWager();
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::refuse(const std::string& why)
{
    showNotice("Bet is not permitted at this time", why);
    finish();
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::askWager()
{
    const auto& w = rules_.wager;
    const std::string title = PM::label(kind_, number_) + "  " +
        PM::ladderText(rules_.ladderFor(kind_, number_));
    const std::string prompt =
        "Wager (" + Gen::MoneyUtils::toStringNoCommas(w.minimum) + " to " +
        Gen::MoneyUtils::toStringNoCommas(w.maximum) + "): ";

    // Starts with the bet's own wager if it can still change, else the
    // last one used
    const Gen::Money prefill = Ctrl::CrapsReaders::readProgressivePrefill(
        playerId_, kind_, number_);

    // The key first, then a blank line, then how to read the payouts
    std::vector<std::string> notes = {"[q] Save to QuickBets", ""};
    for (auto& line : PM::ladderHelp(rules_.ladderFor(kind_, number_)))
        notes.push_back(std::move(line));

    const Craps::ProgressiveRules rules = rules_;
    askText(title, prompt, prefill == 0 ? "" : std::to_string(prefill), 7,
        [rules](const std::string& text) -> std::string
        {
            if (text.empty() ||
                !std::all_of(text.begin(), text.end(),
                    [](unsigned char c) { return std::isdigit(c) != 0; }))
                return "Enter a whole dollar amount.";
            return rules.checkWager(
                static_cast<Gen::Money>(std::stoul(text)));
        },
        std::move(notes),
        true,      // '.' cancels, as in the other amount entry
        'q');      // saves the bet to QuickBets, as in the bet amount dialog
}

//----------------------------------------------------------------
//
// [q]: save this bet to QuickBets. It is not placed; this operation is done
// and the save runs as an operation of its own.
//
void
MakeProgressiveBetOperation::onTextAction(const std::string& text)
{
    Ctrl::BetSpec spec;
    spec.progressive = kind_;
    spec.pivot       = number_;
    spec.amount      = static_cast<Gen::Money>(std::stoul(text));

    finish();
    OperationManager::instance().quickBetsSaveBet(spec);
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::onText(bool accepted, const std::string& text)
{
    if (!accepted)
    {
        finish();
        return;
    }

    const auto wager = static_cast<Gen::Money>(std::stoul(text));
    awaitResponse(CuiSender::instance().reqMakeProgressiveBet(
        playerId_, kind_, number_, wager));
}

//----------------------------------------------------------------

void
MakeProgressiveBetOperation::onRspMakeProgressiveBet(
    const Ctrl::RspMakeProgressiveBet& rsp)
{
    if (rsp.accepted) finishAtRoot();    // Unwind the betting menus
    else              showError(rsp.error, "Betting Error",
                                "Unable to Make Progressive Bet");
}

//----------------------------------------------------------------
//
// Take a progressive bet off the table
//

void
RemoveProgressiveBetOperation::start()
{
    using Reader = Ctrl::CrapsReaders;
    playerId_ = Reader::getUserPlayerId();

    Gen::ErrorPass ep;
    std::vector<Reader::ProgressiveBetInfo> bets;
    (void) Reader::readProgressiveBets(playerId_, bets, ep);

    if (bets.empty())
    {
        showNotice("No progressive bets",
                   "You have no progressive bets on the table.");
        finish();
        return;
    }

    ids_.clear();
    std::vector<DialogPicker::Item> items;
    for (const auto& b : bets)
    {
        DialogPicker::Item item;
        item.playerId    = playerId_;
        item.tag         = ids_.size();
        item.text        = PM::label(b.kind, b.number);
        item.note        = Gen::MoneyUtils::toStringNoCommas(b.wager);
        item.description = b.removable
            ? "count " + std::to_string(b.count)
            : "count " + std::to_string(b.count) +
              ", locked until the next come-out";
        items.push_back(std::move(item));
        ids_.push_back(b.id);
    }
    pickFrom("Remove Progressive Bets", std::move(items));
}

//----------------------------------------------------------------

void
RemoveProgressiveBetOperation::onPick(bool accepted, const Craps::PlayerId&,
                                      Craps::BetId, std::size_t tag)
{
    if (!accepted || tag >= ids_.size())
    {
        finish();
        return;
    }
    awaitResponse(CuiSender::instance().reqRemoveProgressiveBet(
        playerId_, ids_[tag]));
}

//----------------------------------------------------------------

void
RemoveProgressiveBetOperation::onRspRemoveProgressiveBet(
    const Ctrl::RspRemoveProgressiveBet& rsp)
{
    if (rsp.accepted) finishAtRoot();
    else              showError(rsp.error, "Betting Error",
                                "Unable to Remove Progressive Bet");
}

//----------------------------------------------------------------

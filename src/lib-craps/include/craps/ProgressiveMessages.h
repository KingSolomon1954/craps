//----------------------------------------------------------------
//
// File: ProgressiveMessages.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameMessage.h>
#include <craps/CrapsTypes.h>
#include <craps/ProgressiveBets.h>
#include <gen/MoneyUtils.h>
#include <string>
#include <vector>

namespace Craps {

/*-----------------------------------------------------------*//**

@namespace Craps::ProgressiveMessages

@brief The Message Area lines for progressive bets

Pure functions, so the wording is testable. Player publishes them as
UslGameMessage when it places, removes or settles a progressive bet.

*/
namespace ProgressiveMessages {

/// "PassLine Run", or "Place Run 6" for a bet on a number
std::string label(ProgressiveKind kind, unsigned number);

/// A payout in hundredths of a wager as "to 1" odds, without trailing
/// zeros: 470 is "4.7", 1100 is "11", 29 is "0.29"
std::string oddsText(unsigned centi);

/// A ladder's tiers on one line: "3:4.7 4:11 5:29 6:74", or with a royal
/// bonus "... royal 710"
std::string ladderText(const ProgressiveLadder& ladder);

/// How to read the ladder line, for the wager dialog. Uses the second tier
/// as the example, for a real one: "4:11 means reach a count of 4 and be
/// paid 11 to 1". A line on the bonus follows if the bet has one.
std::vector<std::string> ladderHelp(const ProgressiveLadder& ladder);

/// "Alice bets $10 on PassLine Run"
Ctrl::GameMessage placed(const PlayerId& id, const std::string& name,
                         ProgressiveKind kind, unsigned number,
                         Gen::Money wager);

/// "Alice changes PassLine Run from $5 to $10"
Ctrl::GameMessage changed(const PlayerId& id, const std::string& name,
                          ProgressiveKind kind, unsigned number,
                          Gen::Money from, Gen::Money to);

/// "Alice's Point Ratchet bet achieved a tier 1 payout (4.7 to 1)"
Ctrl::GameMessage tierReached(const PlayerId& id, const std::string& name,
                              const ProgressiveTierHit& hit);

/// A bet that ended, by a roll or because the player took it down.
///   wins:   "Alice wins $47 on PassLine Run, count 3"
///   loses:  "Alice loses $10 on PassLine Run, count 2"
///   Return: "Alice took down PassLine Run"
Ctrl::GameMessage ended(const PlayerId& id, const std::string& name,
                        const ProgressiveOutcome& outcome, bool takenDown);

} // namespace ProgressiveMessages
} // namespace Craps

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: Words.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/Hands.h>
#include <gui/model/ShownTable.h>
#include <functional>
#include <string>
#include <vector>

namespace Gui {

/// How the table screen words its numbers.
std::string signedMoney(int amount);              ///< "+$1,240", "-$70", "$0"
std::string betsOnTable(unsigned number, Gen::Money amount);  ///< "1 bet, $5"
std::string limits(const ShownTable& table);
std::string pays(const ShownTable::Pays& pays);   ///< "2 to 1", or nothing
std::string percent(unsigned part, unsigned total);          ///< "63.79%"
std::string percent(double part);                 ///< 0.4545 is "45.45%"
std::string handPartName(HandPart::Kind kind);
std::string rollWords(const ShownRoll& roll, Ctrl::RollHistoryFormat format);
std::string winsAndLosses(const ShownPlayer& player);   ///< "32.84% W, 67.16% L"
std::string betCounts(const ShownPlayer& player);       ///< "67, 22W, 45L"
std::string lastRoll(const ShownPlayer& player);        ///< "+$120, 300W, 180L"
int         lastRollNet(const ShownPlayer& player);
std::string betWords(const ShownBet& bet);        ///< "$10, odds $25"
std::string workingWords(const ShownBet& bet);    ///< Nothing when it just works

/// A progressive bet
std::string progressiveName(Craps::ProgressiveKind kind, unsigned number);  ///< "Place Run 6"
std::string progressiveCounts(Craps::ProgressiveKind kind);     ///< What it counts
std::string toOne(unsigned hundredths);                         ///< "4.7 to 1"
std::vector<std::string> progressiveWords(const ShownProgressive& bet);
std::vector<std::string> progressiveRules(const ShownLadder& ladder);  ///< In full
std::vector<std::string> ladderWords(const ShownLadder& ladder, unsigned count);

/// The bet at a location, for the tip
std::string offerName  (const ShownOffer& offer);  ///< "Come 6 odds"
std::string offerPays  (const ShownOffer& offer, const ShownTable& table);  ///< Can be two lines
std::string offerWins  (const ShownOffer& offer);
std::string offerLimits(const ShownOffer& offer);
std::string betTitle   (const ShownOffer& offer);  ///< "Come 6 Stats"
std::vector<std::string> betRules(const ShownOffer& offer, const ShownTable& table);
std::string expectedNet(const ShownBetStats& stats);   ///< "-$2.18"
bool        paysMore(const ShownTable::Pays& pays);  ///< More than even money

/// Breaks a text into as few lines as the widest allows, of about the same
/// length. The function gives the width of a word.
std::vector<std::string> foldEvenly(const std::string& text, float widest,
                                    const std::function<float(const std::string&)>& width);

} // namespace Gui

//----------------------------------------------------------------

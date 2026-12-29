//----------------------------------------------------------------
//
// File: Words.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownTable.h>
#include <string>

namespace Gui {

/// How the table screen words its numbers.
std::string signedMoney(int amount);              ///< "+$1,240", "-$70", "$0"
std::string betsOnTable(unsigned number, Gen::Money amount);  ///< "1 bet, $5"
std::string limits(const ShownTable& table);
std::string pays(const ShownTable::Pays& pays);   ///< "2 to 1", or nothing
std::string percent(unsigned part, unsigned total);          ///< "63.79%"
std::string rollWords(const ShownRoll& roll, Ctrl::RollHistoryFormat format);
std::string betWords(const ShownBet& bet);        ///< "$10, odds $25"

/// The bet at a location, for the tip
std::string offerName  (const ShownOffer& offer);  ///< "Come 6 odds"
std::string offerPays  (const ShownOffer& offer, const ShownTable& table);
std::string offerWins  (const ShownOffer& offer);
std::string offerLimits(const ShownOffer& offer);
bool        paysMore(const ShownTable::Pays& pays);  ///< More than even money

} // namespace Gui

//----------------------------------------------------------------

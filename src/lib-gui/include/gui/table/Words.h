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
bool        paysMore(const ShownTable::Pays& pays);  ///< More than even money

} // namespace Gui

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: Words.cpp
//
//----------------------------------------------------------------

#include <gui/table/Words.h>

using Gen::MoneyUtils::toString;

//----------------------------------------------------------------

std::string
Gui::signedMoney(int amount)
{
    // Through unsigned, so the smallest int has a positive too
    const unsigned size = amount < 0 ? 0u - static_cast<unsigned>(amount)
                                     : static_cast<unsigned>(amount);
    return (amount < 0 ? "-" : amount > 0 ? "+" : "") + toString(size);
}

//----------------------------------------------------------------

std::string
Gui::betsOnTable(unsigned number, Gen::Money amount)
{
    return std::to_string(number) + (number == 1 ? " bet, " : " bets, ") +
           toString(amount);
}

//----------------------------------------------------------------

std::string
Gui::limits(const ShownTable& table)
{
    return "Min " + toString(table.minBet) + "   Max " + toString(table.maxBet) +
           "   Odds " + std::to_string(table.maxOdds) + "x";
}

//----------------------------------------------------------------

std::string
Gui::pays(const ShownTable::Pays& p)
{
    if (p.to == 0) return "";
    return std::to_string(p.pays) + " to " + std::to_string(p.to);
}

//----------------------------------------------------------------

bool
Gui::paysMore(const ShownTable::Pays& p)
{
    return p.to != 0 && p.pays > p.to;
}

//----------------------------------------------------------------

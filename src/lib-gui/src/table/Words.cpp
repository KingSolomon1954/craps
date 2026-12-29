//----------------------------------------------------------------
//
// File: Words.cpp
//
//----------------------------------------------------------------

#include <gui/table/Words.h>
#include <format>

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

std::string
Gui::percent(unsigned part, unsigned total)
{
    const double value = total == 0 ? 0.0 :
        100.0 * static_cast<double>(part) / static_cast<double>(total);
    return std::format("{:.2f}%", value);
}

//----------------------------------------------------------------
//
// The same four formats as the console's roll history.
//
std::string
Gui::rollWords(const ShownRoll& roll, Ctrl::RollHistoryFormat format)
{
    const std::string total = std::to_string(roll.die1 + roll.die2);
    switch (format)
    {
        case Ctrl::RollHistoryFormat::Spaced:     return total;
        case Ctrl::RollHistoryFormat::Commas:     return total + ",";
        case Ctrl::RollHistoryFormat::DiceJoined:
            return std::format("{}({}{})", total, roll.die1, roll.die2);
        case Ctrl::RollHistoryFormat::DiceComma:
            return std::format("{}({},{})", total, roll.die1, roll.die2);
    }
    return total;
}

//----------------------------------------------------------------

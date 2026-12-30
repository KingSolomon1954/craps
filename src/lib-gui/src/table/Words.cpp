//----------------------------------------------------------------
//
// File: Words.cpp
//
//----------------------------------------------------------------

#include <gui/table/Words.h>
#include <algorithm>
#include <format>
#include <sstream>
#include <utility>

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

std::string
Gui::winsAndLosses(const ShownPlayer& player)
{
    const unsigned total = player.won + player.lost;
    return percent(player.won, total) + " W, " + percent(player.lost, total) + " L";
}

//----------------------------------------------------------------

std::string
Gui::betCounts(const ShownPlayer& player)
{
    return std::format("{}, {}W, {}L", player.won + player.lost, player.won,
                       player.lost);
}

//----------------------------------------------------------------

int
Gui::lastRollNet(const ShownPlayer& player)
{
    return static_cast<int>(player.lastWon) - static_cast<int>(player.lastLost);
}

//----------------------------------------------------------------

std::string
Gui::lastRoll(const ShownPlayer& player)
{
    return std::format("{}, {}W, {}L", signedMoney(lastRollNet(player)),
                       player.lastWon, player.lastLost);
}

//----------------------------------------------------------------

std::string
Gui::betWords(const ShownBet& bet)
{
    return toString(bet.amount) + (bet.odds ? ", odds " + toString(bet.odds) : "");
}

//----------------------------------------------------------------

std::string
Gui::workingWords(const ShownBet& bet)
{
    if (!bet.off && bet.flags.empty()) return "";
    return std::string(bet.odds ? "Odds " + std::string(bet.off ? "not " : "") + "working"
                                : bet.off ? "Not working" : "Working") +
           " on the next roll" +
           (bet.flags.empty() ? "" : " (" + bet.flags + ")");
}

//----------------------------------------------------------------

std::string
Gui::offerName(const ShownOffer& offer)
{
    const std::string number = offer.number ? " " + std::to_string(offer.number) : "";
    const std::string odds   = offer.odds ? " odds" : "";
    switch (offer.name)
    {
        case BetName::PassLine: return "Pass Line" + odds;
        case BetName::DontPass: return "Don’t Pass" + odds;
        case BetName::Come:     return "Come" + number + odds;
        case BetName::DontCome: return "Don’t Come" + number + odds;
        case BetName::Hardway:  return "Hard" + number;
        case BetName::AnySeven: return "Any Seven";
        case BetName::AnyCraps: return "Any Craps";
        case BetName::Any711:   return "7 or 11";
        case BetName::CandE:    return "C & E";
        default:                return EnumBetName::toString(offer.name) + number;
    }
}

//----------------------------------------------------------------
//
// C & E, Horn and World are several bets in one, and only one part wins.
//
std::string
Gui::offerPays(const ShownOffer& offer, const ShownTable& table)
{
    switch (offer.name)
    {
        case BetName::Field:
        {
            std::string words = "Pays 1 to 1";
            for (unsigned total : {2u, 3u, 4u, 9u, 10u, 11u, 12u})
            {
                if (!paysMore(table.field[total])) continue;
                words += ", " + pays(table.field[total]) + " on " + std::to_string(total);
            }
            return words;
        }
        case BetName::CandE:
            return "Half pays 7 to 1 on 2, 3 and 12,\nhalf pays 15 to 1 on 11";
        case BetName::Horn:
            return "A quarter on each: 2 and 12 pay 30 to 1,\n3 and 11 pay 15 to 1";
        case BetName::World:
            return "A fifth on each: 2 and 12 pay 30 to 1,\n3 and 11 pay 15 to 1, "
                   "7 pays 4 to 1";
        default:
            return "Pays " + pays(offer.pays);
    }
}

//----------------------------------------------------------------

std::string
Gui::offerWins(const ShownOffer& offer)
{
    const std::string point = std::to_string(offer.point);
    switch (offer.name)
    {
        case BetName::PassLine:
        case BetName::Come:
            if (offer.point != 0) return "Wins on " + point + ", loses on 7";
            return "Wins on 7 and 11, loses on 2, 3 and 12. Any other number has to "
                   "come again before a 7";
        case BetName::DontPass:
        case BetName::DontCome:
            if (offer.point != 0) return "Wins on 7, loses on " + point;
            return "Wins on 2 and 3, loses on 7 and 11, pushes on 12. After any other "
                   "number a 7 has to come first";
        case BetName::Place:
        case BetName::Buy:      return "Wins on " + point + ", loses on 7";
        case BetName::Lay:      return "Wins on 7, loses on " + point;
        case BetName::Hardway:  return "Wins on a pair, loses on 7 and any other " + point;
        case BetName::Field:    return "One roll. Loses on 5, 6, 7 and 8";
        case BetName::AnySeven: return "One roll. Wins on 7";
        case BetName::AnyCraps: return "One roll. Wins on 2, 3 and 12";
        case BetName::Any711:   return "One roll. Wins on 7 and 11";
        default:                return "One roll";
    }
}

//----------------------------------------------------------------

std::string
Gui::offerLimits(const ShownOffer& offer)
{
    return "Min " + toString(offer.minimum) + "   Max " + toString(offer.maximum) +
           (offer.multiple > 1 ? "   Multiples of " + toString(offer.multiple) : "");
}

//----------------------------------------------------------------
//
// The narrowest width that needs no more lines than the widest makes the
// lines about equal.
//
std::vector<std::string>
Gui::foldEvenly(const std::string& text, float widest,
                const std::function<float(const std::string&)>& width)
{
    std::vector<std::pair<std::string, float>> words;
    std::istringstream in(text);
    float longest = 0.0f;
    for (std::string word; in >> word; )
    {
        words.emplace_back(word, width(word));
        longest = std::max(longest, words.back().second);
    }

    const float space = width(" ");
    auto fold = [&](float limit)
    {
        std::vector<std::string> lines;
        float used = 0.0f;
        for (const auto& [word, size] : words)
        {
            if (lines.empty() || used + space + size > limit)
            {
                lines.push_back(word);
                used = size;
                continue;
            }
            lines.back() += " " + word;
            used += space + size;
        }
        return lines;
    };

    const std::size_t count = fold(widest).size();
    float low  = std::min(longest, widest);
    float high = widest;
    while (high - low > 1.0f)
    {
        const float middle = (low + high) / 2.0f;
        (fold(middle).size() > count ? low : high) = middle;
    }
    return fold(high);
}

//----------------------------------------------------------------

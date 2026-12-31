//----------------------------------------------------------------
//
// File: BetOdds.cpp
//
//----------------------------------------------------------------

#include <craps/BetOdds.h>
#include <craps/CrapsTypes.h>
#include <craps/OddsTables.h>
#include <cstdlib>
#include <numeric>

using namespace Craps;

namespace {

//----------------------------------------------------------------

unsigned
ways(unsigned total)
{
    return 6u - static_cast<unsigned>(std::abs(static_cast<int>(total) - 7));
}

//----------------------------------------------------------------

double
ratio(const OddsTables::OddsEntry& pays)
{
    return pays.denominator == 0 ? 0.0
        : static_cast<double>(pays.numerator) / pays.denominator;
}

//----------------------------------------------------------------
//
// A bet that stays until it wins or loses. The fee is part of a dollar.
//
BetOdds
lasting(unsigned winWays, unsigned loseWays, double pays, double feeOnWin = 0.0,
        double feeAlways = 0.0)
{
    const double all = winWays + loseWays;
    const unsigned common = std::gcd(winWays, loseWays);
    BetOdds odds;
    odds.winRate   = winWays / all;
    odds.profit    = odds.winRate * (pays - feeOnWin) - loseWays / all - feeAlways;
    odds.houseEdge = -odds.profit;
    odds.against   = loseWays / common;
    odds.infavor   = winWays / common;
    return odds;
}

//----------------------------------------------------------------

BetOdds
withCommission(unsigned winWays, unsigned loseWays, double pays,
               const TableRules::Commission& commission)
{
    using Rules = TableRules;
    const double part = commission.basisPoints / 10000.0;
    if (commission.collection == Rules::CommissionCollection::OnPlacement)
    {
        return lasting(winWays, loseWays, pays, 0.0, part);
    }
    return lasting(winWays, loseWays, pays,
                   commission.basis == Rules::CommissionBasis::OnWager ? part
                                                                       : part * pays);
}

//----------------------------------------------------------------
//
// A bet on one roll. The function gives the profit on a dollar for a total, and
// -1 when all of it is lost.
//
template<typename Profit>
BetOdds
oneRoll(Profit profit)
{
    unsigned winWays = 0;
    double   sum     = 0.0;
    for (unsigned total = 2; total <= 12; ++total)
    {
        const double each = profit(total);
        if (each > -1.0) winWays += ways(total);
        sum += each * ways(total);
    }
    BetOdds odds;
    odds.winRate   = winWays / 36.0;
    odds.profit    = sum / 36.0;
    odds.houseEdge = -odds.profit;
    return odds;
}

//----------------------------------------------------------------

BetOdds
single(unsigned winWays, double pays)
{
    return lasting(winWays, 36u - winWays, pays);
}

//----------------------------------------------------------------
//
// PassLine and Come, or the other side. 244 of 495 are won, and 949 of 1980 on
// the other side, where a 12 is a push.
//
BetOdds
line(bool dont, unsigned point)
{
    constexpr double doWin    = 244.0 / 495.0;
    constexpr double dontWin  = 949.0 / 1980.0;
    constexpr double dontLose = 976.0 / 1980.0;

    BetOdds odds;
    if (point != 0)
    {
        odds = dont ? lasting(6, ways(point), 1.0) : lasting(ways(point), 6, 1.0);
    }
    else
    {
        odds.winRate = dont ? dontWin / (dontWin + dontLose) : doWin;
        odds.profit  = 2.0 * odds.winRate - 1.0;
    }
    odds.houseEdge = dont ? dontLose - dontWin : 1.0 - 2.0 * doWin;
    return odds;
}

} // namespace

//----------------------------------------------------------------

BetOdds
BetOdds::of(BetName name, unsigned number, const TableRules& rules)
{
    using Tables = OddsTables;
    switch (name)
    {
        case BetName::PassLine:
        case BetName::Come:     return line(false, number);
        case BetName::DontPass:
        case BetName::DontCome: return line(true, number);
        case BetName::Place:
            return lasting(ways(number), 6, ratio(Tables::oddsPlace[number]));
        case BetName::Buy:
            return withCommission(ways(number), 6, ratio(Tables::oddsPass[number]),
                                  rules.buyCommission);
        case BetName::Lay:
            return withCommission(6, ways(number), ratio(Tables::oddsDont[number]),
                                  rules.layCommission);
        case BetName::Hardway:
            return lasting(1, ways(number) - 1 + 6, ratio(Tables::oddsHardway[number]));
        case BetName::AnyCraps: return single(4, 7.0);
        case BetName::AnySeven: return single(6, 4.0);
        case BetName::Any711:   return single(8, 3.0);
        case BetName::Field:
            return oneRoll([&](unsigned total)
            {
                if (total >= 5 && total <= 8) return -1.0;
                const TableRules::Payout& pays = rules.fieldPayouts[total];
                return static_cast<double>(pays.numerator) / pays.denominator;
            });
        case BetName::CandE:
            return oneRoll([](unsigned total)
            {
                return total == 11 ? (15.0 - 1.0) / 2.0
                     : CrapsNums.contains(total) ? (7.0 - 1.0) / 2.0 : -1.0;
            });
        case BetName::Horn:
            return oneRoll([](unsigned total)
            {
                return AceTwelveNums.contains(total)   ? (30.0 - 3.0) / 4.0
                     : ThreeElevenNums.contains(total) ? (15.0 - 3.0) / 4.0 : -1.0;
            });
        case BetName::World:
            return oneRoll([](unsigned total)
            {
                const double pays = ratio(Tables::oddsWorld[total]);
                return pays > 0.0 ? (pays - 4.0) / 5.0 : -1.0;
            });
        default:
            return {};
    }
}

//----------------------------------------------------------------

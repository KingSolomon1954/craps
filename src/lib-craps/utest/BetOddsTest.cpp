//----------------------------------------------------------------
//
// File: BetOddsTest.cpp
//
//----------------------------------------------------------------

#include <craps/BetOdds.h>
#include <craps/CrapsBet.h>
#include <craps/DecisionRecord.h>
#include <craps/Dice.h>
#include <craps/Player.h>
#include <doctest/doctest.h>
#include <gen/ErrorPass.h>
#include <gen/ReturnCode.h>
#include <memory>
#include <string>

using Craps::BetOdds;
using Craps::TableRules;

namespace {

TableRules
rules()
{
    TableRules r;
    for (unsigned total : {3u, 4u, 9u, 10u, 11u}) r.fieldPayouts[total] = {1, 1};
    r.fieldPayouts[2]  = {2, 1};
    r.fieldPayouts[12] = {3, 1};
    r.buyCommission = {.basisPoints = 500, .basis = TableRules::CommissionBasis::OnWager,
                       .minimum = 0};
    r.layCommission = {.basisPoints = 500, .basis = TableRules::CommissionBasis::OnWin,
                       .minimum = 0};
    return r;
}

// Every roll of the dice once, as the engine settles them. Enough dollars that
// nothing is rounded.
void
checkWithEngine(BetName name, unsigned number, const TableRules& r)
{
    constexpr Gen::Money amount = 12'000;
    const std::unique_ptr<Craps::Player> player(Craps::Player::createPlayer("Ivy"));
    unsigned won = 0, lost = 0;
    double   net = 0.0;
    for (unsigned d1 = 1; d1 <= 6; ++d1)
    {
        for (unsigned d2 = 1; d2 <= 6; ++d2)
        {
            Craps::CrapsBet bet(player.get(), name, amount, number);
            Craps::Dice dice;
            dice.set(d1, d2);
            Craps::DecisionRecord record;
            Gen::ErrorPass ep;
            REQUIRE(bet.testEvaluate(5, dice, r, record, ep) == Gen::ReturnCode::Success);
            if (!record.decision) continue;
            if (record.lose != 0) ++lost;
            else                  ++won;
            net += static_cast<double>(record.win) - static_cast<double>(record.lose);
        }
    }
    const std::string which = EnumBetName::toString(name) + std::to_string(number);
    CAPTURE(which);
    const BetOdds odds    = BetOdds::of(name, number, r);
    const double  decided = won + lost;
    CHECK(odds.winRate   == doctest::Approx(won / decided));
    CHECK(odds.profit    == doctest::Approx(net / decided / amount));
    CHECK(odds.houseEdge == doctest::Approx(-net / decided / amount));
    CHECK(odds.against * won == odds.infavor * lost);
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("BetOdds:the same as the engine pays over every roll of the dice")
{
    const TableRules r = rules();
    for (BetName name : {BetName::Field, BetName::AnyCraps, BetName::AnySeven,
                         BetName::Any711, BetName::CandE, BetName::Horn, BetName::World})
    {
        checkWithEngine(name, 0, r);
    }
    for (BetName name : {BetName::Place, BetName::Buy, BetName::Lay})
    {
        for (unsigned number : {4u, 5u, 6u, 8u, 9u, 10u}) checkWithEngine(name, number, r);
    }
    for (unsigned number : {4u, 6u, 8u, 10u}) checkWithEngine(BetName::Hardway, number, r);
}

//----------------------------------------------------------------

TEST_CASE("BetOdds:the well known house edges")
{
    const TableRules r = rules();
    const auto edge = [&](BetName name, unsigned number = 0)
    {
        return doctest::Approx(100.0 * BetOdds::of(name, number, r).houseEdge).epsilon(0.001);
    };
    CHECK(edge(BetName::PassLine)   == 1.4141);
    CHECK(edge(BetName::DontPass)   == 1.3636);
    CHECK(edge(BetName::Place, 6)   == 1.5152);
    CHECK(edge(BetName::Place, 10)  == 6.6667);
    CHECK(edge(BetName::Buy, 4)     == 1.6667);
    CHECK(edge(BetName::Lay, 4)     == 1.6667);
    CHECK(edge(BetName::Hardway, 6) == 9.0909);
    CHECK(edge(BetName::Field)      == 2.7778);      // 5.56 without 3 to 1 on 12
    CHECK(edge(BetName::CandE)      == 11.1111);
    CHECK(edge(BetName::Horn)       == 12.5);
    CHECK(edge(BetName::World)      == 13.3333);
}

//----------------------------------------------------------------

TEST_CASE("BetOdds:a line bet, from its first roll and once it has its number")
{
    // Follows the bet through its come out and its point
    double won = 0.0, dontWon = 0.0;
    const TableRules r = rules();
    for (unsigned total = 2; total <= 12; ++total)
    {
        const double ways = total < 8 ? total - 1.0 : 13.0 - total;
        if (total == 7 || total == 11)     won     += ways / 36.0;
        else if (total == 2 || total == 3) dontWon += ways / 36.0;
        else if (total != 12)
        {
            won     += ways / 36.0 * BetOdds::of(BetName::Come, total, r).winRate;
            dontWon += ways / 36.0 * BetOdds::of(BetName::DontCome, total, r).winRate;
        }
    }
    const BetOdds come = BetOdds::of(BetName::Come, 0, r);
    const BetOdds dont = BetOdds::of(BetName::DontCome, 0, r);
    CHECK(come.winRate == doctest::Approx(won));
    CHECK(come.profit  == doctest::Approx(-come.houseEdge));
    CHECK(dont.winRate == doctest::Approx(dontWon / (35.0 / 36.0)));   // Without the push
    CHECK(come.against == 0);

    const BetOdds six = BetOdds::of(BetName::Come, 6, r);
    CHECK(six.winRate   == doctest::Approx(5.0 / 11.0));
    CHECK(six.houseEdge == doctest::Approx(come.houseEdge));
    CHECK(six.against   == 6);
    CHECK(six.infavor   == 5);
}

//----------------------------------------------------------------

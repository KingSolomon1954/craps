//----------------------------------------------------------------
//
// File: StrategyTest.cpp
//
//----------------------------------------------------------------

#include <controller/PlayerPrefs.h>
#include <controller/Strategy.h>
#include <doctest/doctest.h>
#include <yaml-cpp/yaml.h>

using namespace Ctrl;

namespace {

const char* Sample = R"(
playing: true
plans:
  - name: DontLine
    bets:
      - { betName: DontPass, amount: 5u }
      - { betName: Any711, amount: 1u }
  - name: Fixed
    bets:
      - { betName: Place, pivot: 6, amount: 12 }
rules:
  - { trigger: ComeOut, action: { plan: DontLine } }
  - { trigger: EveryRoll, chance: 50, shooter: other, minBalance: 100, maxBets: 4, action: { autoOdds: true } }
  - { trigger: PointOn, action: { takeDown: true } }
limits: { stopWin: 300, stopLoss: 200 }
)";

} // namespace

//----------------------------------------------------------------

TEST_CASE("UnitBet::parseAmount")
{
    unsigned u = 9;
    Gen::Money d = 9;
    CHECK(UnitBet::parseAmount("5u", u, d).empty());
    CHECK(u == 5);
    CHECK(d == 0);
    CHECK(UnitBet::parseAmount("25", u, d).empty());
    CHECK(u == 0);
    CHECK(d == 25);
    CHECK(UnitBet::parseAmount("$25", u, d).empty());
    CHECK(d == 25);
    CHECK(UnitBet::parseAmount(" 3U ", u, d).empty());
    CHECK(u == 3);
    CHECK_FALSE(UnitBet::parseAmount("", u, d).empty());
    CHECK_FALSE(UnitBet::parseAmount("u", u, d).empty());
    CHECK_FALSE(UnitBet::parseAmount("0u", u, d).empty());
    CHECK_FALSE(UnitBet::parseAmount("5%", u, d).empty());
    CHECK_FALSE(UnitBet::parseAmount("-5", u, d).empty());
}

//----------------------------------------------------------------

TEST_CASE("Strategy: reads a sample")
{
    Strategy s;
    s.fromYAML(YAML::Load(Sample));
    CHECK(s.playing);
    REQUIRE(s.plans.size() == 2);
    CHECK(s.plans[0].name == "DontLine");
    REQUIRE(s.plans[0].bets.size() == 2);
    CHECK(s.plans[0].bets[0].betName == BetName::DontPass);
    CHECK(s.plans[0].bets[0].units == 5);
    CHECK(s.plans[1].bets[0].dollars == 12);
    CHECK(s.plans[1].bets[0].pivot == 6);

    REQUIRE(s.rules.size() == 3);
    CHECK(s.rules[0].trigger == Trigger::ComeOut);
    CHECK(s.rules[0].action == ActionKind::Plan);
    CHECK(s.rules[0].plan == "DontLine");
    CHECK(s.rules[1].chance == 50.0);
    CHECK(s.rules[1].shooter == ShooterIs::Other);
    CHECK(*s.rules[1].minBalance == 100);
    CHECK(*s.rules[1].maxBets == 4);
    CHECK(s.rules[1].action == ActionKind::AutoOdds);
    CHECK(s.rules[2].action == ActionKind::TakeDown);
    CHECK(*s.limits.stopWin == 300);
    CHECK(*s.limits.stopLoss == 200);
}

//----------------------------------------------------------------

TEST_CASE("Strategy: round trip")
{
    Strategy a;
    a.fromYAML(YAML::Load(Sample));
    Strategy b;
    b.fromYAML(YAML::Load(YAML::Dump(a.toYAML())));
    CHECK(YAML::Dump(a.toYAML()) == YAML::Dump(b.toYAML()));
    CHECK(b.rules.size() == 3);
    CHECK(b.plans[0].bets[0].units == 5);
}

//----------------------------------------------------------------

TEST_CASE("Strategy: forgiving")
{
    Strategy s;
    s.fromYAML(YAML::Load("[1, 2]"));
    CHECK(s.empty());
    CHECK_FALSE(s.playing);

    s.fromYAML(YAML::Load(R"(
playing: true
plans:
  - name: Good
    bets: [ { betName: PassLine, amount: 5u } ]
  - name: BadAmount
    bets: [ { betName: PassLine, amount: 5% } ]
  - name: NoBets
    bets: []
rules:
  - { trigger: Nonsense, action: { autoOdds: true } }
  - { trigger: ComeOut, action: { plan: Missing } }
  - { trigger: ComeOut, chance: 150, action: { autoOdds: true } }
  - { trigger: ComeOut, action: { plan: Good } }
)"));
    CHECK(s.playing);
    REQUIRE(s.plans.size() == 1);
    CHECK(s.plans[0].name == "Good");
    REQUIRE(s.rules.size() == 1);
    CHECK(s.rules[0].plan == "Good");

    s.fromYAML(YAML::Node());
    CHECK(s.empty());
    CHECK(s.plans.empty());
}

//----------------------------------------------------------------

TEST_CASE("PlayerPrefs: Automation is saved only when used, and round trips")
{
    PlayerPrefs p;
    const YAML::Node empty = p.toYAML();
    CHECK_FALSE(empty["Automation"]);

    p.automation().fromYAML(YAML::Load(Sample));
    const YAML::Node n = p.toYAML();
    REQUIRE(n["Automation"]);

    PlayerPrefs q;
    q.fromYAML(n);
    CHECK(q.automation().playing);
    CHECK(q.automation().rules.size() == 3);

    q.fromYAML(YAML::Node());
    CHECK(q.automation().empty());
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: StrategyTest.cpp
//
//----------------------------------------------------------------

#include <controller/automation/BuddyBrain.h>
#include <controller/core/PlayerPrefs.h>
#include <controller/automation/Strategy.h>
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

TEST_CASE("Strategy: a plan can hold progressive bets")
{
    const char* text = R"(
playing: true
plans:
  - name: Runs
    bets:
      - { betName: PassLine, amount: 5u }
      - { progressive: PassLineRun, amount: 1u }
      - { progressive: PlaceRun, pivot: 6, amount: 10 }
rules:
  - { trigger: ComeOut, action: { plan: Runs } }
)";
    Strategy a;
    a.fromYAML(YAML::Load(text));
    REQUIRE(a.plans.size() == 1);
    REQUIRE(a.plans[0].bets.size() == 3);
    CHECK_FALSE(a.plans[0].bets[0].isProgressive());
    CHECK(a.plans[0].bets[1].progressive == Craps::ProgressiveKind::PassLineRun);
    CHECK(a.plans[0].bets[2].progressive == Craps::ProgressiveKind::PlaceRun);
    CHECK(a.plans[0].bets[2].pivot == 6);

    Strategy b;
    b.fromYAML(YAML::Load(YAML::Dump(a.toYAML())));
    CHECK(YAML::Dump(a.toYAML()) == YAML::Dump(b.toYAML()));
    CHECK(b.plans[0].bets[1].progressive == Craps::ProgressiveKind::PassLineRun);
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

TEST_CASE("Strategy: reads and saves a cycle and a sitOut")
{
    Strategy a;
    a.fromYAML(YAML::Load(R"(
playing: true
plans:
  - name: Line
    bets: [ { betName: PassLine, amount: 5u } ]
rules:
  - { trigger: ComeOut, cycle: { bet: 3, sit: 2 }, action: { plan: Line } }
  - { trigger: PointOn, action: { plan: Line } }
sitOut: { bet: DontPass, after: 3, cycles: 2 }
)"));
    REQUIRE(a.rules.size() == 2);
    REQUIRE(a.rules[0].cycle);
    CHECK(a.rules[0].cycle->bet == 3);
    CHECK(a.rules[0].cycle->sit == 2);
    CHECK_FALSE(a.rules[1].cycle);
    REQUIRE(a.sitOut);
    CHECK(a.sitOut->bet    == BetName::DontPass);
    CHECK(a.sitOut->after  == 3);
    CHECK(a.sitOut->cycles == 2);

    Strategy b;
    b.fromYAML(YAML::Load(YAML::Dump(a.toYAML())));
    CHECK(YAML::Dump(a.toYAML()) == YAML::Dump(b.toYAML()));
    REQUIRE(b.rules[0].cycle);
    CHECK(b.rules[0].cycle->sit == 2);
    REQUIRE(b.sitOut);
    CHECK(b.sitOut->bet == BetName::DontPass);

    // Neither is written when not used
    Strategy c;
    c.fromYAML(YAML::Load(Sample));
    const std::string text = YAML::Dump(c.toYAML());
    CHECK(text.find("cycle")  == std::string::npos);
    CHECK(text.find("sitOut") == std::string::npos);
}

//----------------------------------------------------------------

TEST_CASE("Strategy: a bad cycle drops the rule and a bad sitOut is ignored")
{
    const char* head = R"(
playing: true
plans:
  - name: Line
    bets: [ { betName: PassLine, amount: 5u } ]
rules:
  - { trigger: ComeOut, cycle: { bet: 0, sit: 2 }, action: { plan: Line } }
  - { trigger: ComeOut, cycle: { bet: 2 }, action: { plan: Line } }
  - { trigger: ComeOut, cycle: { bet: 2, sit: 1 }, action: { plan: Line } }
)";
    Strategy s;
    s.fromYAML(YAML::Load(head));
    REQUIRE(s.rules.size() == 1);
    CHECK(s.rules[0].cycle->bet == 2);

    for (const char* bad : {"sitOut: { bet: Place, after: 3, cycles: 2 }",
                            "sitOut: { bet: PassLine, after: 0, cycles: 2 }",
                            "sitOut: { bet: PassLine, after: 3, cycles: 0 }",
                            "sitOut: { bet: PassLine, after: 3 }",
                            "sitOut: { bet: Nonsense, after: 3, cycles: 2 }",
                            "sitOut: 5"})
    {
        Strategy t;
        t.fromYAML(YAML::Load(std::string(head) + bad + "\n"));
        CHECK_FALSE(t.sitOut);
        CHECK(t.rules.size() == 1);        // The rest still loads
    }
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

//----------------------------------------------------------------

TEST_CASE("PlayerPrefs: YourMajesty's habits play out")
{
    PlayerPrefs p;
    p.fromYAML(YAML::Load(R"(
LastFills: []
AutoOdds:
  enabled: true
  multiples:
    DontPass: {4: max, 5: max, 6: max, 8: max, 9: max, 10: max}
    DontCome: {4: max, 5: max, 6: max, 8: max, 9: max, 10: max}
Automation:
  playing: true
  plans:
    - name: DontLine
      bets:
        - { betName: DontPass, amount: 5u }
        - { betName: Any711, amount: 1u }
    - name: DontComeBet
      bets:
        - { betName: DontCome, amount: 5u }
  rules:
    - { trigger: ComeOut, action: { plan: DontLine } }
    - { trigger: PointOn, action: { plan: DontComeBet } }
    - { trigger: EveryRoll, action: { autoOdds: true } }
)"));
    REQUIRE(p.automation().rules.size() == 3);
    CHECK(p.autoOdds().setting(BetName::DontCome, 8).maxOdds);

    auto lim = [](BetName b, unsigned, bool isOdds)
    {
        Craps::BetAmountLimits l;
        l.minimum   = (b == BetName::Any711 || isOdds) ? 1 : 5;
        l.maximum   = isOdds ? 100 : 500;
        l.increment = 1;
        return l;
    };
    BuddyRng rng(1);

    BuddyContext c;
    c.event     = Trigger::ComeOut;
    c.balance   = 1000;
    c.limitsFor = lim;
    auto d = decide(p.automation(), p.autoOdds(), c, rng);
    REQUIRE(d.specs.size() == 2);
    CHECK(d.specs[0].betName == BetName::DontPass);
    CHECK(d.specs[0].amount == 25);
    CHECK(d.specs[1].betName == BetName::Any711);
    CHECK(d.specs[1].amount == 1);

    c.event = Trigger::PointOn;
    AutoOdds::Candidate cand;
    cand.betId    = 7;
    cand.betName  = BetName::DontPass;
    cand.pivot    = 6;
    cand.contract = 25;
    cand.limits   = lim(BetName::DontPass, 6, true);
    c.candidates.push_back(cand);
    d = decide(p.automation(), p.autoOdds(), c, rng);
    REQUIRE(d.specs.size() == 2);
    CHECK(d.specs[0].betName == BetName::DontCome);
    CHECK(d.specs[0].amount == 25);
    CHECK(d.specs[1].isOdds);
    CHECK(d.specs[1].amount == 100);
}

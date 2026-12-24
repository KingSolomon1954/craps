//----------------------------------------------------------------
//
// File: BuddyBrainTest.cpp
//
//----------------------------------------------------------------

#include <controller/automation/BuddyBrain.h>
#include <doctest/doctest.h>

using namespace Ctrl;

namespace {

Craps::BetAmountLimits
tableLimits(BetName b, unsigned, bool isOdds)
{
    Craps::BetAmountLimits l;
    if (isOdds)                  { l.minimum = 1;  l.maximum = 100; l.increment = 1; }
    else if (b == BetName::Any711) { l.minimum = 1;  l.maximum = 100; l.increment = 1; }
    else if (b == BetName::Place)  { l.minimum = 6;  l.maximum = 500; l.increment = 6; }
    else                         { l.minimum = 5;  l.maximum = 500; l.increment = 1; }
    return l;
}

UnitBet
unitBet(BetName b, unsigned units, unsigned pivot = 0)
{
    UnitBet u;
    u.betName = b;
    u.units   = units;
    u.pivot   = pivot;
    return u;
}

UnitBet
dollarBet(BetName b, Gen::Money dollars, unsigned pivot = 0)
{
    UnitBet u;
    u.betName = b;
    u.dollars = dollars;
    u.pivot   = pivot;
    return u;
}

Strategy
oneRule(Trigger t, const UnitPlan& plan)
{
    Strategy s;
    s.playing = true;
    s.plans.push_back(plan);
    Rule r;
    r.trigger = t;
    r.action  = ActionKind::Plan;
    r.plan    = plan.name;
    s.rules.push_back(r);
    return s;
}

BuddyContext
context(Trigger event)
{
    BuddyContext c;
    c.event     = event;
    c.balance   = 1000;
    c.limitsFor = tableLimits;
    return c;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("resolveAmount: units, dollars, limits")
{
    Craps::BetAmountLimits l;
    l.minimum = 5; l.maximum = 100; l.increment = 1;
    CHECK(resolveAmount(unitBet(BetName::PassLine, 5), l) == 25);
    CHECK(resolveAmount(unitBet(BetName::PassLine, 50), l) == 100);     // clamped
    CHECK(resolveAmount(dollarBet(BetName::PassLine, 12), l) == 12);
    CHECK(resolveAmount(dollarBet(BetName::PassLine, 3), l) == 0);      // below minimum
    l.minimum = 6; l.increment = 6;
    CHECK(resolveAmount(unitBet(BetName::Place, 2), l) == 12);
    CHECK(resolveAmount(dollarBet(BetName::Place, 13), l) == 12);       // rounded down
    CHECK(resolveAmount(dollarBet(BetName::Place, 5), l) == 0);
}

//----------------------------------------------------------------

TEST_CASE("decide: a plan can place a progressive bet")
{
    UnitBet run;
    run.progressive = Craps::ProgressiveKind::PassLineRun;
    run.units       = 2;
    UnitBet place;
    place.progressive = Craps::ProgressiveKind::PlaceRun;
    place.pivot       = 6;
    place.dollars     = 500;                   // held to the maximum
    UnitPlan plan{"P", {run, place}};
    Strategy s = oneRule(Trigger::ComeOut, plan);

    BuddyContext c = context(Trigger::ComeOut);
    c.progressiveLimitsFor = [](Craps::ProgressiveKind, unsigned)
    {
        Craps::BetAmountLimits l;
        l.minimum = 5; l.maximum = 99; l.increment = 1;
        return l;
    };
    AutoOdds ao;
    BuddyRng rng(1);
    auto d = decide(s, ao, c, rng);
    REQUIRE(d.specs.size() == 2);
    CHECK(d.specs[0].isProgressive());
    CHECK(d.specs[0].progressive == Craps::ProgressiveKind::PassLineRun);
    CHECK(d.specs[0].amount == 10);            // 2 units of the $5 minimum
    CHECK(d.specs[1].pivot == 6);
    CHECK(d.specs[1].amount == 99);
}

//----------------------------------------------------------------

TEST_CASE("decide: not playing does nothing")
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 1)}};
    Strategy s = oneRule(Trigger::ComeOut, plan);
    s.playing = false;
    AutoOdds ao;
    BuddyRng rng(1);
    CHECK(decide(s, ao, context(Trigger::ComeOut), rng).nothing());
}

//----------------------------------------------------------------

TEST_CASE("decide: trigger must match, EveryRoll matches all")
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 2)}};
    AutoOdds ao;
    BuddyRng rng(1);

    Strategy s = oneRule(Trigger::ComeOut, plan);
    CHECK(decide(s, ao, context(Trigger::PointOn), rng).nothing());
    auto d = decide(s, ao, context(Trigger::ComeOut), rng);
    REQUIRE(d.specs.size() == 1);
    CHECK(d.specs[0].betName == BetName::PassLine);
    CHECK(d.specs[0].amount == 10);

    Strategy e = oneRule(Trigger::EveryRoll, plan);
    CHECK_FALSE(decide(e, ao, context(Trigger::PointOn), rng).nothing());
    CHECK_FALSE(decide(e, ao, context(Trigger::ComeOut), rng).nothing());
}

//----------------------------------------------------------------

TEST_CASE("decide: conditions")
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 1)}};
    AutoOdds ao;
    BuddyRng rng(1);

    {   // shooter other
        Strategy s = oneRule(Trigger::EveryRoll, plan);
        s.rules[0].shooter = ShooterIs::Other;
        BuddyContext c = context(Trigger::ComeOut);
        c.isShooter = true;
        CHECK(decide(s, ao, c, rng).nothing());
        c.isShooter = false;
        CHECK_FALSE(decide(s, ao, c, rng).nothing());
    }
    {   // shooter self
        Strategy s = oneRule(Trigger::EveryRoll, plan);
        s.rules[0].shooter = ShooterIs::Self;
        BuddyContext c = context(Trigger::ComeOut);
        CHECK(decide(s, ao, c, rng).nothing());
        c.isShooter = true;
        CHECK_FALSE(decide(s, ao, c, rng).nothing());
    }
    {   // balance range
        Strategy s = oneRule(Trigger::EveryRoll, plan);
        s.rules[0].minBalance = 500;
        s.rules[0].maxBalance = 2000;
        BuddyContext c = context(Trigger::ComeOut);
        c.balance = 499;  CHECK(decide(s, ao, c, rng).nothing());
        c.balance = 500;  CHECK_FALSE(decide(s, ao, c, rng).nothing());
        c.balance = 2001; CHECK(decide(s, ao, c, rng).nothing());
    }
    {   // maxBets
        Strategy s = oneRule(Trigger::EveryRoll, plan);
        s.rules[0].maxBets = 2;
        BuddyContext c = context(Trigger::ComeOut);
        c.betsOnTable = 2; CHECK(decide(s, ao, c, rng).nothing());
        c.betsOnTable = 1; CHECK_FALSE(decide(s, ao, c, rng).nothing());
    }
}

//----------------------------------------------------------------

TEST_CASE("decide: chance")
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 1)}};
    AutoOdds ao;
    Strategy s = oneRule(Trigger::EveryRoll, plan);

    BuddyRng rng(42);
    s.rules[0].chance = 0.0;
    for (int i = 0; i < 50; ++i) CHECK(decide(s, ao, context(Trigger::ComeOut), rng).nothing());

    s.rules[0].chance = 50.0;
    int hits = 0;
    for (int i = 0; i < 2000; ++i)
    {
        if (!decide(s, ao, context(Trigger::ComeOut), rng).nothing()) ++hits;
    }
    CHECK(hits > 850);
    CHECK(hits < 1150);

    // Same seed, same sequence
    BuddyRng a(7), b(7);
    for (int i = 0; i < 20; ++i)
    {
        CHECK(decide(s, ao, context(Trigger::ComeOut), a).specs.size() ==
              decide(s, ao, context(Trigger::ComeOut), b).specs.size());
    }
}

//----------------------------------------------------------------

TEST_CASE("decide: bets below the minimum are skipped with a note")
{
    UnitPlan plan{"P", {dollarBet(BetName::PassLine, 2), unitBet(BetName::Any711, 1)}};
    AutoOdds ao;
    BuddyRng rng(1);
    Strategy s = oneRule(Trigger::ComeOut, plan);
    auto d = decide(s, ao, context(Trigger::ComeOut), rng);
    REQUIRE(d.specs.size() == 1);
    CHECK(d.specs[0].betName == BetName::Any711);
    CHECK(d.specs[0].amount == 1);
    CHECK(d.notes.size() == 1);
}

//----------------------------------------------------------------

TEST_CASE("decide: later bet on the same spot replaces the earlier")
{
    UnitPlan one{"One", {unitBet(BetName::PassLine, 1)}};
    UnitPlan two{"Two", {unitBet(BetName::PassLine, 3)}};
    Strategy s = oneRule(Trigger::ComeOut, one);
    s.plans.push_back(two);
    Rule r;
    r.trigger = Trigger::ComeOut;
    r.action  = ActionKind::Plan;
    r.plan    = "Two";
    s.rules.push_back(r);

    AutoOdds ao;
    BuddyRng rng(1);
    auto d = decide(s, ao, context(Trigger::ComeOut), rng);
    REQUIRE(d.specs.size() == 1);
    CHECK(d.specs[0].amount == 15);
}

//----------------------------------------------------------------

TEST_CASE("decide: autoOdds with max")
{
    Strategy s;
    s.playing = true;
    Rule r;
    r.trigger = Trigger::EveryRoll;
    r.action  = ActionKind::AutoOdds;
    s.rules.push_back(r);

    AutoOdds ao;
    ao.setEnabled(true);
    AutoOdds::Setting max;
    max.maxOdds = true;
    REQUIRE(ao.set(BetName::DontPass, 0, max).empty());

    BuddyContext c = context(Trigger::PointOn);
    AutoOdds::Candidate cand;
    cand.betId    = 1;
    cand.betName  = BetName::DontPass;
    cand.pivot    = 6;
    cand.contract = 25;
    cand.limits   = tableLimits(BetName::DontPass, 0, true);
    c.candidates.push_back(cand);

    BuddyRng rng(1);
    auto d = decide(s, ao, c, rng);
    REQUIRE(d.specs.size() == 1);
    CHECK(d.specs[0].isOdds);
    CHECK(d.specs[0].amount == 100);

    // The bet was handled; the next pass places nothing
    CHECK(decide(s, ao, c, rng).nothing());
}

//----------------------------------------------------------------

TEST_CASE("decide: take down")
{
    Strategy s;
    s.playing = true;
    Rule r;
    r.trigger = Trigger::PointOn;
    r.action  = ActionKind::TakeDown;
    s.rules.push_back(r);
    AutoOdds ao;
    BuddyRng rng(1);
    auto d = decide(s, ao, context(Trigger::PointOn), rng);
    CHECK(d.takeDown);
    CHECK(d.specs.empty());
}

//----------------------------------------------------------------

TEST_CASE("decide: stop win and stop loss")
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 1)}};
    Strategy s = oneRule(Trigger::EveryRoll, plan);
    s.limits.stopWin  = 100;
    s.limits.stopLoss = 50;
    AutoOdds ao;
    BuddyRng rng(1);

    BuddyContext c = context(Trigger::ComeOut);
    c.sessionNet = 99;
    CHECK_FALSE(decide(s, ao, c, rng).nothing());

    c.sessionNet = 100;
    auto w = decide(s, ao, c, rng);
    CHECK(w.stopBetting);
    CHECK(w.specs.empty());
    CHECK(w.notes.size() == 1);

    c.sessionNet = -49;
    CHECK_FALSE(decide(s, ao, c, rng).stopBetting);
    c.sessionNet = -50;
    CHECK(decide(s, ao, c, rng).stopBetting);
}

//----------------------------------------------------------------

TEST_CASE("BuddyRng: between and chance")
{
    BuddyRng r(3);
    for (int i = 0; i < 200; ++i)
    {
        const double v = r.between(0.0, 3.0);
        CHECK(v >= 0.0);
        CHECK(v <= 3.0);
    }
    CHECK(r.between(5.0, 5.0) == 5.0);
    CHECK(r.between(5.0, 1.0) == 5.0);
    CHECK_FALSE(r.chance(0));
    CHECK(r.chance(100));
}

//----------------------------------------------------------------

//----------------------------------------------------------------

namespace {

Strategy
cycleRule(Trigger t, unsigned bet, unsigned sit)
{
    UnitPlan plan{"P", {unitBet(BetName::PassLine, 1)}};
    Strategy s = oneRule(t, plan);
    s.rules[0].cycle = RuleCycle{bet, sit};
    return s;
}

std::string
pattern(const Strategy& s, Trigger event, int n, BuddyState& st)
{
    AutoOdds ao;
    BuddyRng rng(1);
    std::string out;
    for (int i = 0; i < n; ++i)
    {
        out += decide(s, ao, context(event), rng, st).nothing() ? '.' : 'B';
    }
    return out;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("decide: a cycle bets some turns in a fixed pattern")
{
    BuddyState st;
    CHECK(pattern(cycleRule(Trigger::ComeOut, 3, 2), Trigger::ComeOut, 10, st) ==
          "BBB..BBB..");

    BuddyState once;
    CHECK(pattern(cycleRule(Trigger::ComeOut, 1, 2), Trigger::ComeOut, 7, once) ==
          "B..B..B");

    BuddyState nosit;   // A sit of 0 is always bet
    CHECK(pattern(cycleRule(Trigger::ComeOut, 2, 0), Trigger::ComeOut, 4, nosit) ==
          "BBBB");
}

//----------------------------------------------------------------

TEST_CASE("decide: a cycle counts only the turns its rule is considered")
{
    BuddyState st;
    Strategy s = cycleRule(Trigger::ComeOut, 1, 1);
    // PointOn does not match the rule, so it is not a turn
    CHECK(pattern(s, Trigger::PointOn, 3, st) == "...");
    CHECK(pattern(s, Trigger::ComeOut, 4, st) == "B.B.");

    // Nor does a turn the other conditions rule out
    BuddyState st2;
    s.rules[0].minBalance = 5000;
    CHECK(pattern(s, Trigger::ComeOut, 3, st2) == "...");
    s.rules[0].minBalance.reset();
    CHECK(pattern(s, Trigger::ComeOut, 3, st2) == "B.B");
}

//----------------------------------------------------------------

TEST_CASE("decide: a buddy with no memory bets every turn")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 5);
    AutoOdds ao;
    BuddyRng rng(1);
    for (int i = 0; i < 6; ++i)
    {
        CHECK_FALSE(decide(s, ao, context(Trigger::ComeOut), rng).nothing());
    }
}

//----------------------------------------------------------------

TEST_CASE("decide: a cycle and a chance together")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 1);
    s.rules[0].chance = 0.0;                    // Never on a bet turn either
    BuddyState st;
    CHECK(pattern(s, Trigger::ComeOut, 6, st) == "......");

    s.rules[0].chance = 50.0;
    BuddyState st2;
    AutoOdds ao;
    BuddyRng rng(42);
    int onSitTurns = 0;
    int hits = 0;
    for (int i = 0; i < 2000; ++i)
    {
        const bool sitTurn = (i % 2 == 1);
        const bool bet = !decide(s, ao, context(Trigger::ComeOut), rng, st2).nothing();
        if (sitTurn && bet) ++onSitTurns;
        if (!sitTurn && bet) ++hits;
    }
    CHECK(onSitTurns == 0);
    CHECK(hits > 400);
    CHECK(hits < 600);
}

//----------------------------------------------------------------

TEST_CASE("decide: losses in a row start a sit out that lasts some point cycles")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 0);   // Bets every come out
    s.sitOut = SitOut{BetName::PassLine, 3, 2};
    AutoOdds ao;
    BuddyRng rng(1);
    BuddyState st;
    BuddyContext c = context(Trigger::ComeOut);
    c.cyclesEnded = 10;

    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::PassLine, false);
    auto d = decide(s, ao, c, rng, st);
    CHECK_FALSE(d.specs.empty());                     // Two is not three
    CHECK(d.announce.empty());

    noteBetResult(s, st, BetName::PassLine, false);   // The third
    d = decide(s, ao, c, rng, st);
    CHECK(d.specs.empty());
    REQUIRE(d.announce.size() == 1);
    CHECK(d.announce[0].find("sits out the next 2 point cycles") != std::string::npos);
    CHECK(d.announce[0].find("3 Pass Line losses") != std::string::npos);
    CHECK(st.sittingOut);

    // One cycle done: still out, and nothing is announced again
    c.cyclesEnded = 11;
    d = decide(s, ao, c, rng, st);
    CHECK(d.specs.empty());
    CHECK(d.announce.empty());

    // Two cycles done: back, and bets right away
    c.cyclesEnded = 12;
    d = decide(s, ao, c, rng, st);
    CHECK_FALSE(d.specs.empty());
    REQUIRE(d.announce.size() == 1);
    CHECK(d.announce[0].find("back") != std::string::npos);
    CHECK_FALSE(st.sittingOut);
    CHECK(st.lossRun == 0);

    // And it takes three new losses to do it again
    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::PassLine, false);
    CHECK_FALSE(decide(s, ao, c, rng, st).specs.empty());
}

//----------------------------------------------------------------

TEST_CASE("decide: a win, or another bet, does not count toward a sit out")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 0);
    s.sitOut = SitOut{BetName::PassLine, 3, 1};
    AutoOdds ao;
    BuddyRng rng(1);
    BuddyState st;
    const BuddyContext c = context(Trigger::ComeOut);

    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::PassLine, true);    // A win starts it over
    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::PassLine, false);
    noteBetResult(s, st, BetName::DontPass, false);   // Not the bet watched
    noteBetResult(s, st, BetName::Field,    false);
    CHECK(st.lossRun == 2);
    CHECK_FALSE(decide(s, ao, c, rng, st).specs.empty());

    Strategy none = cycleRule(Trigger::ComeOut, 1, 0);   // No sitOut at all
    BuddyState st2;
    for (int i = 0; i < 5; ++i) noteBetResult(none, st2, BetName::PassLine, false);
    CHECK(st2.lossRun == 0);
    CHECK_FALSE(decide(none, ao, c, rng, st2).specs.empty());
}

//----------------------------------------------------------------

TEST_CASE("decide: Don't Pass losses can be the ones watched")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 0);
    s.sitOut = SitOut{BetName::DontPass, 2, 1};
    AutoOdds ao;
    BuddyRng rng(1);
    BuddyState st;
    BuddyContext c = context(Trigger::ComeOut);

    noteBetResult(s, st, BetName::PassLine, false);   // Ignored
    noteBetResult(s, st, BetName::DontPass, false);
    noteBetResult(s, st, BetName::DontPass, false);
    auto d = decide(s, ao, c, rng, st);
    CHECK(d.specs.empty());
    REQUIRE(d.announce.size() == 1);
    CHECK(d.announce[0].find("2 Don't Pass losses") != std::string::npos);
    CHECK(d.announce[0].find("next point cycle after") != std::string::npos);
}

//----------------------------------------------------------------

TEST_CASE("decide: while sitting out the cycle counters wait and results are ignored")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 1);
    s.sitOut = SitOut{BetName::PassLine, 1, 2};
    AutoOdds ao;
    BuddyRng rng(1);
    BuddyState st;
    BuddyContext c = context(Trigger::ComeOut);

    CHECK_FALSE(decide(s, ao, c, rng, st).specs.empty());   // Turn 0: bets
    noteBetResult(s, st, BetName::PassLine, false);         // The loss
    CHECK(decide(s, ao, c, rng, st).specs.empty());         // Starts the sit out
    CHECK(st.ruleTurns[0] == 1);

    noteBetResult(s, st, BetName::PassLine, false);         // Not counted
    CHECK(st.lossRun == 0);
    c.cyclesEnded = 1;
    CHECK(decide(s, ao, c, rng, st).specs.empty());
    CHECK(st.ruleTurns[0] == 1);                            // Still waiting

    c.cyclesEnded = 2;                                      // Back, on turn 1
    CHECK(decide(s, ao, c, rng, st).specs.empty());         // A sit turn of the cycle
    CHECK(st.ruleTurns[0] == 2);
    CHECK_FALSE(decide(s, ao, c, rng, st).specs.empty());   // Then a bet turn
}

//----------------------------------------------------------------

TEST_CASE("decide: a stop limit comes before a sit out")
{
    Strategy s = cycleRule(Trigger::ComeOut, 1, 0);
    s.sitOut = SitOut{BetName::PassLine, 1, 1};
    s.limits.stopLoss = 100;
    AutoOdds ao;
    BuddyRng rng(1);
    BuddyState st;
    BuddyContext c = context(Trigger::ComeOut);
    c.sessionNet = -150;
    noteBetResult(s, st, BetName::PassLine, false);
    auto d = decide(s, ao, c, rng, st);
    CHECK(d.stopBetting);
    CHECK(d.announce.empty());
    CHECK_FALSE(st.sittingOut);
}

//----------------------------------------------------------------

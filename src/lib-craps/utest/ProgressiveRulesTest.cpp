//----------------------------------------------------------------
// File: ProgressiveRulesTest.cpp
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <craps/TableRules.h>

using namespace Craps;
using Kind = ProgressiveKind;

//----------------------------------------------------------------

TEST_CASE("ProgressiveRules: defaults")
{
    const TableRules rules;
    CHECK(rules.progressive.wager.minimum   == 5);
    CHECK(rules.progressive.wager.maximum   == 99);
    CHECK(rules.progressive.wager.increment == 1);
    CHECK_FALSE(rules.progressive.placeRunComeOut);
    CHECK_FALSE(rules.progressive.dontPlaceRunComeOut);
    CHECK(rules.progressive.hardwayRunComeOut);
    CHECK(rules.progressive.easywayRunComeOut);
    CHECK(rules.progressive.ladderFor(Kind::NaturalRun, 0) ==
          ProgressiveLadder::standard(Kind::NaturalRun, 0));
    CHECK(rules.progressive.ladderFor(Kind::PlaceRun, 6) ==
          ProgressiveLadder::standard(Kind::PlaceRun, 6));
    CHECK(rules.progressive.checkWager(5).empty());
    CHECK(rules.progressive.checkWager(7).empty());
    CHECK_FALSE(rules.progressive.checkWager(4).empty());
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveRules: a table with no progressive key keeps the defaults")
{
    TableRules rules;
    rules.fromYAML(TableRules().toYAML());      // has the key, defaults
    YAML::Node without = TableRules().toYAML();
    without.remove("progressive");
    TableRules fromOld;
    fromOld.fromYAML(without);                  // like a pre-progressive file
    CHECK(fromOld.progressive.wager.minimum == 5);
    CHECK(fromOld.progressive.ladders.empty());
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveRules: YAML round trip")
{
    TableRules source;
    source.progressive.wager = {25, 75, 25};
    source.progressive.hardwayRunComeOut = false;
    source.progressive.placeRunComeOut = true;
    source.progressive.ladders["NaturalRun"] =
        ProgressiveLadder({{1, 50}, {2, 200}, {3, 900}}, 0);
    source.progressive.ladders["PlaceRun6"] =
        ProgressiveLadder({{1, 20}, {2, 90}}, 400);

    TableRules restored;
    restored.fromYAML(source.toYAML());

    CHECK(restored.progressive.wager.minimum   == 25);
    CHECK(restored.progressive.wager.maximum   == 75);
    CHECK(restored.progressive.wager.increment == 25);
    CHECK_FALSE(restored.progressive.hardwayRunComeOut);
    CHECK(restored.progressive.placeRunComeOut);
    CHECK(restored.progressive.easywayRunComeOut);
    CHECK(restored.progressive.ladders == source.progressive.ladders);

    // Number specific key wins for that number only
    CHECK(restored.progressive.ladderFor(Kind::PlaceRun, 6).royalCenti() == 400);
    CHECK(restored.progressive.ladderFor(Kind::PlaceRun, 8) ==
          ProgressiveLadder::standard(Kind::PlaceRun, 8));
    CHECK(restored.progressive.ladderFor(Kind::NaturalRun, 0).cap() == 3);
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveRules: a maximum over the limit is cut to it")
{
    YAML::Node n;
    n["minimum"] = 5;
    n["maximum"] = 1000;
    ProgressiveRules rules;
    rules.fromYAML(n);
    CHECK(rules.wager.maximum == ProgressiveRules::MaxWager);
}

TEST_CASE("ProgressiveRules: bad YAML is refused")
{
    auto withProgressive = [](const YAML::Node& n)
    {
        YAML::Node y = TableRules().toYAML();
        y["progressive"] = n;
        return y;
    };

    SUBCASE("wager limits")
    {
        YAML::Node n;
        n["minimum"] = 50;
        n["maximum"] = 10;
        TableRules r;
        CHECK_THROWS_AS(r.fromYAML(withProgressive(n)), std::runtime_error);
    }
    SUBCASE("unknown ladder name")
    {
        YAML::Node n;
        n["ladders"]["BogusRun"]["tiers"][0]["count"] = 1;
        n["ladders"]["BogusRun"]["tiers"][0]["centi"] = 100;
        TableRules r;
        CHECK_THROWS_AS(r.fromYAML(withProgressive(n)), std::runtime_error);
    }
    SUBCASE("ladder payouts that decrease")
    {
        YAML::Node n;
        n["ladders"]["NaturalRun"]["tiers"][0]["count"] = 1;
        n["ladders"]["NaturalRun"]["tiers"][0]["centi"] = 500;
        n["ladders"]["NaturalRun"]["tiers"][1]["count"] = 2;
        n["ladders"]["NaturalRun"]["tiers"][1]["centi"] = 100;
        TableRules r;
        CHECK_THROWS_AS(r.fromYAML(withProgressive(n)), std::runtime_error);
    }
}

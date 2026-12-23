//----------------------------------------------------------------
//
// File: ProgressiveLadderTest.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveLadder.h>
#include <doctest/doctest.h>

using namespace Craps;
using Kind = ProgressiveKind;

TEST_CASE("ProgressiveKind: names and numbers")
{
    for (Kind k : EnumProgressiveKind::enumerators)
    {
        CHECK(EnumProgressiveKind::fromString(EnumProgressiveKind::toString(k)) == k);
    }
    CHECK(EnumProgressiveKind::fromString("Bogus") == Kind::Invalid);
    CHECK(EnumProgressiveKind::toString(Kind::DontPlaceRun) == "DontPlaceRun");
    CHECK(EnumProgressiveKind::displayName(Kind::DontPlaceRun) == "DontPlace Run");
    CHECK(EnumProgressiveKind::displayName(Kind::EasywayRun) == "Easyway Run");

    CHECK(EnumProgressiveKind::validNumber(Kind::PlaceRun, 5));
    CHECK_FALSE(EnumProgressiveKind::validNumber(Kind::PlaceRun, 7));
    CHECK_FALSE(EnumProgressiveKind::validNumber(Kind::HardwayRun, 5));
    CHECK(EnumProgressiveKind::validNumber(Kind::HardwayRun, 10));
    CHECK(EnumProgressiveKind::validNumber(Kind::FieldRun, 0));
    CHECK_FALSE(EnumProgressiveKind::validNumber(Kind::FieldRun, 6));
}

TEST_CASE("ProgressiveKind: where each kind may be placed")
{
    for (Kind k : EnumProgressiveKind::enumerators)
    {
        CHECK(EnumProgressiveKind::canPlace(k, 0));
        if (EnumProgressiveKind::dependsOnPoint(k))
            CHECK_FALSE(EnumProgressiveKind::canPlace(k, 6));
        else
            CHECK(EnumProgressiveKind::canPlace(k, 6));
    }
    CHECK(EnumProgressiveKind::dependsOnPoint(Kind::PassLineRun));
    CHECK(EnumProgressiveKind::dependsOnPoint(Kind::RainbowRatchet));
    CHECK_FALSE(EnumProgressiveKind::dependsOnPoint(Kind::FieldRun));
    CHECK_FALSE(EnumProgressiveKind::canPlace(Kind::Invalid, 0));
}

TEST_CASE("ProgressiveLadder: every shipped ladder is valid")
{
    for (Kind k : EnumProgressiveKind::enumerators)
    {
        for (unsigned n : {0u, 4u, 5u, 6u, 8u, 9u, 10u})
        {
            if (!EnumProgressiveKind::validNumber(k, n))
            {
                CHECK(ProgressiveLadder::standard(k, n).empty());
                continue;
            }
            const auto lad = ProgressiveLadder::standard(k, n);
            CHECK_MESSAGE(lad.problems().empty(),
                          EnumProgressiveKind::toString(k) << " " << n
                          << ": " << lad.problems());
        }
    }
}

TEST_CASE("ProgressiveLadder: the tiers from the design document")
{
    const auto pass = ProgressiveLadder::standard(Kind::PassLineRun);
    CHECK(pass.minCount() == 3);
    CHECK(pass.cap() == 6);
    CHECK(pass.royalCenti() == 71000);
    CHECK(pass.tiers().size() == 4);

    const auto dont = ProgressiveLadder::standard(Kind::DontPassRun);
    CHECK(dont.minCount() == 3);
    CHECK(dont.cap() == 10);
    CHECK(dont.royalCenti() == 15000);

    CHECK(ProgressiveLadder::standard(Kind::NaturalRun).cap() == 4);
    CHECK(ProgressiveLadder::standard(Kind::CrapsRun).cap() == 3);
    CHECK(ProgressiveLadder::standard(Kind::FieldRun).cap() == 7);
    CHECK(ProgressiveLadder::standard(Kind::DontFieldRun).cap() == 10);
    CHECK(ProgressiveLadder::standard(Kind::PlaceRun, 6).cap() == 4);
    CHECK(ProgressiveLadder::standard(Kind::DontPlaceRun, 6).minCount() == 6);
    CHECK(ProgressiveLadder::standard(Kind::DontPlaceRun, 6).cap() == 9);
    CHECK(ProgressiveLadder::standard(Kind::HardwayRun, 4).cap() == 3);
    CHECK(ProgressiveLadder::standard(Kind::EasywayRun, 4).cap() == 4);
    CHECK(ProgressiveLadder::standard(Kind::RainbowRatchet).royalCenti() == 1000000);
    CHECK(ProgressiveLadder::standard(Kind::RainbowRatchet).minCount() == 5);
    CHECK(ProgressiveLadder::standard(Kind::PointRatchet).minCount() == 3);
    CHECK(ProgressiveLadder::standard(Kind::EdgeRatchet).minCount() == 2);

    // 6 and 8 share a ladder, so do 4 and 10, and 5 and 9
    CHECK(ProgressiveLadder::standard(Kind::PlaceRun, 6) ==
          ProgressiveLadder::standard(Kind::PlaceRun, 8));
    CHECK(ProgressiveLadder::standard(Kind::PlaceRun, 4) ==
          ProgressiveLadder::standard(Kind::PlaceRun, 10));
    CHECK_FALSE(ProgressiveLadder::standard(Kind::PlaceRun, 5) ==
                ProgressiveLadder::standard(Kind::PlaceRun, 6));
}

TEST_CASE("ProgressiveLadder: highest tier reached is paid, royal is a floor")
{
    const ProgressiveLadder lad({{3, 100}, {4, 300}, {5, 900}}, 5000);
    CHECK_FALSE(lad.centiFor(2, false).has_value());
    CHECK(*lad.centiFor(3, false) == 100);
    CHECK(*lad.centiFor(4, false) == 300);
    CHECK(*lad.centiFor(9, false) == 900);       // Above the cap pays the cap
    CHECK(*lad.centiFor(4, true)  == 5000);      // Royal replaces the tier
    CHECK(*lad.centiFor(2, true)  == 5000);
}

TEST_CASE("ProgressiveLadder: problems")
{
    CHECK_FALSE(ProgressiveLadder().problems().empty());
    CHECK_FALSE(ProgressiveLadder({{3, 100}, {3, 200}}).problems().empty());
    CHECK_FALSE(ProgressiveLadder({{3, 200}, {4, 100}}).problems().empty());
    CHECK_FALSE(ProgressiveLadder({{0, 100}}).problems().empty());
    CHECK_FALSE(ProgressiveLadder({{3, 500}}, 100).problems().empty());
    CHECK(ProgressiveLadder({{3, 100}, {4, 200}}, 300).problems().empty());
}

//----------------------------------------------------------------

TEST_CASE("ProgressiveLadder: next tier")
{
    const auto ladder = ProgressiveLadder::standard(Kind::PassLineRun, 0);  // 3 to 6

    REQUIRE(ladder.nextTier(0));
    CHECK(ladder.nextTier(0)->count == 3);
    CHECK(ladder.nextTier(2)->count == 3);
    REQUIRE(ladder.nextTier(3));
    CHECK(ladder.nextTier(3)->count == 4);
    CHECK(ladder.nextTier(3)->centi == 1100);
    CHECK(ladder.nextTier(5)->count == 6);
    CHECK_FALSE(ladder.nextTier(6));
    CHECK_FALSE(ProgressiveLadder().nextTier(0));
}

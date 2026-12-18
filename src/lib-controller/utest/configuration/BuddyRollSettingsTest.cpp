//----------------------------------------------------------------
//
// File: BuddyRollSettingsTest.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/BuddyRollSettings.h>
#include <doctest/doctest.h>

using namespace Ctrl;

//----------------------------------------------------------------

TEST_CASE("BuddyRollSettings: defaults and ranges")
{
    BuddyRollSettings s;
    CHECK_FALSE(s.automation);
    CHECK(s.rollDelay == 10.0);
    CHECK(s.rollJitter == 3.0);
    CHECK(s.idleStop);
    CHECK(s.idleMinutes == 10.0);
    CHECK(s.problems().empty());

    s.rollDelay = 1.0;
    s.rollJitter = 61.0;
    s.idleMinutes = 500.0;
    CHECK_FALSE(s.problems().empty());
    s.fixRanges();
    CHECK(s.rollDelay == 10.0);
    CHECK(s.rollJitter == 3.0);
    CHECK(s.idleMinutes == 10.0);
    CHECK(s.problems().empty());

    s.rollDelay = 2.5;          // Fractions are fine
    s.rollJitter = 0.0;         // No jitter is fine
    CHECK(s.problems().empty());
}

//----------------------------------------------------------------

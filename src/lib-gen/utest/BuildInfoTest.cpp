//----------------------------------------------------------------
//
// File: BuildInfoTest.cpp
//
//----------------------------------------------------------------

#include "gen/BuildInfo.h"
#include <doctest/doctest.h>

using namespace Gen;
using std::string;

//----------------------------------------------------------------

TEST_CASE("BuildInfoTest:all")
{
    std::string name("C++Starter");
    BuildInfo b(name);
    CHECK(b.appName() == name);
    CHECK(!b.describe().empty());
    CHECK(b.describe().starts_with(b.triplet()));
    CHECK(!b.quadlet().empty());
    CHECK(!b.triplet().empty());
    CHECK(!b.doublet().empty());
    CHECK(!b.dateTime().empty());
    CHECK(!b.creator().empty());
    CHECK(!b.branch().empty());
    CHECK(!b.commitHash().empty());
    CHECK(!b.major() >= 0);
    CHECK(!b.minor() >= 0);
    CHECK(!b.patch() >= 0);
    CHECK(!b.bldnum() >= 0);
    CHECK(!b.shortInfo().empty());
    CHECK(!b.fullInfo().empty());
    // confirm appName and name are de-coupled
    name = "trash";
    CHECK(b.appName() == "C++Starter");
}

//----------------------------------------------------------------

TEST_CASE("BuildInfoTest:explicit values have no git info")
{
    BuildInfo b("App", 2, 3, 1, 7, 1608191117,
                "2020-12-17T07:45:17Z", "Elvis", "main", "abcdef");
    CHECK(b.triplet()   == "2.3.1");
    CHECK(b.describe()  == "2.3.1");
    CHECK(b.shortInfo() == "App v2.3.1");
    CHECK(b.fullInfo().starts_with("App v2.3.1\n"));
}

//----------------------------------------------------------------

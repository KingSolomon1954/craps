//----------------------------------------------------------------
//
// File: StatsFormatTest.cpp
//
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <cui/core/StatsFormat.h>

using namespace Cui;
namespace F = Cui::StatsFormat;

//----------------------------------------------------------------

TEST_CASE("StatsFormat count puts commas in")
{
    CHECK(F::count(0)          == "0");
    CHECK(F::count(999)        == "999");
    CHECK(F::count(1000)       == "1,000");
    CHECK(F::count(1234567)    == "1,234,567");
    CHECK(F::count(100000)     == "100,000");
}

TEST_CASE("StatsFormat money")
{
    CHECK(F::money(0)    == "$0");
    CHECK(F::money(1234) == "$1,234");
}

TEST_CASE("StatsFormat signedMoney")
{
    CHECK(F::signedMoney(0)     == "$0");
    CHECK(F::signedMoney(1234)  == "+$1,234");
    CHECK(F::signedMoney(-50)   == "-$50");
    CHECK(F::signedMoney(-1000) == "-$1,000");
}

TEST_CASE("StatsFormat percent has one decimal and a dash for no whole")
{
    CHECK(F::percent(1, 3)  == "33.3%");
    CHECK(F::percent(1, 2)  == "50.0%");
    CHECK(F::percent(0, 10) == "0.0%");
    CHECK(F::percent(5, 0)  == F::Dash);
}

TEST_CASE("StatsFormat ratio has one decimal and a dash for no whole")
{
    CHECK(F::ratio(7, 2) == "3.5");
    CHECK(F::ratio(10, 4) == "2.5");
    CHECK(F::ratio(3, 0) == F::Dash);
}

TEST_CASE("StatsFormat signedPercent")
{
    CHECK(F::signedPercent(5, 100)  == "+5.0%");
    CHECK(F::signedPercent(-4, 100) == "-4.0%");
    CHECK(F::signedPercent(0, 100)  == "+0.0%");
    CHECK(F::signedPercent(5, 0)    == F::Dash);
}

TEST_CASE("StatsFormat average has cents and a dash for no count")
{
    CHECK(F::average(125, 10)     == "$12.50");
    CHECK(F::average(1, 3)        == "$0.33");
    CHECK(F::average(200, 12)     == "$16.67");
    CHECK(F::average(1234567, 1)  == "$1,234,567.00");
    CHECK(F::average(10, 0)       == F::Dash);
}

TEST_CASE("StatsFormat bar")
{
    const std::string full = "\xE2\x96\x88";
    CHECK(F::bar(0.0, 10).empty());
    CHECK(F::bar(0.5, 10) == full + full + full + full + full);
    CHECK(F::bar(1.0, 4)  == full + full + full + full);
    CHECK(F::bar(2.0, 2)  == full + full);            // Capped
    CHECK(F::bar(0.125, 4) == "\xE2\x96\x8C");       // Half a block
    CHECK(F::bar(0.01, 10) == "\xE2\x96\x8F");       // A sliver is shown
    CHECK(F::bar(0.5, 0).empty());
}

TEST_CASE("StatsFormat wrap breaks between words")
{
    auto lines = F::wrap("one two three four five", 9);
    REQUIRE(lines.size() == 3);
    CHECK(lines[0] == "one two");
    CHECK(lines[1] == "three");
    CHECK(lines[2] == "four five");

    CHECK(F::wrap("", 10).empty());
    CHECK(F::wrap("short", 10).size() == 1);

    // A word longer than the width has a line to itself
    auto longWord = F::wrap("a abcdefghijkl b", 5);
    REQUIRE(longWord.size() == 3);
    CHECK(longWord[1] == "abcdefghijkl");
}

TEST_CASE("StatsFormat OrDash helpers")
{
    CHECK(F::countOrDash(0)    == F::Dash);
    CHECK(F::countOrDash(1500) == "1,500");
    CHECK(F::moneyOrDash(0)    == F::Dash);
    CHECK(F::moneyOrDash(25)   == "$25");
}

//----------------------------------------------------------------

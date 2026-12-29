//----------------------------------------------------------------
//
// File: WordsTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/Words.h>
#include <doctest/doctest.h>
#include <limits>

//----------------------------------------------------------------

TEST_CASE("Words:money and bets")
{
    CHECK(Gui::signedMoney(1240) == "+$1,240");
    CHECK(Gui::signedMoney(-70)  == "-$70");
    CHECK(Gui::signedMoney(0)    == "$0");
    CHECK(Gui::signedMoney(std::numeric_limits<int>::min()) == "-$2,147,483,648");
    CHECK(Gui::betsOnTable(0, 0)     == "0 bets, $0");
    CHECK(Gui::betsOnTable(1, 5)     == "1 bet, $5");
    CHECK(Gui::betsOnTable(12, 1520) == "12 bets, $1,520");
}

//----------------------------------------------------------------

TEST_CASE("Words:the rules of a table")
{
    Gui::ShownTable t;
    t.minBet = 10;
    t.maxBet = 2000;
    t.maxOdds = 5;
    CHECK(Gui::limits(t) == "Min $10   Max $2,000   Odds 5x");

    CHECK(Gui::pays({2, 1}) == "2 to 1");
    CHECK(Gui::pays({})     == "");
    CHECK(Gui::paysMore({2, 1}));
    CHECK(Gui::paysMore({3, 2}));
    CHECK_FALSE(Gui::paysMore({1, 1}));
    CHECK_FALSE(Gui::paysMore({}));
}

//----------------------------------------------------------------

TEST_CASE("Words:percent and rolls")
{
    CHECK(Gui::percent(74, 116) == "63.79%");
    CHECK(Gui::percent(0, 0)    == "0.00%");

    using Format = Ctrl::RollHistoryFormat;
    const Gui::ShownRoll roll{.die1 = 6, .die2 = 5};
    CHECK(Gui::rollWords(roll, Format::Spaced)     == "11");
    CHECK(Gui::rollWords(roll, Format::Commas)     == "11,");
    CHECK(Gui::rollWords(roll, Format::DiceJoined) == "11(65)");
    CHECK(Gui::rollWords(roll, Format::DiceComma)  == "11(6,5)");
}

//----------------------------------------------------------------

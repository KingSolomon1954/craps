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

TEST_CASE("Words:how a player is doing")
{
    Gui::ShownPlayer player;
    CHECK(Gui::winsAndLosses(player) == "0.00% W, 0.00% L");
    CHECK(Gui::lastRoll(player)      == "$0, 0W, 0L");
    player.won      = 22;
    player.lost     = 45;
    player.lastWon  = 300;
    player.lastLost = 180;
    CHECK(Gui::winsAndLosses(player) == "32.84% W, 67.16% L");
    CHECK(Gui::betCounts(player)     == "67, 22W, 45L");
    CHECK(Gui::lastRoll(player)      == "+$120, 300W, 180L");
}

//----------------------------------------------------------------

TEST_CASE("Words:whether a bet works")
{
    Gui::ShownBet bet{BetName::Place, 6, 12};
    CHECK(Gui::workingWords(bet).empty());
    bet.off = true;
    CHECK(Gui::workingWords(bet) == "Not working on the next roll");
    bet.off   = false;
    bet.flags = "Working";
    bet.odds  = 10;
    CHECK(Gui::workingWords(bet) == "Odds working on the next roll (Working)");
}

//----------------------------------------------------------------

TEST_CASE("Words:the tip of a location")
{
    Gui::ShownOffer offer{.name = BetName::Come, .number = 6, .point = 6, .odds = true,
                          .minimum = 5, .maximum = 50, .multiple = 5, .pays = {6, 5}};
    CHECK(Gui::offerName(offer)     == "Come 6 odds");
    CHECK(Gui::offerPays(offer, {}) == "Pays 6 to 5");
    CHECK(Gui::offerWins(offer)     == "Wins on 6, loses on 7");
    CHECK(Gui::offerLimits(offer)   == "Min $5   Max $50   Multiples of $5");

    offer = {.name = BetName::DontCome, .number = 9, .point = 9, .odds = true};
    CHECK(Gui::offerWins(offer) == "Wins on 7, loses on 9");
    offer = {.name = BetName::Hardway, .number = 8, .point = 8, .minimum = 5, .maximum = 1000};
    CHECK(Gui::offerName(offer)   == "Hard 8");
    CHECK(Gui::offerLimits(offer) == "Min $5   Max $1,000");

    Gui::ShownTable table;
    table.field[2]  = {2, 1};
    table.field[3]  = {1, 1};
    table.field[12] = {3, 1};
    offer = {.name = BetName::Field};
    CHECK(Gui::offerPays(offer, table) == "Pays 1 to 1, 2 to 1 on 2, 3 to 1 on 12");

    CHECK(Gui::betWords({BetName::Come, 6, 10, 0})  == "$10");
    CHECK(Gui::betWords({BetName::Come, 6, 10, 25}) == "$10, odds $25");
}

//----------------------------------------------------------------

TEST_CASE("Words:a long text becomes lines of about the same length")
{
    using Lines = std::vector<std::string>;
    const auto width = [](const std::string& word)
    {
        return static_cast<float>(word.size());
    };
    CHECK(Gui::foldEvenly("", 20.0f, width).empty());
    CHECK(Gui::foldEvenly("one two", 20.0f, width) == Lines{"one two"});
    CHECK(Gui::foldEvenly("aaa bbb ccc ddd", 12.0f, width) ==
          Lines{"aaa bbb", "ccc ddd"});              // Not "aaa bbb ccc"
    CHECK(Gui::foldEvenly("a verylongword b", 6.0f, width) ==
          Lines{"a", "verylongword", "b"});
}

//----------------------------------------------------------------

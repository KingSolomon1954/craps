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

TEST_CASE("Words:the statistics of a bet")
{
    using Lines = std::vector<std::string>;
    Gui::ShownOffer offer{.name = BetName::Buy, .number = 4, .point = 4, .pays = {2, 1}};
    offer.stats.houseEdge = 1.0 / 60.0;
    offer.stats.against   = 2;
    offer.stats.infavor   = 1;
    offer.stats.fee       = {500, false, false};
    CHECK(Gui::betTitle(offer) == "Buy 4 Stats");
    CHECK(Gui::betRules(offer, {}) ==
          Lines{"Pays 2 to 1. True odds are 2 to 1",
                "Wins on 4, loses on 7",
                "The house takes 5% of the bet, in whole dollars, when it wins",
                "House edge 1.67%",
                "Stays until it wins or loses, but can be taken down",
                "It is off on come out rolls, unless you turn it on"});

    // About the bet, not the odds it takes now
    offer = {.name = BetName::PassLine, .point = 6, .odds = true, .pays = {6, 5}};
    CHECK(Gui::betTitle(offer) == "Pass Line Stats");
    const Lines line = Gui::betRules(offer, {});
    CHECK(line[0] == "Pays 1 to 1");
    CHECK(line[1].starts_with("Wins on 7 and 11"));
    CHECK(line.back() == "Has to stay once it has its number");

    offer = {.name = BetName::AnySeven, .pays = {4, 1}};
    CHECK(Gui::betRules(offer, {}).size() == 3);

    Gui::ShownBetStats stats{.profit = -1.0 / 66.0, .wagered = 164, .odds = 20};
    CHECK(Gui::expectedNet(stats) == "-$2.18");
    stats.profit = 0.1;
    CHECK(Gui::expectedNet(stats) == "+$14.40");
    CHECK(Gui::expectedNet({})    == "$0.00");
}

//----------------------------------------------------------------

TEST_CASE("Words:progressive bets")
{
    using Craps::ProgressiveKind;
    using Lines = std::vector<std::string>;
    CHECK(Gui::toOne(470) == "4.7 to 1");

    Gui::ShownProgressive bet{.kind = ProgressiveKind::PlaceRun, .number = 6, .wager = 10,
                              .nextCount = 1, .nextPays = 29};
    CHECK(Gui::progressiveWords(bet) ==
          Lines{"Place Run 6: $10", "Nothing counted yet", "Pays nothing if it ends now",
                "A count of 1 pays 0.29 to 1"});
    bet = {.kind = ProgressiveKind::DontPassRun, .wager = 10, .count = 3, .hits = {4, 5, 6},
           .paysNow = 70, .winsNow = 7, .nextCount = 4, .nextPays = 130, .bonus = 15000};
    CHECK(Gui::progressiveWords(bet) ==
          Lines{"DontPass Run: $10", "Points lost: 4, 5, 6",
                "Pays $7 if it ends now, 0.7 to 1", "A count of 4 pays 1.3 to 1",
                "The royal bonus of 150 to 1 is still possible"});

    const Gui::ShownLadder ladder{.kind = ProgressiveKind::PlaceRun, .number = 6,
                                  .tiers = {{2, 94}, {3, 230}}, .offComeOut = true};
    CHECK(Gui::ladderWords(ladder, 0)[1] == "Pays from a count of 2, 0.94 to 1");
    CHECK(Gui::ladderWords(ladder, 1)[1] == "Pays from a count of 2, 0.94 to 1");
    CHECK(Gui::ladderWords(ladder, 3)[1] == "A count of 3 pays 2.3 to 1");
    CHECK(Gui::ladderWords(ladder, 3)[2] == "Does not count come out rolls");
    for (ProgressiveKind kind : Craps::EnumProgressiveKind::enumerators)
    {
        CHECK_FALSE(Gui::progressiveCounts(kind).empty());
    }
}

//----------------------------------------------------------------

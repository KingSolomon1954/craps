//----------------------------------------------------------------
//
// File: TakeDownAllTest.cpp
//
//----------------------------------------------------------------

#include <controller/core/TakeDownAll.h>
#include <controller/core/UndoManager.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <memory>

using Craps::ProgressiveKind;

namespace {

struct TakeDownFixture
{
    TakeDownFixture()
    {
        Craps::TableConfig config;
        config.maxSessions    = 50;
        config.maxRecentRolls = 25;
        table = std::make_unique<Craps::CrapsTable>("Table-1", config);
        player.reset(Craps::Player::createPlayer("down-player"));
        REQUIRE(player->joinTable(*table));
        undo.clear();
    }
   ~TakeDownFixture() { undo.clear(); }

    std::unique_ptr<Craps::CrapsTable> table;
    std::unique_ptr<Craps::Player>     player;
    Ctrl::UndoManager& undo = Ctrl::UndoManager::instance();

    void undoLast()
    {
        std::string what;
        Gen::ErrorPass ep;
        REQUIRE(undo.undo(player->getPlayerId(), what, ep) == Gen::ReturnCode::Success);
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE_FIXTURE(TakeDownFixture, "TakeDownAll:everything, one undo step")
{
    const Gen::Money full = player->getBalance();
    REQUIRE(player->makeOrChangeBet(BetName::PassLine, 100, 0));
    REQUIRE(player->makeOrChangeBet(BetName::Field, 50, 0));
    REQUIRE(player->makeProgressiveBet(ProgressiveKind::PlaceRun, 6, 20));
    const Gen::Money left = player->getBalance();

    const Ctrl::TakenDown all = Ctrl::takeDownAll(*player, *table);
    CHECK(all.down == 3);
    CHECK(all.stay == 0);
    CHECK(all.returned == full - left);
    CHECK(all.message() == "Took down 3 bets, $170 back.");
    CHECK(player->getBalance() == full);
    CHECK(player->getBets().empty());
    CHECK(player->getNumProgressiveBets() == 0);
    CHECK(undo.depth(player->getPlayerId()) == 1);

    undoLast();
    CHECK(player->getBalance() == left);
    CHECK(player->getBets().size() == 2);
    CHECK(player->getNumProgressiveBets() == 1);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(TakeDownFixture, "TakeDownAll:some have to stay")
{
    REQUIRE(player->makeOrChangeBet(BetName::PassLine, 100, 0));
    REQUIRE(player->makeProgressiveBet(ProgressiveKind::PassLineRun, 0, 20));
    table->testRollDice(2, 2);                              // The point is 4
    CHECK(Ctrl::takeDownAll(*player, *table).message() ==
          "None of your bets can be taken down now.");
    CHECK_FALSE(undo.canUndo(player->getPlayerId()));

    // The step before is not part of it
    REQUIRE(player->makeOrChangeBet(BetName::Place, 60, 6));
    const Ctrl::TakenDown some = Ctrl::takeDownAll(*player, *table);
    CHECK(some.down == 1);
    CHECK(some.stay == 2);
    CHECK(some.message() == "Took down 1 bet, $60 back. 2 bets have to stay.");
    CHECK(player->getBets().size() == 1);
    undoLast();
    CHECK(player->findBet(BetName::Place, 6) != nullptr);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(TakeDownFixture, "TakeDownAll:the odds of bets that have to stay")
{
    REQUIRE(player->makeOrChangeBet(BetName::PassLine, 100, 0));
    table->testRollDice(2, 2);                              // The point is 4
    REQUIRE(player->makeOrChangeBet(BetName::Come, 100, 0));
    table->testRollDice(4, 4);                              // The Come bet is on 8
    const auto line = player->findBet(BetName::PassLine, 4);
    const auto come = player->findBet(BetName::Come, 8);
    REQUIRE(line);
    REQUIRE(come);
    REQUIRE(player->setOddsAmount(line, 200));
    Gen::ErrorPass ep;
    REQUIRE(player->setBetFlags(line, Craps::FlagStanding::Off, line->flagOneRoll(), ep) ==
            Gen::ReturnCode::Success);

    CHECK(Ctrl::takeDownAll(*player, *table).message() ==
          "Took down the odds on 1 bet, $200 back. 2 bets have to stay.");
    CHECK(line->oddsAmount() == 0);
    CHECK(line->contractAmount() == 100);
    undoLast();
    CHECK(line->oddsAmount() == 200);
    CHECK(line->flagStanding() == Craps::FlagStanding::Off);

    REQUIRE(player->setOddsAmount(come, 50));
    REQUIRE(player->makeOrChangeBet(BetName::Field, 10, 0));
    const Gen::Money before = player->getBalance();
    const Ctrl::TakenDown all = Ctrl::takeDownAll(*player, *table);
    CHECK(all.message() == "Took down 1 bet and the odds on 2 more, $260 back. "
                           "2 bets have to stay.");
    CHECK(player->getBalance() == before + 260);
    CHECK(undo.depth(player->getPlayerId()) == 1);
    undoLast();
    CHECK(player->getBalance() == before);
    CHECK(line->oddsAmount() == 200);
    CHECK(come->oddsAmount() == 50);
    CHECK(player->getBets().size() == 3);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(TakeDownFixture, "TakeDownAll:a rolled progressive bet is not put back")
{
    REQUIRE(player->makeProgressiveBet(ProgressiveKind::PlaceRun, 6, 20));
    table->testRollDice(2, 2);                              // Now it has been rolled
    REQUIRE(player->makeOrChangeBet(BetName::Place, 60, 6));
    CHECK(Ctrl::takeDownAll(*player, *table).down == 2);
    CHECK(undo.depth(player->getPlayerId()) == 1);
    undoLast();
    CHECK(player->findBet(BetName::Place, 6) != nullptr);
    CHECK(player->getNumProgressiveBets() == 0);
}

//----------------------------------------------------------------

TEST_CASE_FIXTURE(TakeDownFixture, "TakeDownAll:no bets")
{
    CHECK(Ctrl::takeDownAll(*player, *table).message() == "You have no bets on the table.");
    CHECK_FALSE(undo.canUndo(player->getPlayerId()));
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: OffersTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/Offers.h>
#include <gui/table/TableLayout.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <craps/TableConfig.h>
#include <doctest/doctest.h>
#include <algorithm>
#include <memory>

namespace {

struct Game
{
    std::unique_ptr<Craps::Player> player{Craps::Player::createPlayer("Ivy")};
    Craps::CrapsTable              table{"Table-1", config()};
    Ctrl::LastFill                 fills;

    Game() { REQUIRE(player->joinTable(table)); }

    static Craps::TableConfig config()
    {
        Craps::TableConfig c;
        c.maxSessions    = 50;
        c.maxRecentRolls = 25;
        return c;
    }

    Gui::ShownOffer offer(BetName name, unsigned number = 0)
    {
        const auto all = Gui::copyOffers(table, player->getPlayerId(),
                                         fills.getLastFills());
        const auto it = std::ranges::find_if(all, [&](const Gui::ShownOffer& o)
        {
            return o.name == name && o.number == number;
        });
        REQUIRE(it != all.end());
        return *it;
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE("Offers:one for every location of the felt")
{
    Game game;
    const Gui::TableLayout layout;
    const auto all = Gui::copyOffers(game.table, game.player->getPlayerId(), {});
    CHECK(all.size() == layout.spots().size() + 29);       // The progressive bets
    for (const Gui::ShownOffer& offer : all)
    {
        if (offer.place().isProgressive()) continue;
        CAPTURE(EnumBetName::toString(offer.name));
        CHECK(layout.find(offer.name, offer.number) != nullptr);
    }
    CHECK(Gui::copyOffers(game.table, "none", {}).empty());
}

//----------------------------------------------------------------

TEST_CASE("Offers:limits and what is allowed come from the engine")
{
    Game game;
    CHECK(game.offer(BetName::PassLine).whyNot.empty());
    CHECK(game.offer(BetName::PassLine).minimum == game.table.getMinLineBet());
    CHECK(game.offer(BetName::PassLine).maximum == game.table.getMaxLineBet());
    CHECK_FALSE(game.offer(BetName::Come).whyNot.empty());
    CHECK_FALSE(game.offer(BetName::Come, 6).whyNot.empty());

    const Gui::ShownOffer six = game.offer(BetName::Place, 6);
    CHECK(six.multiple % 6 == 0);
    CHECK(six.minimum % 6 == 0);
    CHECK(six.pays.pays == 7);
    CHECK(six.pays.to   == 6);

    game.table.testRollDice(4, 2);
    CHECK(game.offer(BetName::Come).whyNot.empty());
    CHECK_FALSE(game.offer(BetName::DontPass).whyNot.empty());
}

//----------------------------------------------------------------

TEST_CASE("Offers:a bet with its number takes odds")
{
    Game game;
    REQUIRE(game.player->makeOrChangeBet(BetName::PassLine, 10, 0));
    CHECK_FALSE(game.offer(BetName::PassLine).odds);
    CHECK(game.offer(BetName::PassLine).current == 10);

    game.table.testRollDice(4, 2);
    Gui::ShownOffer line = game.offer(BetName::PassLine);
    CHECK(line.odds);
    CHECK(line.point   == 6);
    CHECK(line.current == 0);
    CHECK(line.pays.pays == 6);
    CHECK(line.pays.to   == 5);

    // The most depends on the bet
    const auto limits = game.table.getBetAmountLimits(BetName::PassLine, 6, true, 10);
    CHECK(line.maximum  == limits.maximum);
    CHECK(line.multiple == limits.increment);
    REQUIRE(game.player->setOddsAmount(
        game.player->findBet(BetName::PassLine, 6), 20));
    CHECK(game.offer(BetName::PassLine).current == 20);

    REQUIRE(game.player->makeOrChangeBet(BetName::DontCome, 10, 0));
    CHECK_FALSE(game.offer(BetName::DontCome).odds);
    game.table.testRollDice(5, 4);
    CHECK(game.offer(BetName::DontCome, 9).odds);
    CHECK(game.offer(BetName::DontCome, 9).whyNot.empty());
    CHECK(game.offer(BetName::DontCome).current == 0);
}

//----------------------------------------------------------------

TEST_CASE("Offers:what the menu can do with the bet")
{
    using Ctrl::BetFlags::Change;
    using Changes = std::vector<Change>;
    Game game;
    CHECK_FALSE(game.offer(BetName::PassLine).removable);      // No bet yet
    REQUIRE(game.player->makeOrChangeBet(BetName::PassLine, 10, 0));
    REQUIRE(game.player->makeOrChangeBet(BetName::Place, 12, 8));
    CHECK(game.offer(BetName::PassLine).removable);
    CHECK_FALSE(game.offer(BetName::PassLine).takesFlags);
    CHECK(game.offer(BetName::Place, 8).takesFlags);
    CHECK(game.offer(BetName::Place, 8).flags == Changes{Change::TableDefault});

    auto placeBet = [&]
    {
        const Gui::ShownTable copy = Gui::copyTable(game.table, game.player->getPlayerId());
        const auto& bets = copy.seats[Gui::ShownTable::userSeat]->bets;
        return *std::ranges::find(bets, BetName::Place, &Gui::ShownBet::name);
    };
    CHECK(placeBet().off);                                     // On the come out
    CHECK(placeBet().flags.empty());

    game.table.testRollDice(4, 2);
    CHECK_FALSE(placeBet().off);
    REQUIRE(game.player->setOddsAmount(game.player->findBet(BetName::PassLine, 6), 20));
    const Gui::ShownOffer line = game.offer(BetName::PassLine);
    CHECK_FALSE(line.removable);
    CHECK(line.takesFlags);
    CHECK(line.betNow  == 10);
    CHECK(line.oddsNow == 20);

    Gen::ErrorPass ep;
    REQUIRE(game.player->setBetFlags(game.player->findBet(BetName::Place, 8),
                                     Craps::FlagStanding::Working,
                                     Craps::FlagOneRoll::Off, ep) ==
            Gen::ReturnCode::Success);
    CHECK(game.offer(BetName::Place, 8).flags ==
          Changes{Change::Working, Change::NotWorkingNextRoll});
    CHECK(placeBet().off);
    CHECK(placeBet().flags == "Working, Not-Working Next Roll");
}

//----------------------------------------------------------------

TEST_CASE("Offers:the last fill, for the bet and for its odds")
{
    Game game;
    game.fills.setLastFill({BetName::PassLine, 0, false, 15});
    game.fills.setLastFill({BetName::PassLine, 6, true,  50});
    game.fills.setLastFill({BetName::Place,    6, false, 30});
    CHECK(game.offer(BetName::PassLine).lastFill == 15);
    CHECK(game.offer(BetName::Place, 6).lastFill == 30);
    CHECK(game.offer(BetName::Place, 8).lastFill == 0);

    // After the come out, a fill made then comes first
    game.table.testRollDice(4, 2);
    CHECK(game.offer(BetName::PassLine).lastFill == 15);
    game.fills.setLastFill({BetName::PassLine, 6, false, 20});
    CHECK(game.offer(BetName::PassLine).lastFill == 20);

    REQUIRE(game.player->makeOrChangeBet(BetName::PassLine, 10, 0));
    CHECK(game.offer(BetName::PassLine).lastFill == 50);   // The odds now
}

//----------------------------------------------------------------

TEST_CASE("Offers:the user's QuickBets and AutoOdds are copied")
{
    Gui::ShownTable copy;
    copy.point  = 8;
    copy.offers = {{.name = BetName::PassLine}, {.name = BetName::Come},
                   {.name = BetName::Come, .number = 5, .point = 5},
                   {.name = BetName::Place, .number = 6, .point = 6}};
    Ctrl::AutoOdds odds;
    CHECK(odds.setMultiple(BetName::PassLine, 8, 3).empty());
    CHECK(odds.setAmount(BetName::Come, 5, 50).empty());
    Ctrl::QuickBets quick;
    CHECK(quick.create("Six", {.betName = BetName::Place, .pivot = 6,
                               .amount = 12}).empty());
    Gui::copyAutomation(copy, quick, odds);
    CHECK(copy.offers[0].autoPoint == 8);              // Of the table
    CHECK(copy.offers[0].autoOdds  == "3x");
    CHECK(copy.offers[1].autoPoint == 0);              // Has no number yet
    CHECK(copy.offers[1].autoOdds.empty());
    CHECK(copy.offers[2].autoOdds  == "$50");
    CHECK(copy.offers[3].autoPoint == 0);
    REQUIRE(copy.quickBets.size() == 1);
    CHECK(copy.quickBets[0].name == "Six");
    CHECK(copy.quickBets[0].bets == "Place 6 $12");
    REQUIRE(copy.quickBets[0].each.size() == 1);
    CHECK(copy.quickBets[0].each[0].place == Gui::BetPlace{BetName::Place, 6});
    CHECK(copy.quickBets[0].each[0].words == "Place 6 $12");
    CHECK(copy.quickBets[0].each[0].amount == 12);
    CHECK(copy.autoOdds.on);
    CHECK(copy.autoOdds.anySet);
    REQUIRE(copy.autoOdds.bets.size() == 4);
    CHECK(copy.autoOdds.bets[0].name == BetName::PassLine);
    CHECK(copy.autoOdds.bets[0].all == "8:3x");
    CHECK(copy.autoOdds.bets[0].each[3] == "3x");
    CHECK(copy.autoOdds.bets[0].each[0] == "none");
}

//----------------------------------------------------------------

TEST_CASE("Offers:how a bet did this session")
{
    Game game;
    REQUIRE(game.player->makeOrChangeBet(BetName::PassLine, 10, 0));
    game.table.testRollDice(4, 2);
    REQUIRE(game.player->setOddsAmount(
        game.player->findBet(BetName::PassLine, 6), 20));
    REQUIRE(game.player->makeOrChangeBet(BetName::Place, 12, 8));
    game.table.testRollDice(4, 4);                             // Place 8 pays 14
    game.table.testRollDice(3, 4);                             // Seven out

    const Gui::ShownBetStats line = game.offer(BetName::PassLine).stats;
    CHECK(line.won     == 0);
    CHECK(line.lost    == 1);
    CHECK(line.wagered == 30);
    CHECK(line.odds    == 20);
    CHECK(line.net     == -30);
    CHECK(line.diceLost == 1);

    const Gui::ShownBetStats eight = game.offer(BetName::Place, 8).stats;
    CHECK(eight.won     == 1);
    CHECK(eight.lost    == 1);                                 // It stayed up
    CHECK(eight.net     == 14 - 12);
    CHECK(eight.diceWon == 1);
    CHECK(eight.winRate == doctest::Approx(5.0 / 11.0));
    CHECK(eight.against == 6);
    CHECK(game.offer(BetName::Place, 6).stats.won == 0);
    CHECK(eight.fee.hundredths == 0);
    CHECK(game.offer(BetName::Buy, 4).stats.fee.hundredths ==
          game.table.getTableRules().buyCommission.basisPoints);
}

//----------------------------------------------------------------

TEST_CASE("Offers:a progressive bet, before and after its first roll")
{
    using Craps::ProgressiveKind;
    Game game;
    Ctrl::LastFill::LastFillEntry fill;
    fill.progressive = ProgressiveKind::PlaceRun;
    fill.pivot       = 6;
    fill.amount      = 15;
    game.fills.setLastFill(fill);
    const auto offer = [&](ProgressiveKind kind, unsigned number)
    {
        Gui::ShownTable shown;
        shown.offers = Gui::copyOffers(game.table, game.player->getPlayerId(),
                                       game.fills.getLastFills());
        const Gui::ShownOffer* found =
            Gui::findOffer(shown, {BetName::Invalid, number, kind});
        REQUIRE(found);
        return *found;
    };
    const auto run   = [&] { return offer(ProgressiveKind::PassLineRun, 0); };
    const auto place = [&] { return offer(ProgressiveKind::PlaceRun, 6); };

    CHECK(run().whyNot.empty());
    CHECK(run().minimum  == 5);
    CHECK(run().maximum  == 99);
    CHECK(run().multiple == 1);
    CHECK(run().lastFill == 0);
    CHECK(place().lastFill == 15);
    CHECK(offer(ProgressiveKind::PlaceRun, 8).lastFill == 0);

    REQUIRE(game.player->makeProgressiveBet(ProgressiveKind::PassLineRun, 0, 10));
    CHECK(run().whyNot.empty());
    CHECK(run().current == 10);
    CHECK(run().returns == 10);
    CHECK(run().removable);

    game.table.testRollDice(2, 2);                         // The point is 4
    CHECK(run().whyNot.contains("fixed"));
    CHECK_FALSE(run().removable);
    CHECK_FALSE(offer(ProgressiveKind::EdgeRatchet, 0).whyNot.empty());

    REQUIRE(place().whyNot.empty());
    REQUIRE(game.player->makeProgressiveBet(ProgressiveKind::PlaceRun, 6, 10));
    game.table.testRollDice(1, 5);
    CHECK(place().removable);
    CHECK(place().returns == 12);                          // 0.29 to 1, rounded down

    game.table.testRollDice(3, 4);
    CHECK(place().betId       == 0);
    CHECK(place().stats.won   == 1);
    CHECK(place().stats.net   == 2);
    CHECK(run().stats.lost    == 1);
    CHECK(run().stats.net     == -10);
    CHECK(run().stats.wagered == 10);
}

//----------------------------------------------------------------

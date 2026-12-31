//----------------------------------------------------------------
//
// File: BetPlanTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetPlan.h>
#include <doctest/doctest.h>

using Click = Gui::BetPlan::Click;
using Gui::planBet;
using Gui::ShownOffer;

//----------------------------------------------------------------

TEST_CASE("BetPlan:chips add and the last fill replaces")
{
    ShownOffer offer{.name = BetName::Place, .number = 6, .minimum = 12,
                     .maximum = 60, .multiple = 6};
    CHECK(planBet(offer, 0, 1000).click == Click::NeedsChips);  // No fill either
    CHECK(planBet(offer, 0, 1000).words == "Pick chips below to bet");

    CHECK(planBet(offer, 12, 1000).click == Click::Bets);
    CHECK(planBet(offer, 12, 1000).total == 12);
    CHECK(planBet(offer, 12, 1000).words == "Click to bet $12 (chip bar)");

    offer.lastFill = 30;
    CHECK(planBet(offer, 0, 1000).total == 30);
    CHECK(planBet(offer, 0, 1000).words == "Click to bet $30 (last fill)");
    CHECK(planBet(offer, 12, 1000).total == 12);      // Chips come first

    offer.current = 12;
    CHECK(planBet(offer, 6, 1000).total == 18);
    CHECK(planBet(offer, 6, 1000).words == "Click to add $6 (chip bar), making the bet $18");

    // The last fill does not matter once there is a bet
    CHECK(planBet(offer, 0, 1000).click == Click::NeedsChips);
    CHECK(planBet(offer, 0, 1000).words == "Pick chips below to change");
}

//----------------------------------------------------------------

TEST_CASE("BetPlan:says why a click does nothing")
{
    ShownOffer offer{.name = BetName::Come, .number = 6, .odds = true,
                     .minimum = 5, .maximum = 50, .multiple = 5, .current = 25};
    CHECK(planBet(offer, 7, 1000).words  == "$32 is not a multiple of $5.");
    CHECK(planBet(offer, 30, 1000).words == "$55 is over the maximum.");
    CHECK(planBet(offer, 25, 20).words   == "Your balance is only $20.");
    CHECK(planBet(offer, 25, 25).words   == "Click to add $25 (chip bar), making the odds $50");

    CHECK(planBet(offer, 7, 1000).click  == Click::WrongAmount);

    offer.lastFill = 100;
    offer.current  = 0;
    CHECK(planBet(offer, 0, 1000).words  == "Last fill $100 is over the maximum.");
    CHECK(planBet(offer, 0, 1000).click  == Click::WrongAmount);
    CHECK(planBet(offer, 25, 1000).words == "Click to bet $25 odds (chip bar)");
    offer.minimum = 10;
    CHECK(planBet(offer, 5, 1000).words  == "$5 is under the minimum.");

    offer.whyNot = "Betting is closed.";
    CHECK(planBet(offer, 10, 1000).click == Click::NotAllowed);
    CHECK(planBet(offer, 10, 1000).words == "Betting is closed.");
}

//----------------------------------------------------------------

TEST_CASE("BetPlan:a progressive wager counts its steps from the minimum")
{
    const Gui::ShownOffer offer{.progressive = Craps::ProgressiveKind::FieldRun,
                                .minimum = 5, .maximum = 99, .multiple = 2};
    CHECK(Gui::whyNotTotal(offer, 7, 100, "$7").empty());
    CHECK(Gui::whyNotTotal(offer, 8, 100, "$8") == "$8 is not $5 plus a multiple of $2.");
    CHECK_FALSE(Gui::whyNotTotal(offer, 100, 100, "$100").empty());
}

//----------------------------------------------------------------

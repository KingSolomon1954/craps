//----------------------------------------------------------------
//
// File: BetPlanTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetPlan.h>
#include <doctest/doctest.h>

using Gui::planBet;
using Gui::ShownOffer;

//----------------------------------------------------------------

TEST_CASE("BetPlan:chips add and the last fill replaces")
{
    ShownOffer offer{.name = BetName::Place, .number = 6, .minimum = 12,
                     .maximum = 60, .multiple = 6};
    CHECK_FALSE(planBet(offer, 0, 1000).ok);          // Neither chips nor a fill

    CHECK(planBet(offer, 12, 1000).ok);
    CHECK(planBet(offer, 12, 1000).total == 12);
    CHECK(planBet(offer, 12, 1000).words == "Click to bet $12 (chip bar)");

    offer.lastFill = 30;
    CHECK(planBet(offer, 0, 1000).total == 30);
    CHECK(planBet(offer, 0, 1000).words == "Click to bet $30 (last fill)");
    CHECK(planBet(offer, 12, 1000).total == 12);      // Chips come first

    offer.current = 12;
    CHECK(planBet(offer, 6, 1000).total == 18);
    CHECK(planBet(offer, 6, 1000).words == "Click to add $6 (chip bar), making the bet $18");
    CHECK(planBet(offer, 0, 1000).words == "Click to change the bet to $30 (last fill)");
    CHECK(planBet(offer, 0, 1000).total == 30);       // Not 42

    offer.current = 30;
    CHECK_FALSE(planBet(offer, 0, 1000).ok);          // Already there
    offer.current = 42;
    CHECK(planBet(offer, 0, 0).total == 30);          // Less costs nothing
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

    offer.lastFill = 100;
    CHECK(planBet(offer, 0, 1000).words  == "Last fill $100 is over the maximum.");

    offer.current = 0;
    CHECK(planBet(offer, 25, 1000).words == "Click to bet $25 odds (chip bar)");
    offer.minimum = 10;
    CHECK(planBet(offer, 5, 1000).words  == "$5 is under the minimum.");

    offer.whyNot = "Betting is closed.";
    CHECK_FALSE(planBet(offer, 10, 1000).ok);
    CHECK(planBet(offer, 10, 1000).words == "Betting is closed.");
}

//----------------------------------------------------------------

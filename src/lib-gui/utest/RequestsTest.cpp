//----------------------------------------------------------------
//
// File: RequestsTest.cpp
//
//----------------------------------------------------------------

#include <gui/core/Requests.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>
#include <doctest/doctest.h>
#include <future>
#include <memory>
#include <utility>

namespace {

// The next event of a kind that is published
template<typename Event>
std::future<Event>
next()
{
    auto promise = std::make_shared<std::promise<Event>>();
    auto done    = std::make_shared<bool>(false);
    Gen::EventManager::instance().subscribe<Event>([promise, done](const Event& ev)
    {
        if (!std::exchange(*done, true)) promise->set_value(ev);
    });
    return promise->get_future();
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("Requests:each click becomes the Controller's request")
{
    using What = Gui::TableAction::What;

    auto bet = next<Ctrl::ReqMakeBet>();
    Gui::sendRequest({}, "Ivy");  // Nothing
    Gui::sendRequest({What::Bet, {.name = BetName::Place, .number = 6, .total = 12}},
                     "Ivy");
    const Ctrl::ReqMakeBet made = bet.get();
    CHECK(made.playerId       == "Ivy");
    CHECK(made.betName        == BetName::Place);
    CHECK(made.pivot          == 6);
    CHECK(made.contractAmount == 12);

    auto odds = next<Ctrl::ReqOddsBet>();
    Gui::sendRequest({What::Bet, {.name = BetName::Come, .number = 6, .odds = true,
                                  .betId = 7, .total = 25}}, "Ivy");
    const Ctrl::ReqOddsBet added = odds.get();
    CHECK(added.playerId   == "Ivy");
    CHECK(added.betId      == 7);
    CHECK(added.oddsAmount == 25);

    auto undo = next<Ctrl::ReqUndoBet>();
    Gui::sendRequest({What::Undo}, "Ivy");
    CHECK(undo.get().playerId == "Ivy");

    auto roll = next<Ctrl::ReqRollDice>();
    Gui::sendRequest({What::Roll}, "Ivy");
    (void) roll.get();
}

//----------------------------------------------------------------

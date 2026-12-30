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

    auto remove = next<Ctrl::ReqRemoveBet>();
    Gui::sendRequest({What::RemoveBet, {.betId = 7}}, "Ivy");
    const Ctrl::ReqRemoveBet removed = remove.get();
    CHECK(removed.playerId == "Ivy");
    CHECK(removed.betId    == 7);

    using namespace Ctrl::BetFlags;
    auto flag = next<Ctrl::ReqSetBetFlags>();
    Gui::sendRequest({What::SetFlags, {.betId = 7}, {false, Change::Working}}, "Ivy");
    const Ctrl::ReqSetBetFlags one = flag.get();
    CHECK(one.playerId == "Ivy");
    CHECK(one.scope    == Scope::Bet);
    CHECK(one.betId    == 7);
    CHECK(one.change   == Change::Working);

    auto flags = next<Ctrl::ReqSetBetFlags>();
    Gui::sendRequest({What::SetFlags, {.betId = 7}, {true, Change::NotWorking}}, "Ivy");
    CHECK(flags.get().scope == Scope::All);

    auto hold = next<Ctrl::ReqSetPaused>();
    Gui::holdCountdown(true);
    const Ctrl::ReqSetPaused held = hold.get();
    CHECK(held.paused);
    CHECK(held.kind == Ctrl::PauseKind::Surface);

    auto autoOdds = next<Ctrl::ReqEditAutoOdds>();
    Gui::TableAction action{What::SetAutoOdds, {.name = BetName::Come}};
    action.autoOdds = {.point = 6, .most = true};
    Gui::sendRequest(action, "Ivy");
    const Ctrl::ReqEditAutoOdds set = autoOdds.get();
    CHECK(set.playerId == "Ivy");
    CHECK(set.action   == Ctrl::ReqEditAutoOdds::Action::Set);
    CHECK(set.betName  == BetName::Come);
    CHECK(set.point    == 6);
    CHECK(set.maxOdds);

    auto quick = next<Ctrl::ReqEditQuickBets>();
    action = {What::SaveQuickBet, {.name = BetName::Place, .number = 6, .total = 12}};
    action.quickBet = {"Inside", true};
    Gui::sendRequest(action, "Ivy");
    const Ctrl::ReqEditQuickBets saved = quick.get();
    CHECK(saved.playerId     == "Ivy");
    CHECK(saved.action       == Ctrl::ReqEditQuickBets::Action::Create);
    CHECK(saved.name         == "Inside");
    CHECK(saved.spec.betName == BetName::Place);
    CHECK(saved.spec.pivot   == 6);
    CHECK(saved.spec.amount  == 12);
    CHECK_FALSE(saved.spec.isOdds);

    auto undo = next<Ctrl::ReqUndoBet>();
    Gui::sendRequest({What::Undo}, "Ivy");
    CHECK(undo.get().playerId == "Ivy");

    auto roll = next<Ctrl::ReqRollDice>();
    Gui::sendRequest({What::Roll}, "Ivy");
    (void) roll.get();
}

//----------------------------------------------------------------

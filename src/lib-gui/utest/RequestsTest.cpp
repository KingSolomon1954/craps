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

    auto change = next<Ctrl::ReqSwitchPlayer>();
    Gui::sendRequest({.what = What::SwitchPlayer, .player = {"Bob", ""}}, "Ivy");
    CHECK(change.get().playerId == "Bob");

    for (const auto& [what, wanted] :
         {std::pair{What::RenamePlayer, Ctrl::PlayerAction::Rename},
          std::pair{What::BuddyJoins,   Ctrl::PlayerAction::BuddyJoins},
          std::pair{What::DeletePlayer, Ctrl::PlayerAction::Delete},
          std::pair{What::BuddyPlays,   Ctrl::PlayerAction::BuddyPlays},
          std::pair{What::BuddyWatches, Ctrl::PlayerAction::BuddyWatches},
          std::pair{What::BuddyLeaves,  Ctrl::PlayerAction::BuddyLeaves}})
    {
        auto manage = next<Ctrl::ReqManagePlayer>();
        Gui::sendRequest({.what = what, .player = {"Bob", "Rob"}}, "Ivy");
        const Ctrl::ReqManagePlayer request = manage.get();
        CHECK(request.action   == wanted);
        CHECK(request.playerId == "Bob");
        CHECK(request.name     == "Rob");
    }

    auto hold = next<Ctrl::ReqSetPaused>();
    Gui::holdCountdown(true);
    const Ctrl::ReqSetPaused held = hold.get();
    CHECK(held.paused);
    CHECK(held.kind == Ctrl::PauseKind::Surface);

    hold = next<Ctrl::ReqSetPaused>();
    Gui::sendRequest({.what = What::PauseBuddyRolls, .pause = true}, "Ivy");
    const Ctrl::ReqSetPaused byUser = hold.get();
    CHECK(byUser.paused);
    CHECK(byUser.kind == Ctrl::PauseKind::User);

    auto rolls = next<Ctrl::ReqSetBuddyRollSettings>();
    Gui::sendRequest({.what = What::SetBuddyRolls, .buddyRolls = {.automation = true}}, "Ivy");
    CHECK(rolls.get().settings.automation);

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

    using Craps::ProgressiveKind;
    const Gui::BetOrder progressive{.number = 6, .betId = 9, .total = 15,
                                    .progressive = ProgressiveKind::PlaceRun};
    auto run = next<Ctrl::ReqMakeProgressiveBet>();
    Gui::sendRequest({What::Bet, progressive}, "Ivy");
    const Ctrl::ReqMakeProgressiveBet running = run.get();
    CHECK(running.playerId == "Ivy");
    CHECK(running.kind     == ProgressiveKind::PlaceRun);
    CHECK(running.number   == 6);
    CHECK(running.wager    == 15);

    auto down = next<Ctrl::ReqRemoveProgressiveBet>();
    Gui::sendRequest({What::RemoveBet, progressive}, "Ivy");
    CHECK(down.get().progressiveId == 9);

    auto allDown = next<Ctrl::ReqTakeDownAllBets>();
    Gui::sendRequest({What::TakeDownAll}, "Ivy");
    CHECK(allDown.get().playerId == "Ivy");

    auto quickRun = next<Ctrl::ReqEditQuickBets>();
    action = {What::SaveQuickBet, progressive};
    action.quickBet = {"Inside", false};
    Gui::sendRequest(action, "Ivy");
    const Ctrl::ReqEditQuickBets kept = quickRun.get();
    CHECK(kept.spec.progressive == ProgressiveKind::PlaceRun);
    CHECK(kept.spec.pivot       == 6);
    CHECK(kept.spec.amount      == 15);

    auto format = next<Ctrl::ReqSetRollHistoryFormat>();
    Gui::sendRequest({.what = What::SetRollFormat,
                      .rollFormat = Ctrl::RollHistoryFormat::DiceComma}, "Ivy");
    CHECK(format.get().format == Ctrl::RollHistoryFormat::DiceComma);

    auto fresh = next<Ctrl::ReqManagePlayer>();
    Gui::sendRequest({.what = What::CreatePlayer,
                      .player = {"", "Rose", "Likes the field"}}, "Ivy");
    const Ctrl::ReqManagePlayer create = fresh.get();
    CHECK(create.action      == Ctrl::PlayerAction::Create);
    CHECK(create.name        == "Rose");
    CHECK(create.description == "Likes the field");

    auto go = next<Ctrl::ReqSwitchTable>();
    Gui::sendRequest({.what = What::SwitchTable, .table = {"T-2", false}}, "Ivy");
    const Ctrl::ReqSwitchTable going = go.get();
    CHECK(going.tableId == "T-2");
    CHECK_FALSE(going.buddiesFollow);

    auto follow = next<Ctrl::ReqSetBuddyFollow>();
    Gui::sendRequest({.what = What::SetBuddyFollow,
                      .table = {.follow = Ctrl::BuddyFollow::Ask}}, "Ivy");
    CHECK((follow.get().value == Ctrl::BuddyFollow::Ask));   // No text for doctest

    auto undo = next<Ctrl::ReqUndoBet>();
    Gui::sendRequest({What::Undo}, "Ivy");
    CHECK(undo.get().playerId == "Ivy");

    auto roll = next<Ctrl::ReqRollDice>();
    Gui::sendRequest({What::Roll}, "Ivy");
    (void) roll.get();
}

//----------------------------------------------------------------

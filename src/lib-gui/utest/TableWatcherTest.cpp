//----------------------------------------------------------------
//
// File: TableWatcherTest.cpp
//
//----------------------------------------------------------------

#include <gui/core/TableWatcher.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>
#include <doctest/doctest.h>
#include <atomic>
#include <future>
#include <memory>

namespace {

// Returns when the event thread has handled everything published so far
void waitForEvents()
{
    struct Done { std::shared_ptr<std::promise<void>> promise; };
    static const bool once = []
    {
        Gen::EventManager::instance().subscribe<Done>(
            [](const Done& done) { done.promise->set_value(); });
        return true;
    }();
    (void) once;
    const auto promise = std::make_shared<std::promise<void>>();
    Gen::EventManager::instance().publish(Done{promise});
    promise->get_future().wait();
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("TableWatcher:gives the newest copy once, until it is stopped")
{
    std::atomic<unsigned> copies{0};
    Gui::TableWatcher watcher;
    CHECK_FALSE(watcher.take());

    watcher.start([&]
    {
        Gui::ShownTable t;
        t.rolls = ++copies;
        return t;
    });
    waitForEvents();
    const auto first = watcher.take();
    REQUIRE(first);
    CHECK(first->rolls == 1);
    CHECK_FALSE(watcher.take());

    Gen::EventManager::instance().publish(Ctrl::UslPlayerBalanceChanged{});
    Gen::EventManager::instance().publish(Ctrl::UslBettingOpened{});
    waitForEvents();
    const auto newest = watcher.take();
    REQUIRE(newest);
    CHECK(newest->rolls == 3);

    CHECK_FALSE(watcher.takeNotice());
    Ctrl::RspUndoBet undone;
    undone.accepted    = true;
    undone.description = "Took it down";
    Gen::EventManager::instance().publish(undone);
    waitForEvents();
    CHECK(watcher.take());
    const auto notice = watcher.takeNotice();
    REQUIRE(notice);
    CHECK(notice->good);
    CHECK(notice->words == "Took it down");

    Ctrl::RspSwitchTable moved;
    moved.switched           = true;
    moved.toTableName        = "High Roller";
    moved.numBuddiesFollowed = 2;
    moved.numBetsReturned    = 1;
    Gen::EventManager::instance().publish(moved);
    waitForEvents();
    const auto arrived = watcher.takeNotice();
    REQUIRE(arrived);
    CHECK(arrived->words == "Now at High Roller. 2 buddies came along. 1 bet came down.");
    (void) watcher.take();
    Gen::EventManager::instance().publish(Ctrl::ReqSetBuddyFollow{});
    waitForEvents();
    waitForEvents();                             // It asks for the copy in turn
    CHECK(watcher.take());

    Ctrl::UslAutoRollTimer timer;
    timer.what = Ctrl::UslAutoRollTimer::What::Started;
    Gen::EventManager::instance().publish(timer);
    timer.what = Ctrl::UslAutoRollTimer::What::Paused;
    Gen::EventManager::instance().publish(timer);
    waitForEvents();
    const auto both = watcher.takeTimer();
    REQUIRE(both.size() == 2);
    CHECK((both[1].what == Ctrl::UslAutoRollTimer::What::Paused));
    CHECK(watcher.takeTimer().empty());

    Ctrl::RspMakeBet refused;
    refused.error.setDescription("Too late");
    Gen::EventManager::instance().publish(refused);
    waitForEvents();
    CHECK(watcher.take());                       // Puts right what was counted on
    const auto why = watcher.takeNotice();
    REQUIRE(why);
    CHECK_FALSE(why->good);
    CHECK(why->words == "Too late");
    CHECK_FALSE(watcher.takeNotice());

    Ctrl::UslAutoOddsApplied odds;
    odds.skipped       = 1;
    odds.headline      = "AutoOdds: 0 placed, 1 skipped";
    odds.skippedDetail = "PassLine odds $50: too little money";
    Gen::EventManager::instance().publish(odds);
    Ctrl::RspApplyQuickBets applied;
    applied.accepted = true;
    applied.name     = "Inside";
    applied.headline = "2 placed";
    waitForEvents();
    CHECK(watcher.take());
    const auto skipped = watcher.takeNotice();
    REQUIRE(skipped);
    CHECK_FALSE(skipped->good);
    CHECK(skipped->words == odds.headline + "\n" + odds.skippedDetail);
    Gen::EventManager::instance().publish(applied);
    waitForEvents();
    CHECK(watcher.take());
    const auto placed = watcher.takeNotice();
    REQUIRE(placed);
    CHECK(placed->good);
    CHECK(placed->words == "Inside: 2 placed");

    watcher.stop();
    Gen::EventManager::instance().publish(Ctrl::UslBettingOpened{});
    waitForEvents();
    CHECK(copies == 9);
    CHECK_FALSE(watcher.take());
}

//----------------------------------------------------------------

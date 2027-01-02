//----------------------------------------------------------------
//
// File: TableWatcher.cpp
//
//----------------------------------------------------------------

#include <gui/core/TableWatcher.h>
#include <controller/core/GameEvents.h>
#include <gen/EventManager.h>
#include <mutex>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

struct TableWatcher::Inbox
{
    std::mutex                mutex;
    Copy                      copy;     // Empty when closed
    std::optional<ShownTable> newest;
    std::optional<Notice>     notice;
    std::vector<Ctrl::UslAutoRollTimer> timer;

    void onChange()
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (copy) newest = copy();
    }

    void onAnswer(bool accepted, const std::string& done, const Gen::ErrorPass& error,
                  bool allDone = true)
    {
        onChange();
        std::lock_guard<std::mutex> lock(mutex);
        if (!accepted)          notice = Notice{error.description(), false};
        else if (!done.empty()) notice = Notice{done, allDone};
    }
};

namespace {

/// Asks for the first copy, on the event thread like all the others
struct CopyNow {};

template<typename... Events, typename Inbox>
void
subscribeTo(const std::shared_ptr<Inbox>& inbox)
{
    (Gen::EventManager::instance().subscribe<Events>(
        [inbox](const Events&) { inbox->onChange(); }), ...);
}

//----------------------------------------------------------------

std::string
withReasons(const std::string& headline, const std::string& reasons)
{
    return reasons.empty() ? headline : headline + "\n" + reasons;
}

//----------------------------------------------------------------

std::string
managed(const Ctrl::RspManagePlayer& rsp)
{
    switch (rsp.action)
    {
        case Ctrl::PlayerAction::Rename:      return "Your name is now " + rsp.name;
        case Ctrl::PlayerAction::BuddyJoins:  return rsp.name + " joined the table";
        case Ctrl::PlayerAction::BuddyLeaves: return rsp.name + " left the table";
        case Ctrl::PlayerAction::Create:
            return rsp.name + " is ready. To play as " + rsp.name + ", use Switch to Player.";
        case Ctrl::PlayerAction::Delete:
            return rsp.name + " is deleted. The file is in the trash folder of the players.";
        case Ctrl::PlayerAction::BuddyPlays:   return rsp.name + " makes bets";
        case Ctrl::PlayerAction::BuddyWatches: return rsp.name + " only watches now";
    }
    return "";
}

//----------------------------------------------------------------

std::string
atNewTable(const Ctrl::RspSwitchTable& rsp)
{
    const auto count = [](unsigned number, const char* one, const char* many)
    {
        return std::to_string(number) + (number == 1 ? one : many);
    };
    std::string words = "Now at " + rsp.toTableName + ".";
    if (rsp.numBuddiesFollowed > 0)
    {
        words += " " + count(rsp.numBuddiesFollowed, " buddy", " buddies") + " came along.";
    }
    if (rsp.numBuddiesLeft > 0)
    {
        words += " " + count(rsp.numBuddiesLeft, " buddy", " buddies") + " left the game.";
    }
    if (rsp.numBetsReturned > 0)
    {
        words += " " + count(rsp.numBetsReturned, " bet", " bets") + " came down.";
    }
    return words;
}

} // namespace

//----------------------------------------------------------------

TableWatcher::~TableWatcher()
{
    stop();
}

//----------------------------------------------------------------

void
TableWatcher::start(Copy copy)
{
    stop();
    inbox_ = std::make_shared<Inbox>();
    inbox_->copy = std::move(copy);
    subscribeTo<
        CopyNow,
        Ctrl::UslBettingOpened,
        Ctrl::UslDiceNewValue,
        Ctrl::UslPointEstablished,
        Ctrl::UslSevenOut,
        Ctrl::UslPassLineWinner,
        Ctrl::UslNewShooter,
        Ctrl::UslTableBetsChanged,
        Ctrl::UslTableBalanceChanged,
        Ctrl::UslTableLastRollStatsChanged,
        Ctrl::UslTableSessionStatsChanged,
        Ctrl::UslRollHistoryFormatChanged,
        Ctrl::UslTableSwitched,
        Ctrl::UslPlayerBetsChanged,
        Ctrl::UslPlayerSessionStatsChanged,
        Ctrl::UslPlayerLastRollStatsChanged,
        Ctrl::UslPlayerBalanceChanged,
        Ctrl::UslPlayerJoinedTable,
        Ctrl::UslPlayerLeftTable,
        Ctrl::UslPlayerRenamed,
        Ctrl::UslUserPlayerSwitched>(inbox_);

    auto& events = Gen::EventManager::instance();
    events.subscribe<Ctrl::RspMakeBet>([inbox = inbox_](const Ctrl::RspMakeBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, "", rsp.error);
    });
    events.subscribe<Ctrl::RspOddsBet>([inbox = inbox_](const Ctrl::RspOddsBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, "", rsp.error);
    });
    events.subscribe<Ctrl::RspRemoveBet>([inbox = inbox_](const Ctrl::RspRemoveBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, "", rsp.error);
    });
    events.subscribe<Ctrl::RspMakeProgressiveBet>(
        [inbox = inbox_](const Ctrl::RspMakeProgressiveBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, "", rsp.error);
    });
    events.subscribe<Ctrl::RspRemoveProgressiveBet>(
        [inbox = inbox_](const Ctrl::RspRemoveProgressiveBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, "Took down your progressive bet, " +
                        Gen::MoneyUtils::toString(rsp.returned) + " back", rsp.error);
    });
    events.subscribe<Ctrl::RspTakeDownAllBets>(
        [inbox = inbox_](const Ctrl::RspTakeDownAllBets& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.message, rsp.error);
    });
    events.subscribe<Ctrl::RspSetBetFlags>([inbox = inbox_](const Ctrl::RspSetBetFlags& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.message, rsp.error);
    });
    events.subscribe<Ctrl::RspEditQuickBets>(
        [inbox = inbox_](const Ctrl::RspEditQuickBets& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.message, rsp.error);
    });
    events.subscribe<Ctrl::RspEditAutoOdds>(
        [inbox = inbox_](const Ctrl::RspEditAutoOdds& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.message, rsp.error);
    });
    events.subscribe<Ctrl::RspApplyQuickBets>(
        [inbox = inbox_](const Ctrl::RspApplyQuickBets& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.name + ": " + withReasons(rsp.headline,
                        rsp.skippedDetail), rsp.error, rsp.skipped == 0);
    });
    events.subscribe<Ctrl::UslAutoOddsApplied>(
        [inbox = inbox_](const Ctrl::UslAutoOddsApplied& usl)
    {
        inbox->onAnswer(true, withReasons(usl.headline, usl.skippedDetail), {},
                        usl.skipped == 0);
    });
    events.subscribe<Ctrl::RspSwitchPlayer>(
        [inbox = inbox_](const Ctrl::RspSwitchPlayer& rsp)
    {
        inbox->onAnswer(rsp.switched, "", rsp.error);  // The table says who it is now
    });
    events.subscribe<Ctrl::RspManagePlayer>(
        [inbox = inbox_](const Ctrl::RspManagePlayer& rsp)
    {
        inbox->onAnswer(rsp.ok, managed(rsp), rsp.error);
    });
    events.subscribe<Ctrl::RspSwitchTable>(
        [inbox = inbox_](const Ctrl::RspSwitchTable& rsp)
    {
        inbox->onAnswer(rsp.switched, atNewTable(rsp), rsp.error);
    });
    events.subscribe<Ctrl::ReqSetBuddyFollow>([](const Ctrl::ReqSetBuddyFollow&)
    {
        Gen::EventManager::instance().publish(CopyNow{});   // It has no answer
    });
    events.subscribe<Ctrl::ReqSetBuddyRollSettings>([](const Ctrl::ReqSetBuddyRollSettings&)
    {
        Gen::EventManager::instance().publish(CopyNow{});   // The same
    });
    events.subscribe<Ctrl::UslAutoRollTimer>(
        [inbox = inbox_](const Ctrl::UslAutoRollTimer& usl)
    {
        std::lock_guard<std::mutex> lock(inbox->mutex);
        if (inbox->copy) inbox->timer.push_back(usl);
    });
    events.subscribe<Ctrl::ReqSetAnimationSpeed>([](const Ctrl::ReqSetAnimationSpeed&)
    {
        Gen::EventManager::instance().publish(CopyNow{});   // The same
    });
    events.subscribe<Ctrl::RspUndoBet>([inbox = inbox_](const Ctrl::RspUndoBet& rsp)
    {
        inbox->onAnswer(rsp.accepted, rsp.description, rsp.error);
    });
    events.publish(CopyNow{});
}

//----------------------------------------------------------------

void
TableWatcher::stop()
{
    if (!inbox_) return;
    std::lock_guard<std::mutex> lock(inbox_->mutex);  // Waits for a copy
    inbox_->copy = nullptr;
}

//----------------------------------------------------------------

void
TableWatcher::copyAgain()
{
    if (inbox_) Gen::EventManager::instance().publish(CopyNow{});
}

//----------------------------------------------------------------

std::optional<ShownTable>
TableWatcher::take()
{
    if (!inbox_) return std::nullopt;
    std::lock_guard<std::mutex> lock(inbox_->mutex);
    return std::exchange(inbox_->newest, std::nullopt);
}

//----------------------------------------------------------------

std::optional<Notice>
TableWatcher::takeNotice()
{
    if (!inbox_) return std::nullopt;
    std::lock_guard<std::mutex> lock(inbox_->mutex);
    return std::exchange(inbox_->notice, std::nullopt);
}

//----------------------------------------------------------------

std::vector<Ctrl::UslAutoRollTimer>
TableWatcher::takeTimer()
{
    if (!inbox_) return {};
    std::lock_guard<std::mutex> lock(inbox_->mutex);
    return std::exchange(inbox_->timer, {});
}

//----------------------------------------------------------------

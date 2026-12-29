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

    void onChange()
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (copy) newest = copy();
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
        Ctrl::UslPlayerBalanceChanged,
        Ctrl::UslPlayerJoinedTable,
        Ctrl::UslPlayerLeftTable,
        Ctrl::UslPlayerRenamed,
        Ctrl::UslUserPlayerSwitched>(inbox_);
    Gen::EventManager::instance().publish(CopyNow{});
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

std::optional<ShownTable>
TableWatcher::take()
{
    if (!inbox_) return std::nullopt;
    std::lock_guard<std::mutex> lock(inbox_->mutex);
    return std::exchange(inbox_->newest, std::nullopt);
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: StatsSource.cpp
//
//----------------------------------------------------------------

#include <gui/core/StatsSource.h>
#include <controller/core/CrapsReaders.h>
#include <controller/core/Globals.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <algorithm>
#include <chrono>

using namespace Gui;

namespace {

/// From a PlayerStatsSnapshot or a TableStatsSnapshot
template<typename Snapshot>
void
fill(ShownStats& shown, const Snapshot& snapshot, const Craps::TableRules* rules,
     bool house, Gen::Money onTable)
{
    Craps::BetStats all = snapshot.alltime.betStats;    // Without the session
    all.merge(snapshot.session.betStats);
    shown.played  = !snapshot.fromFile;
    shown.session = betResults(snapshot.session.betStats, rules, house);
    shown.allTime = betResults(all, rules, house);

    // The money on the table is not lost yet. The house has not got it.
    const auto netOf = [](const Craps::BankStats& bank)
    {
        return static_cast<int>(bank.amtDeposited) - static_cast<int>(bank.amtWithdrawn);
    };
    const int net = netOf(snapshot.bankSession) + static_cast<int>(onTable);
    if (shown.played)
    {
        shown.sessionMoney = storyOf(Ctrl::CrapsReaders::readMoneyTrail(), shown.subject);
        shown.sessionMoney.net   = net;
        shown.sessionMoney.start = snapshot.sessionStartBalance;
        shown.sessionMoney.added = snapshot.bankSession.amtRefilled;
        shown.sessionMoney.now   = snapshot.balance + onTable;
    }
    shown.allTimeMoney = storyOf(snapshot.alltime.sessionHistory.getSessions(),
                                 netOf(snapshot.bankAlltime) + net,
                                 shown.played ? std::optional<int>(net) : std::nullopt);
    if (snapshot.originalStartBalance != 0)
    {
        shown.allTimeMoney.start = snapshot.originalStartBalance;
    }
    shown.allTimeMoney.added = snapshot.bankAlltime.amtRefilled +
                               snapshot.bankSession.amtRefilled;
    shown.allTimeMoney.now   = snapshot.balance + onTable;

    std::optional<SessionStory::Session> now;
    if (shown.played)
    {
        const Gen::Timepoint started = snapshot.alltime.sessionHistory.getCurSessionStartTime();
        now = {.day     = "now",
               .net     = net,
               .bets    = snapshot.session.betStats.totNumBetsAllBets,
               .seconds = std::chrono::duration_cast<std::chrono::seconds>(
                              started.sinceNow()).count(),
               .now     = true};
    }
    shown.sessions = sessionsOf(snapshot.alltime.sessionHistory, now);
}

} // namespace

//----------------------------------------------------------------

void
StatsSource::ask(const std::optional<StatsSubject>& subject)
{
    std::lock_guard<std::mutex> lock(mutex_);
    asked_ = subject;
}

//----------------------------------------------------------------

std::optional<ShownStats>
StatsSource::copy()
{
    std::optional<StatsSubject> asked;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        asked = asked_;
    }
    if (!asked)
    {
        fromFile_.reset();
        return std::nullopt;
    }

    const bool isTable = asked->kind == StatsSubject::Kind::Table;
    const bool atTable = !isTable &&
        std::ranges::contains(Gbl::pTable->getPlayers(), asked->id,
                              [](const Craps::Player* p) { return p->getPlayerId(); });
    if (fromFile_ && fromFile_->subject == *asked && !atTable) return fromFile_;
    fromFile_.reset();

    ShownStats     shown{.subject = *asked};
    Gen::ErrorPass ep;
    bool           fine = false;
    const Craps::TableRules& rules = Gbl::pTable->getTableRules();
    if (isTable)
    {
        const std::string here = Gbl::pTable->getTableId();
        const std::string id   = asked->id.empty() ? here : asked->id;
        Ctrl::TableStatsSnapshot snapshot;
        fine = Ctrl::CrapsReaders::readTableStatsSnapshot(id, snapshot, ep) ==
               Gen::ReturnCode::Success;
        // The rules of another table can be different
        if (fine)
        {
            fill(shown, snapshot, id == here ? &rules : nullptr, true, 0);
            const Craps::RollStats& session = snapshot.session.rollStats;
            Craps::RollStats        all     = snapshot.alltime.rollStats;
            all.merge(session);
            const Craps::RollStats* now = shown.played ? &session : nullptr;
            shown.allTimeDice = diceOf(all, now);
            shown.allTimeRepeats = repeatsOf(all, now);
            if (now)
            {
                shown.sessionDice    = diceOf(session, now);
                shown.sessionRepeats = repeatsOf(session, now);
            }
        }
    }
    else
    {
        Ctrl::PlayerStatsSnapshot snapshot;
        fine = Ctrl::CrapsReaders::readPlayerStatsSnapshot(asked->id, snapshot, ep) ==
               Gen::ReturnCode::Success;
        Gen::Money onTable = 0;
        for (const Craps::Player* player : Gbl::pTable->getPlayers())
        {
            if (player->getPlayerId() == asked->id) onTable = player->getAmountOnTable();
        }
        if (fine)
        {
            fill(shown, snapshot, &rules, false, onTable);
            Craps::PlayerStats all = snapshot.alltime;
            all.merge(snapshot.session);
            const Craps::PlayerStats* now = shown.played ? &snapshot.session : nullptr;
            shown.allTimeRepeats = repeatsOf(all, now);
            if (now) shown.sessionRepeats = repeatsOf(*now, now);
        }
    }
    if (!fine) shown.error = ep.description();
    else if (!shown.played) fromFile_ = shown;
    return shown;
}

//----------------------------------------------------------------

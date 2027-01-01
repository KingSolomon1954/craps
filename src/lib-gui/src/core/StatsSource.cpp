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

using namespace Gui;

namespace {

/// From a PlayerStatsSnapshot or a TableStatsSnapshot
template<typename Snapshot>
void
fill(ShownStats& shown, const Snapshot& snapshot, const Craps::TableRules* rules,
     bool house)
{
    Craps::BetStats all = snapshot.alltime.betStats;    // Without the session
    all.merge(snapshot.session.betStats);
    shown.played  = !snapshot.fromFile;
    shown.session = betResults(snapshot.session.betStats, rules, house);
    shown.allTime = betResults(all, rules, house);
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
        if (fine) fill(shown, snapshot, id == here ? &rules : nullptr, true);
    }
    else
    {
        Ctrl::PlayerStatsSnapshot snapshot;
        fine = Ctrl::CrapsReaders::readPlayerStatsSnapshot(asked->id, snapshot, ep) ==
               Gen::ReturnCode::Success;
        if (fine) fill(shown, snapshot, &rules, false);
    }
    if (!fine) shown.error = ep.description();
    else if (!shown.played) fromFile_ = shown;
    return shown;
}

//----------------------------------------------------------------

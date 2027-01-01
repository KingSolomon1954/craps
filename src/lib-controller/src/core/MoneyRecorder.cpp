//----------------------------------------------------------------
//
// File: MoneyRecorder.cpp
//
//----------------------------------------------------------------

#include <controller/core/MoneyRecorder.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <algorithm>
#include <cstddef>

using namespace Ctrl;

//----------------------------------------------------------------

MoneyRecorder&
MoneyRecorder::instance()
{
    static MoneyRecorder recorder;
    return recorder;
}

//----------------------------------------------------------------

void
MoneyRecorder::clear()
{
    trail_    = {};
    tableId_  = {};
    sessions_.clear();
}

//----------------------------------------------------------------

void
MoneyRecorder::record(const Craps::CrapsTable& table, unsigned pointBefore)
{
    if (tableId_ != table.getTableId()) clear();
    tableId_ = table.getTableId();

    const std::size_t before = trail_.rolls.size();
    const unsigned    total  = table.getCurrentRoll().value();
    trail_.rolls.push_back({.number   = table.getNumRolls(),
                            .total    = total,
                            .point    = pointBefore,
                            .sevenOut = pointBefore != 0 && total == 7});
    trail_.house.push_back(table.getBank().getSessionNet());
    for (const Craps::Player* player : table.getPlayers())
    {
        const Craps::PlayerId& id      = player->getPlayerId();
        const Gen::Timepoint   started =
            player->getAlltimeStats().sessionHistory.getCurSessionStartTime();
        MoneyTrail::Line& line = trail_.players[id];
        const auto it = sessions_.find(id);
        if (it == sessions_.end() || it->second != started) line.clear();
        sessions_.insert_or_assign(id, started);
        line.resize(before);                 // Nothing for the rolls without the player
        line.push_back(player->getSessionNet() +
                       static_cast<int>(player->getAmountOnTable()));
    }
    for (auto& [id, line] : trail_.players) line.resize(before + 1);
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: StatsOperations.cpp
//
//----------------------------------------------------------------

#include <cui/operations/StatsOperations.h>
#include <cui/managers/SurfaceManager.h>
#include <cui/screens/ScreenStats.h>
#include <cui/core/CuiUtils.h>
#include <controller/core/CrapsReaders.h>
#include <controller/core/PlayerManager.h>
#include <gen/Logger.h>

using namespace Cui;

//----------------------------------------------------------------

namespace {

// Everyone who is known, in the order of the player list.
// Returns the index of the user.
std::size_t
playerSubjects(std::vector<StatsSubject>& subjects,
               std::vector<DialogPicker::Item>& items)
{
    std::size_t start = 0;
    for (const auto& p : Ctrl::CrapsReaders::readPlayerRoster())
    {
        StatsSubject s;
        s.id      = p.playerId;
        s.name    = p.name;
        s.atTable = p.atTable;
        s.isBuddy = (p.kind == Ctrl::PlayerKind::Buddy);
        s.isUser  = p.isUser;

        std::string note;
        if (s.isUser)  note = "you";
        if (s.isBuddy) note = "buddy";
        if (s.atTable) note += note.empty() ? "at table" : ", at table";
        if (!note.empty()) note = "(" + note + ")";

        DialogPicker::Item item;
        item.playerId    = p.playerId;
        item.text        = p.name;
        item.note        = note;
        item.description = p.description;
        item.tag         = subjects.size();

        if (s.isUser) start = subjects.size();
        subjects.push_back(std::move(s));
        items.push_back(std::move(item));
    }
    return start;
}

//----------------------------------------------------------------
// Every known table. Returns the index of the table in play.

std::size_t
tableSubjects(std::vector<StatsSubject>& subjects,
              std::vector<DialogPicker::Item>& items)
{
    Craps::TableId currentId;
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(currentId, ep);

    std::size_t start = 0;
    for (const auto& t : Ctrl::CrapsReaders::readTableList())
    {
        const bool isCurrent = (t.tableId == currentId);

        StatsSubject s;
        s.id      = t.tableId;
        s.name    = t.tableName;
        s.atTable = isCurrent;

        DialogPicker::Item item;
        item.text        = t.tableName;
        item.note        = isCurrent ? "(current)" : "";
        item.description = t.shortDescription;
        item.tag         = subjects.size();

        if (isCurrent) start = subjects.size();
        subjects.push_back(std::move(s));
        items.push_back(std::move(item));
    }
    return start;
}

} // namespace

//----------------------------------------------------------------

void
ShowStatsOperation::start()
{
    std::vector<DialogPicker::Item> items;
    std::size_t initial = 0;

    if (kind_ == StatsKind::Player)
        initial = playerSubjects(subjects_, items);
    else
        initial = tableSubjects(subjects_, items);

    if (items.empty())
    {
        showNotice("Nothing to show",
                   kind_ == StatsKind::Player ? "There is no player."
                                              : "There is no table.");
        finish();
        return;
    }

    pickFrom(kind_ == StatsKind::Player ? "Player Statistics"
                                        : "Table Statistics",
             std::move(items), DialogPicker::Mode::Pick, initial);
}

//----------------------------------------------------------------

void
ShowStatsOperation::onPick(bool accepted, const Craps::PlayerId&,
                           Craps::BetId, std::size_t tag)
{
    if (!accepted || tag >= subjects_.size())
    {
        finish();        // Cancelled; the Statistics menu is still there
        return;
    }

    ScreenStats::instance().open(kind_, std::move(subjects_), tag);
    finish();
    SurfaceManager::instance().pushSurface(&ScreenStats::instance());
}

//----------------------------------------------------------------

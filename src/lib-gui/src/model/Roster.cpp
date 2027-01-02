//----------------------------------------------------------------
//
// File: Roster.cpp
//
//----------------------------------------------------------------

#include <gui/model/Roster.h>
#include <gen/StringUtils.h>

using namespace Gui;

//----------------------------------------------------------------

void
Gui::copyRoster(ShownTable& table,
                const std::vector<Ctrl::PlayerManager::PlayerInfo>& players)
{
    table.others.clear();
    table.buddies.clear();
    table.seated.clear();
    table.takenNames.clear();
    for (const auto& player : players)
    {
        if (player.isUser) continue;
        table.takenNames.push_back(player.name);
        const bool buddy = player.kind == Ctrl::PlayerKind::Buddy;
        if (player.atTable && !buddy) continue;
        (!buddy ? table.others : player.atTable ? table.seated : table.buddies).push_back(
            {player.playerId, player.name, player.description, player.playing});
    }
}

//----------------------------------------------------------------

std::string
Gui::whyNotName(const ShownTable& table, const std::string& name)
{
    std::string why;
    if (!Ctrl::PlayerManager::checkName(name, why)) return why;
    for (const std::string& taken : table.takenNames)
    {
        if (Gen::StringUtils::insensitiveEquals(taken, name))
        {
            return "A player named " + taken + " already exists.";
        }
    }
    return "";
}

//----------------------------------------------------------------

std::string
Gui::whyNotNewName(const ShownTable& table, const std::string& name)
{
    const auto& user = table.seats[ShownTable::userSeat];
    if (user && Gen::StringUtils::insensitiveEquals(user->name, name))
    {
        return "A player named " + user->name + " already exists.";
    }
    return whyNotName(table, name);
}

//----------------------------------------------------------------

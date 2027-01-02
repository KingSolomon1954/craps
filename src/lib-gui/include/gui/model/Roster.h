//----------------------------------------------------------------
//
// File: Roster.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/PlayerManager.h>
#include <gui/model/ShownTable.h>
#include <string>
#include <vector>

namespace Gui {

/// Copies those who can come to the table, the user's other players and the
/// buddies who are not at it, and the buddies who are.
void copyRoster(ShownTable& table,
                const std::vector<Ctrl::PlayerManager::PlayerInfo>& players);

/// Why the user's player cannot have a name, empty when it can. The name is
/// already trimmed.
std::string whyNotName(const ShownTable& table, const std::string& name);

/// The same for a new player, who cannot have the name of the user's either
std::string whyNotNewName(const ShownTable& table, const std::string& name);

} // namespace Gui

//----------------------------------------------------------------

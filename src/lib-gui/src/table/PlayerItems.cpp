//----------------------------------------------------------------
//
// File: PlayerItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/PlayerItems.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <string_view>

using namespace Gui;

namespace {

constexpr std::string_view listKeys = "123456789abcdefghijklmnopqrstuvwxyz";

} // namespace

//----------------------------------------------------------------

void
Gui::addPlayerItems(Menu& menu, const std::vector<ShownCandidate>& players)
{
    for (std::size_t i = 0; i < std::min(players.size(), listKeys.size()); ++i)
    {
        menu.items.push_back({.key = listKeys[i], .words = players[i].name,
                              .detail = players[i].about});
    }
}

//----------------------------------------------------------------

const ShownCandidate*
Gui::playerFor(const std::vector<ShownCandidate>& players, char key)
{
    const std::size_t at = listKeys.find(key);
    return at < players.size() ? &players[at] : nullptr;
}

//----------------------------------------------------------------

std::string
Gui::betsComeDown(const ShownPlayer& player)
{
    return betsOnTable(player.numBets, player.onTable) +
           (player.numBets == 1 ? ", comes down." : ", come down.") +
           " The money goes back to " + (player.isUser ? "you." : player.name + ".");
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: TablePages.cpp
//
//----------------------------------------------------------------

#include <gui/table/TablePages.h>
#include <gui/table/PlayerItems.h>
#include <algorithm>
#include <array>
#include <string_view>

using namespace Gui;
using Ctrl::BuddyFollow;
using What = TableAction::What;

namespace {

constexpr std::string_view tableKeys = "123456789";
constexpr float tablesWide = 840.0f;   ///< With the limits of a table
constexpr char followKey = 'b';
constexpr char yesKey    = 'y';
constexpr char leaveKey  = 'l';

struct Follow { BuddyFollow value; char key; const char* words; const char* detail; };
constexpr std::array<Follow, 3> follows
{{
    { BuddyFollow::Follow, '1', "They Come Along",     "come along" },
    { BuddyFollow::Stay,   '2', "They Leave the Game", "leave the game" },
    { BuddyFollow::Ask,    '3', "Ask Each Time",       "ask each time" }
}};

//----------------------------------------------------------------

unsigned
userBets(const ShownTable& table)
{
    const auto& user = table.seats[ShownTable::userSeat];
    return user ? user->numBets : 0;
}

//----------------------------------------------------------------

bool
asksBuddies(const ShownTable& table)
{
    return !table.seated.empty() && table.buddyFollow == BuddyFollow::Ask;
}

} // namespace

//----------------------------------------------------------------

bool
TablePages::back()
{
    if (page_ == Page::Tables) return false;
    page_ = Page::Tables;
    return true;
}

//----------------------------------------------------------------

Menu
TablePages::menu(const ShownTable& table) const
{
    switch (page_)
    {
        case Page::Tables:    return tablesMenu(table);
        case Page::Follow:    return followMenu(table);
        case Page::AskSwitch: return askMenu(table);
    }
    return {};
}

//----------------------------------------------------------------

Menu
TablePages::tablesMenu(const ShownTable& table) const
{
    Menu menu;
    menu.title = "Switch Table";
    menu.width = tablesWide;
    for (std::size_t i = 0; i < std::min(table.tables.size(), tableKeys.size()); ++i)
    {
        const ShownPlace& place = table.tables[i];
        menu.items.push_back({.key = tableKeys[i], .words = place.name,
                              .whyNot = place.here ? "You are at this table." : "",
                              .marked = place.here, .detail = place.about});
    }
    const auto now = std::ranges::find(follows, table.buddyFollow, &Follow::value);
    menu.items.push_back({.key = followKey, .words = "What the Buddies Do...",
                          .detail = now == follows.end() ? "" : now->detail});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
TablePages::followMenu(const ShownTable& table) const
{
    Menu menu;
    menu.title = "When You Switch Tables, the Buddies";
    menu.width = tablesWide;
    for (const Follow& follow : follows)
    {
        menu.items.push_back({follow.key, follow.words, "", follow.value == table.buddyFollow});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
TablePages::askMenu(const ShownTable& table) const
{
    Menu menu;
    menu.title = "Switch to " + name_ + "?";
    menu.width = tablesWide;
    if (userBets(table) > 0)
    {
        menu.items.push_back({0, betsComeDown(*table.seats[ShownTable::userSeat])});
    }
    if (asksBuddies(table))
    {
        menu.items.push_back({yesKey,   "Yes, and the buddies come along"});
        menu.items.push_back({leaveKey, "Yes, and the buddies leave the game"});
    }
    else menu.items.push_back({yesKey, "Yes, switch"});
    menu.items.push_back({MenuItem::escape, "No"});
    return menu;
}

//----------------------------------------------------------------

TableAction
TablePages::order(bool buddiesFollow) const
{
    return {.what = What::SwitchTable, .table = {.id = id_, .buddiesFollow = buddiesFollow}};
}

//----------------------------------------------------------------

TableAction
TablePages::choose(const ShownTable& table, char key)
{
    if (page_ == Page::Follow)
    {
        page_ = Page::Tables;
        const auto follow = std::ranges::find(follows, key, &Follow::key);
        if (follow == follows.end()) return {};
        return {.what = What::SetBuddyFollow, .table = {.follow = follow->value}};
    }
    if (page_ == Page::AskSwitch)
    {
        return order(asksBuddies(table) ? key == yesKey
                                        : table.buddyFollow != BuddyFollow::Stay);
    }
    if (key == followKey)
    {
        page_ = Page::Follow;
        return {};
    }
    const std::size_t which = tableKeys.find(key);
    if (which >= table.tables.size()) return {};
    id_   = table.tables[which].id;
    name_ = table.tables[which].name;
    if (userBets(table) > 0 || asksBuddies(table))
    {
        page_ = Page::AskSwitch;
        return {};
    }
    return order(table.buddyFollow != BuddyFollow::Stay);
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: SeatMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/SeatMenu.h>
#include <gui/model/Roster.h>
#include <gui/table/FlagItems.h>
#include <gui/table/Words.h>
#include <controller/core/PlayerManager.h>
#include <gen/StringUtils.h>
#include <algorithm>
#include <string_view>

using namespace Gui;
using What = TableAction::What;

namespace {

constexpr char onlyKey   = 'o';
constexpr char allKey    = 'a';
constexpr char flagsKey  = 'g';    ///< As in the console and the menu of a bet
constexpr char switchKey = 's';
constexpr char nameKey   = 'n';
constexpr char leaveKey  = 'l';
constexpr char yesKey    = 'y';

constexpr float wide = 620.0f;     ///< With a sentence, or what a player is like

/// For the players in a list
constexpr std::string_view listKeys = "123456789abcdefghijklmnopqrstuvwxyz";

//----------------------------------------------------------------

Menu
listMenu(const std::string& title, const std::vector<ShownCandidate>& players,
         const std::string& leaving)
{
    Menu menu{.title = title, .items = {}, .width = wide};
    for (std::size_t i = 0; i < std::min(players.size(), listKeys.size()); ++i)
    {
        menu.items.push_back({.key = listKeys[i], .words = players[i].name,
                              .detail = players[i].about});
    }
    menu.items.push_back({MenuItem::escape, leaving});
    return menu;
}

//----------------------------------------------------------------

const ShownCandidate*
listed(const std::vector<ShownCandidate>& players, char key)
{
    const std::size_t at = listKeys.find(key);
    return at < players.size() ? &players[at] : nullptr;
}

} // namespace

//----------------------------------------------------------------

void
SeatMenu::open(const std::string& playerId, sf::Vector2f corner)
{
    place_ = Place{.playerId = playerId, .corner = corner};
}

//----------------------------------------------------------------

void
SeatMenu::openEmpty(sf::Vector2f corner)
{
    place_ = Place{.playerId = {}, .corner = corner, .page = Page::Buddies};
}

//----------------------------------------------------------------

void
SeatMenu::tableChanged(const ShownTable& now)
{
    if (place_ && place_->page != Page::Buddies && !seatOf(now, place_->playerId)) close();
}

//----------------------------------------------------------------

Menu
SeatMenu::playerMenu(const ShownTable& table, std::size_t seat) const
{
    const ShownPlayer& player = *table.seats[seat];
    Menu menu;
    menu.title = player.name;
    menu.items =
    {
        { onlyKey, player.isUser ? "Show My Bets Only" : "Show " + player.name + "’s Bets Only",
          "", table.focus == seat },
        { allKey,  "Show All Bets", "", !table.focus }
    };
    if (player.isUser)
    {
        menu.items.push_back({flagsKey,  "Betting Flags..."});
        menu.items.push_back({switchKey, "Switch to Player...",
                              table.others.empty() ? "You have only one player." : ""});
        menu.items.push_back({nameKey,   "Rename Player..."});
    }
    else menu.items.push_back({leaveKey, player.name + " Leaves Table"});
    menu.items.push_back({MenuItem::escape, "Close"});
    return menu;
}

//----------------------------------------------------------------
//
// The line without a key says what happens to the bets.
//
Menu
SeatMenu::askMenu(const ShownTable& table, const ShownPlayer& player) const
{
    const bool leaves = place_->page == Page::AskLeave;
    std::string to;
    for (const ShownCandidate& other : table.others)
    {
        if (other.id == place_->switchTo) to = other.name;
    }
    Menu menu;
    menu.width = wide;
    menu.title = leaves ? player.name + " Leaves Table?" : "Switch to " + to + "?";
    menu.items =
    {
        { 0, betsOnTable(player.numBets, player.onTable) +
             (player.numBets == 1 ? ", comes down." : ", come down.") +
             " The money goes back to " + (player.isUser ? "you." : player.name + ".") },
        { yesKey, leaves ? "Yes, " + player.name + " leaves" : "Yes, switch to " + to },
        { MenuItem::escape, "No" }
    };
    return menu;
}

//----------------------------------------------------------------

Menu
SeatMenu::menu(const ShownTable& table) const
{
    if (!place_) return {};
    if (place_->page == Page::Buddies)
    {
        Menu menu = listMenu("Buddy Joins Table", table.buddies, "Close");
        if (table.buddies.empty())
        {
            menu.items.insert(menu.items.begin(),
                              MenuItem{0, "All of the buddies are at the table."});
        }
        return menu;
    }
    const auto seat = seatOf(table, place_->playerId);
    if (!seat) return {};
    switch (place_->page)
    {
        case Page::Flags:
        {
            Menu menu;
            menu.title = "Betting Flags, All Bets";
            addFlagItems(menu, whyNoFlagsForAll(table), {});
            menu.items.push_back({MenuItem::escape, "Back"});
            return menu;
        }
        case Page::Players:   return listMenu("Switch to Player", table.others, "Back");
        case Page::AskSwitch:
        case Page::AskLeave:  return askMenu(table, *table.seats[*seat]);
        case Page::Player:    return playerMenu(table, *seat);
        case Page::Name:
        case Page::Buddies:   break;
    }
    return {};
}

//----------------------------------------------------------------

void
SeatMenu::type(char32_t character)
{
    if (isTyping()) window_.type(character);
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::press(const ShownTable& table, sf::Vector2f point)
{
    if (!place_) return {};
    if (isTyping()) return chooseName(table, window_.press(place_->corner, point));
    const Menu now = menu(table);
    if (!now.area(place_->corner).contains(point))
    {
        close();
        return {};
    }
    const auto item = now.itemAt(place_->corner, point);
    return item ? choose(table, now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::key(const ShownTable& table, char key)
{
    if (!place_) return {};
    if (isTyping()) return chooseName(table, window_.key(key));
    const Menu now  = menu(table);
    const auto item = now.itemFor(key);
    return item ? choose(table, now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::order(What what, const std::string& id, const std::string& name)
{
    close();
    Choice choice;
    choice.action.what   = what;
    choice.action.player = {id, name};
    return choice;
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::choose(const ShownTable& table, const MenuItem& item)
{
    if (!item.whyNot.empty()) return {.whyNot = item.whyNot};

    if (item.key == MenuItem::escape)
    {
        const bool first = place_->page == Page::Player || place_->page == Page::Buddies;
        if (first) close();
        else       place_->page = Page::Player;
        return {};
    }
    switch (place_->page)
    {
        case Page::Player:
            return choosePlayer(table, item.key);
        case Page::Flags:
        {
            const auto change = flagFor(item.key);
            if (!change) return {};
            close();
            return {.action = {.what = What::SetFlags, .flags = {true, *change}}};
        }
        case Page::Players:
        {
            const ShownCandidate* other = listed(table.others, item.key);
            const auto&           user  = table.seats[ShownTable::userSeat];
            if (!other) return {};
            if (!user || user->numBets == 0) return order(What::SwitchPlayer, other->id);
            place_->switchTo = other->id;
            place_->page     = Page::AskSwitch;
            return {};
        }
        case Page::Buddies:
        {
            const ShownCandidate* buddy = listed(table.buddies, item.key);
            return buddy ? order(What::BuddyJoins, buddy->id) : Choice{};
        }
        case Page::AskSwitch:
            return order(What::SwitchPlayer, std::string(place_->switchTo));
        case Page::AskLeave:
            return order(What::BuddyLeaves, std::string(place_->playerId));
        case Page::Name:
            break;
    }
    return {};
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::choosePlayer(const ShownTable& table, char key)
{
    const std::string  id     = place_->playerId;
    const ShownPlayer& player = *table.seats[*seatOf(table, id)];
    switch (key)
    {
        case onlyKey:
            close();
            return {.show = Show::OnlyThis, .playerId = id};
        case allKey:
            close();
            return {.show = Show::All};
        case flagsKey:
            place_->page = Page::Flags;
            return {};
        case switchKey:
            place_->page = Page::Players;
            return {};
        case nameKey:
            place_->page = Page::Name;
            window_.open({.title = "Rename Player", .lines = {"Name:"},
                          .text = player.name,
                          .longest = Ctrl::PlayerManager::MaxNameLength});
            return {};
        case leaveKey:
            if (player.numBets == 0) return order(What::BuddyLeaves, id);
            place_->page = Page::AskLeave;
            return {};
        default:
            return {};
    }
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::chooseName(const ShownTable& table, EntryWindow::Answer answer)
{
    if (answer == EntryWindow::Answer::Cancelled) place_->page = Page::Player;
    if (answer != EntryWindow::Answer::Done)      return {};

    const std::string name = Gen::StringUtils::trimmed(window_.text());
    const std::string why  = whyNotName(table, name);
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    const auto seat = seatOf(table, place_->playerId);
    if (seat && table.seats[*seat]->name == name)  // As it was
    {
        close();
        return {};
    }
    return order(What::RenamePlayer, std::string(place_->playerId), name);
}

//----------------------------------------------------------------

void
SeatMenu::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
               std::optional<sf::Vector2f> mouse) const
{
    if (!place_) return;
    if (isTyping()) window_.draw(canvas, style, place_->corner, mouse);
    else            menu(table).draw(canvas, style, place_->corner, mouse);
}

//----------------------------------------------------------------

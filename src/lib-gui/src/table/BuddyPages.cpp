//----------------------------------------------------------------
//
// File: BuddyPages.cpp
//
//----------------------------------------------------------------

#include <gui/table/BuddyPages.h>
#include <gui/table/PlayerItems.h>
#include <algorithm>
#include <vector>

using namespace Gui;
using What = TableAction::What;

namespace {

constexpr char joinKey  = 'j';    ///< As in the console
constexpr char leaveKey = 'l';
constexpr char betKey   = 'b';
constexpr char watchKey = 'w';
constexpr char yesKey   = 'y';

//----------------------------------------------------------------

std::vector<ShownCandidate>
everyBuddy(const ShownTable& table)
{
    std::vector<ShownCandidate> all = table.seated;
    all.insert(all.end(), table.buddies.begin(), table.buddies.end());
    return all;
}

//----------------------------------------------------------------

const ShownCandidate*
find(const std::vector<ShownCandidate>& buddies, const std::string& id)
{
    const auto it = std::ranges::find(buddies, id, &ShownCandidate::id);
    return it == buddies.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

Menu
buddyMenu(const ShownTable& table, const ShownCandidate& buddy, bool isSeated)
{
    const bool full = std::ranges::all_of(table.seats, [](const auto& seat)
    {
        return seat.has_value();
    });
    const std::string notHere = isSeated ? "" : buddy.name + " is not at the table.";
    Menu menu;
    menu.title = buddy.name;
    menu.width = playerMenuWide;
    if (!buddy.about.empty()) menu.items.push_back({0, buddy.about});
    menu.items.push_back({joinKey,  "Joins the Table",
                          isSeated ? buddy.name + " is at the table." :
                          full     ? "The table is full." : ""});
    menu.items.push_back({leaveKey, "Leaves the Table", notHere});
    menu.items.push_back({betKey,   "Makes Bets",   notHere, isSeated && buddy.playing});
    menu.items.push_back({watchKey, "Only Watches", notHere, isSeated && !buddy.playing});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

} // namespace

//----------------------------------------------------------------

bool
BuddyPages::back()
{
    if (page_ == Page::List) return false;
    page_ = page_ == Page::AskLeave ? Page::Buddy : Page::List;
    return true;
}

//----------------------------------------------------------------

Menu
BuddyPages::listMenu(const ShownTable& table) const
{
    std::vector<ShownCandidate> all = everyBuddy(table);
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        if (i >= table.seated.size()) all[i].about = "not at the table";
        else all[i].about = all[i].playing ? "at the table, bets" : "at the table, only watches";
    }
    Menu menu;
    menu.title = "Buddies";
    menu.width = playerMenuWide;
    if (all.empty()) menu.items.push_back({0, "There are no buddies."});
    addPlayerItems(menu, all);
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
BuddyPages::menu(const ShownTable& table) const
{
    if (page_ == Page::List) return listMenu(table);

    const ShownCandidate* seated = find(table.seated, id_);
    const ShownCandidate* buddy  = seated ? seated : find(table.buddies, id_);
    if (!buddy) return listMenu(table);

    const auto seat = seatOf(table, id_);
    if (page_ == Page::Buddy || !seat) return buddyMenu(table, *buddy, seated != nullptr);

    Menu menu;
    menu.title = buddy->name + " Leaves Table?";
    menu.width = playerMenuWide;
    menu.items =
    {
        { 0, betsComeDown(*table.seats[*seat]) },
        { yesKey, "Yes, " + buddy->name + " leaves" },
        { MenuItem::escape, "No" }
    };
    return menu;
}

//----------------------------------------------------------------

TableAction
BuddyPages::choose(const ShownTable& table, char key)
{
    if (page_ == Page::List)
    {
        const std::vector<ShownCandidate> all = everyBuddy(table);
        if (const ShownCandidate* buddy = playerFor(all, key))
        {
            id_   = buddy->id;
            page_ = Page::Buddy;
        }
        return {};
    }
    const auto order = [this](What what) -> TableAction
    {
        return {.what = what, .player = {.id = id_}};
    };
    const auto seat = seatOf(table, id_);
    switch (key)
    {
        case joinKey:  return order(What::BuddyJoins);
        case betKey:   return order(What::BuddyPlays);
        case watchKey: return order(What::BuddyWatches);
        case leaveKey:
            if (!seat || table.seats[*seat]->numBets == 0) return order(What::BuddyLeaves);
            page_ = Page::AskLeave;
            return {};
        case yesKey:
            page_ = Page::Buddy;
            return order(What::BuddyLeaves);
        default:
            return {};
    }
}

//----------------------------------------------------------------

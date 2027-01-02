//----------------------------------------------------------------
//
// File: BuddyPages.cpp
//
//----------------------------------------------------------------

#include <gui/table/BuddyPages.h>
#include <gui/table/PlayerItems.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <format>
#include <optional>
#include <system_error>
#include <vector>

using namespace Gui;
using What = TableAction::What;

namespace {

constexpr char joinKey  = 'j';    ///< As in the console
constexpr char leaveKey = 'l';
constexpr char betKey   = 'b';
constexpr char watchKey = 'w';
constexpr char yesKey   = 'y';
constexpr char rollsKey = 'r';

// Buddy Rolls
constexpr char selfKey  = 'b';
constexpr char delayKey = 'd';
constexpr char moreKey  = 'm';
constexpr char stopKey  = 's';
constexpr char idleKey  = 'i';

/// A number of the settings that is typed
struct Number
{
    char        key;
    const char* words;
    const char* unit;
    const char* about;
    double Ctrl::BuddyRollSettings::* value;
    double      least;
    double      most;
};

using Settings = Ctrl::BuddyRollSettings;
constexpr std::array<Number, 3> numbers
{{
    { delayKey, "Wait Before a Roll", "seconds", "From when the dice land.",
      &Settings::rollDelay, Settings::MinDelay, Settings::MaxDelay },
    { moreKey,  "And Up To This Much More", "seconds", "Each time another part of it, by chance.",
      &Settings::rollJitter, Settings::MinJitter, Settings::MaxJitter },
    { idleKey,  "You Are Away After", "minutes", "Without a key or the mouse.",
      &Settings::idleMinutes, Settings::MinIdle, Settings::MaxIdle }
}};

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

std::string
range(const Number& number)
{
    return std::format("{:g} to {:g} {}", number.least, number.most, number.unit);
}

//----------------------------------------------------------------

/// Nothing when it is not a number, or has something after it
std::optional<double>
numberIn(const std::string& text)
{
    double value = 0.0;
    const char* end = text.data() + text.size();
    const auto [at, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc{} || at != end) return std::nullopt;
    return value;
}

//----------------------------------------------------------------

Menu
rollsMenu(const ShownTable& table)
{
    const Settings& now = table.buddyRolls;
    Menu menu;
    menu.title = "Buddy Rolls";
    menu.width = playerMenuWide;
    menu.items.push_back({selfKey, "Buddies Roll by Themselves", "", now.automation});
    for (const Number& number : numbers)
    {
        if (number.key == idleKey)
        {
            menu.items.push_back({stopKey, "Stop When You Are Away", "", now.idleStop});
        }
        menu.items.push_back({.key = number.key, .words = std::string(number.words) + "...",
                              .detail = std::format("{:g} {}", now.*number.value, number.unit)});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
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
    page_ = page_ == Page::AskLeave  ? Page::Buddy :
            page_ == Page::AskNumber ? Page::Rolls : Page::List;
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
    menu.items.push_back({.key = rollsKey, .words = "Buddy Rolls...",
                          .detail = table.buddyRolls.automation ? "by themselves"
                                                                : "you roll for them"});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
BuddyPages::menu(const ShownTable& table) const
{
    if (page_ == Page::List) return listMenu(table);
    if (page_ == Page::Rolls || page_ == Page::AskNumber) return rollsMenu(table);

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
        if (key == rollsKey)
        {
            page_ = Page::Rolls;
            return {};
        }
        const std::vector<ShownCandidate> all = everyBuddy(table);
        if (const ShownCandidate* buddy = playerFor(all, key))
        {
            id_   = buddy->id;
            page_ = Page::Buddy;
        }
        return {};
    }
    if (page_ == Page::Rolls) return chooseRolls(table, key);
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

TableAction
BuddyPages::chooseRolls(const ShownTable& table, char key)
{
    TableAction action{.what = What::SetBuddyRolls, .buddyRolls = table.buddyRolls};
    if (key == selfKey)
    {
        action.buddyRolls.automation = !action.buddyRolls.automation;
        return action;
    }
    if (key == stopKey)
    {
        action.buddyRolls.idleStop = !action.buddyRolls.idleStop;
        return action;
    }
    const auto number = std::ranges::find(numbers, key, &Number::key);
    if (number == numbers.end()) return {};
    number_ = key;
    page_   = Page::AskNumber;
    window_.open({.title = number->words,
                  .lines = {number->about, "From " + range(*number) + "."},
                  .text  = std::format("{:g}", table.buddyRolls.*number->value), .longest = 6});
    return {};
}

//----------------------------------------------------------------

TableAction
BuddyPages::answer(const ShownTable& table, EntryWindow::Answer answer)
{
    if (answer == EntryWindow::Answer::None) return {};
    const auto number = std::ranges::find(numbers, number_, &Number::key);
    if (answer == EntryWindow::Answer::Cancelled || number == numbers.end())
    {
        page_ = Page::Rolls;
        return {};
    }
    const auto value = numberIn(window_.text());
    if (!value || !(*value >= number->least && *value <= number->most))
    {
        window_.refuse("It has to be " + range(*number) + ".");
        return {};
    }
    page_ = Page::Rolls;
    TableAction action{.what = What::SetBuddyRolls, .buddyRolls = table.buddyRolls};
    action.buddyRolls.*number->value = *value;
    return action;
}

//----------------------------------------------------------------

std::string
Gui::whyNoPause(const ShownTable& table)
{
    if (!table.buddyRolls.automation)
    {
        return "You roll for the buddies. Buddies, Buddy Rolls can change that.";
    }
    return table.seated.empty() ? "There is no buddy at the table." : "";
}

//----------------------------------------------------------------

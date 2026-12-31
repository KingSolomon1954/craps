//----------------------------------------------------------------
//
// File: SeatMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/SeatMenu.h>
#include <gui/table/FlagItems.h>

using namespace Gui;

namespace {

constexpr char onlyKey  = 'o';
constexpr char allKey   = 'a';
constexpr char flagsKey = 'g';     ///< As in the console and the menu of a bet

} // namespace

//----------------------------------------------------------------

void
SeatMenu::open(const std::string& playerId, sf::Vector2f corner)
{
    place_ = Place{playerId, corner};
}

//----------------------------------------------------------------

void
SeatMenu::tableChanged(const ShownTable& now)
{
    if (place_ && !seatOf(now, place_->playerId)) close();
}

//----------------------------------------------------------------

Menu
SeatMenu::menu(const ShownTable& table) const
{
    Menu menu;
    const auto seat = place_ ? seatOf(table, place_->playerId) : std::nullopt;
    if (!seat) return menu;
    const ShownPlayer& player = *table.seats[*seat];

    if (place_->flags)
    {
        menu.title = "Betting Flags, All Bets";
        addFlagItems(menu, whyNoFlagsForAll(table), {});
        menu.items.push_back({MenuItem::escape, "Back"});
        return menu;
    }
    menu.title = player.name;
    menu.items =
    {
        { onlyKey, player.isUser ? "Show My Bets Only" : "Show " + player.name + "’s Bets Only",
          "", table.focus == seat },
        { allKey,  "Show All Bets", "", !table.focus }
    };
    if (player.isUser) menu.items.push_back({flagsKey, "Betting Flags..."});
    menu.items.push_back({MenuItem::escape, "Close"});
    return menu;
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::press(const ShownTable& table, sf::Vector2f point)
{
    if (!place_) return {};
    const Menu now = menu(table);
    if (!now.area(place_->corner).contains(point))
    {
        close();
        return {};
    }
    const auto item = now.itemAt(place_->corner, point);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::key(const ShownTable& table, char key)
{
    if (!place_) return {};
    const Menu now  = menu(table);
    const auto item = now.itemFor(key);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

SeatMenu::Choice
SeatMenu::choose(const MenuItem& item)
{
    if (!item.whyNot.empty()) return {.whyNot = item.whyNot};

    const bool flags = place_->flags;
    if (item.key == (flags ? MenuItem::escape : flagsKey))
    {
        place_->flags = !flags;
        return {};
    }
    const std::string player = place_->playerId;
    close();
    if (item.key == onlyKey) return {.show = Show::OnlyThis, .playerId = player};
    if (item.key == allKey)  return {.show = Show::All};
    const auto change = flags ? flagFor(item.key) : std::nullopt;
    if (!change) return {};
    return {.action = {.what = TableAction::What::SetFlags, .flags = {true, *change}}};
}

//----------------------------------------------------------------

void
SeatMenu::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
               std::optional<sf::Vector2f> mouse) const
{
    if (place_) menu(table).draw(canvas, style, place_->corner, mouse);
}

//----------------------------------------------------------------

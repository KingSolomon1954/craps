//----------------------------------------------------------------
//
// File: TopMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/TopMenu.h>
#include <gui/table/FlagItems.h>
#include <gui/table/FormatItems.h>
#include <gui/table/TableLayout.h>
#include <algorithm>
#include <array>

using namespace Gui;
using What = TableAction::What;

namespace {

struct Title { TopMenu::Name name; const char* words; char key; };
constexpr std::array<Title, 5> titles
{{
    { TopMenu::Name::Game,    "Game",    'g' },
    { TopMenu::Name::Betting, "Betting", 'b' },
    { TopMenu::Name::View,    "View",    'v' },
    { TopMenu::Name::Stats,   "Stats",   's' },
    { TopMenu::Name::Help,    "Help",    'h' }
}};

constexpr float left = 14.0f;
constexpr float each = 126.0f;
constexpr float high = 44.0f;

// Game
constexpr char rollKey      = 'r';
constexpr char formatKey    = 'f';
constexpr char quitKey      = 'q';
constexpr char yesKey       = 'y';
// Betting
constexpr char flagsKey     = 'g';
constexpr char undoKey      = 'u';
// View
constexpr char progressiveKey = 'p';
constexpr char deepKey        = 'd';
constexpr char handsKey       = 'h';
constexpr char onlyKey        = 'o';
constexpr char allKey         = 'a';
constexpr char tipsKey        = 't';
// Stats
constexpr char diceKey        = 'd';
// Help
constexpr char keysKey        = 'k';

} // namespace

//----------------------------------------------------------------

sf::FloatRect
TopMenu::area(Name name)
{
    return {{left + each * static_cast<float>(name), 1.0f}, {each, high}};
}

//----------------------------------------------------------------

std::optional<TopMenu::Name>
TopMenu::nameAt(sf::Vector2f point)
{
    for (const Title& title : titles)
    {
        if (area(title.name).contains(point)) return title.name;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<TopMenu::Name>
TopMenu::nameFor(char key)
{
    const auto it = std::ranges::find(titles, key, &Title::key);
    if (it == titles.end()) return std::nullopt;
    return it->name;
}

//----------------------------------------------------------------

void
TopMenu::open(Name name)
{
    place_ = Place{.name = name,
                   .corner = area(name).position + sf::Vector2f{0.0f, high}};
}

//----------------------------------------------------------------

void
TopMenu::askQuit(std::optional<sf::Vector2f> corner)
{
    const sf::Vector2f middle{TableLayout::screen.x / 2.0f - 200.0f,
                              TableLayout::screen.y / 2.0f - 100.0f};
    place_ = Place{.name = Name::Game, .corner = corner.value_or(middle),
                   .page = Page::AskQuit};
}

//----------------------------------------------------------------

void
TopMenu::hover(sf::Vector2f point)
{
    if (!place_ || isAsking()) return;
    const auto name = nameAt(point);
    if (name && *name != place_->name) open(*name);
}

//----------------------------------------------------------------

void
TopMenu::rolled()
{
    if (!isAsking()) close();
}

//----------------------------------------------------------------

Menu
TopMenu::menu(const ShownTable& table, const Marks& marks) const
{
    Menu menu;
    if (!place_) return menu;
    switch (place_->page)
    {
        case Page::Formats:
            return formatMenu(table.rollFormat);
        case Page::Flags:
            menu.title = "Betting Flags, All Bets";
            addFlagItems(menu, whyNoFlagsForAll(table), {});
            menu.items.push_back({MenuItem::escape, "Back"});
            return menu;
        case Page::AskQuit:
            menu.title = "Quit Royal Craps?";
            menu.items = {{ yesKey, "Yes, quit" }, { MenuItem::escape, "No" }};
            return menu;
        case Page::Main:
            break;
    }

    const bool onlyMine = table.focus == ShownTable::userSeat;
    switch (place_->name)
    {
        case Name::Game:
            menu.title = "Game";
            menu.items =
            {
                { rollKey,   "Roll Dice" },
                { formatKey, "Format Roll History..." },
                { quitKey,   "Quit..." }
            };
            break;
        case Name::Betting:
            menu.title = "Betting";
            menu.items =
            {
                { flagsKey, "Betting Flags..." },
                { undoKey,  "Undo Last", table.canUndo ? "" : "There is nothing to undo." }
            };
            break;
        case Name::View:
            menu.title = "View";
            menu.items =
            {
                { progressiveKey, "Progressive Bets",  "", marks.progressive },
                { deepKey,        "Deep Roll History", "", marks.deepRolls },
                { handsKey,       "Shooter Hands",     "", marks.shooterHands },
                { onlyKey,        "Show My Bets Only", "", onlyMine },
                { allKey,         "Show All Bets",     "", !table.focus },
                { tipsKey,        "Toggle Bet Tips On/Off", "", marks.betTips }
            };
            break;
        case Name::Stats:
            menu.title = "Stats";
            menu.items = {{ diceKey, "Dice Stats", "", marks.diceStats }};
            break;
        case Name::Help:
            menu.title = "Help";
            menu.items = {{ keysKey, "Hot Keys", "", marks.hotKeys }};
            break;
    }
    menu.items.push_back({MenuItem::escape, "Close"});
    return menu;
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::press(const ShownTable& table, sf::Vector2f point)
{
    if (!place_) return {};
    const Menu now = menu(table, {});
    if (!now.area(place_->corner).contains(point))
    {
        const auto name = nameAt(point);
        const bool same = name == place_->name || isAsking();
        close();
        if (name && !same) open(*name);
        return {};
    }
    const auto item = now.itemAt(place_->corner, point);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::key(const ShownTable& table, char key)
{
    if (!place_) return {};
    const Menu now  = menu(table, {});
    const auto item = now.itemFor(key);
    return item ? choose(now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

void
TopMenu::back()
{
    switch (place_->page)
    {
        case Page::Main:
        case Page::AskQuit:
            close();
            return;
        case Page::Formats:
        case Page::Flags:
            place_->page = Page::Main;
            return;
    }
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::choose(const MenuItem& item)
{
    if (!item.whyNot.empty()) return {.whyNot = item.whyNot};
    if (item.key == MenuItem::escape)
    {
        back();
        return {};
    }
    switch (place_->page)
    {
        case Page::Main:
            return chooseMain(item.key);
        case Page::Formats:
        {
            const auto format = formatFor(item.key);
            if (!format) return {};
            close();
            return {.action = {.what = What::SetRollFormat, .rollFormat = *format}};
        }
        case Page::Flags:
        {
            const auto change = flagFor(item.key);
            if (!change) return {};
            close();
            return {.action = {.what = What::SetFlags, .flags = {true, *change}}};
        }
        case Page::AskQuit:
            close();
            return {.action = {.what = What::Quit}};
    }
    return {};
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::chooseMain(char key)
{
    const Name name = place_->name;
    if (name == Name::Game && key == quitKey)
    {
        askQuit(place_->corner);
        return {};
    }
    if (name == Name::Betting && key == flagsKey)
    {
        place_->page = Page::Flags;
        return {};
    }
    if (name == Name::Game && key == formatKey)
    {
        place_->page = Page::Formats;
        return {};
    }
    close();
    switch (name)
    {
        case Name::Game:    return {.action = {.what = What::Roll}};
        case Name::Betting: return {.action = {.what = What::Undo}};
        case Name::Stats:   return {.does = Does::DiceStats};
        case Name::Help:    return {.does = Does::HotKeys};
        case Name::View:    break;
    }
    switch (key)
    {
        case progressiveKey: return {.does = Does::Progressive};
        case deepKey:        return {.does = Does::DeepRolls};
        case handsKey:       return {.does = Does::ShooterHands};
        case onlyKey:        return {.does = Does::OnlyMyBets};
        case allKey:         return {.does = Does::AllBets};
        case tipsKey:        return {.does = Does::BetTips};
        default:             return {};
    }
}

//----------------------------------------------------------------

void
TopMenu::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              const Marks& marks, std::optional<sf::Vector2f> mouse) const
{
    if (place_) menu(table, marks).draw(canvas, style, place_->corner, mouse);
}

//----------------------------------------------------------------
//
// The key, the first letter, is white.
//
void
TopMenu::drawNames(Canvas& canvas, const TableStyle& style,
                   std::optional<sf::Vector2f> mouse) const
{
    const TextLook look{Face::Heading, 21.0f, style.gold, Align::Left};
    for (const Title& title : titles)
    {
        const sf::FloatRect all    = area(title.name);
        const bool          opened = place_ && !isAsking() && place_->name == title.name;
        if (opened || (!place_ && mouse && all.contains(*mouse)))
        {
            canvas.box({all.position + sf::Vector2f{2.0f, 4.0f},
                        all.size - sf::Vector2f{4.0f, 8.0f}}, style.hot, 6.0f);
        }
        const std::string words = title.words;
        const float       wide  = canvas.textWidth(words, look);
        canvas.row({{words.substr(0, 1), style.white}, {words.substr(1), style.gold}},
                   {all.getCenter().x - wide / 2.0f, 31.0f}, look, each);
    }
}

//----------------------------------------------------------------

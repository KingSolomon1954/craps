//----------------------------------------------------------------
//
// File: TopMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/TopMenu.h>
#include <gui/table/AnimationItems.h>
#include <gui/table/FlagItems.h>
#include <gui/table/FormatItems.h>
#include <gui/table/QuickBetItems.h>
#include <gui/table/TableLayout.h>
#include <gui/table/TakeDownItems.h>
#include <gui/table/Words.h>
#include <controller/automation/AutoOdds.h>
#include <algorithm>
#include <array>
#include <utility>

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
constexpr char playersKey   = 'p';
constexpr char buddiesKey   = 'b';
constexpr char tableKey     = 't';
constexpr char formatKey    = 'f';
constexpr char keysKey      = 'k';
constexpr char animationKey = 'a';
constexpr char stayKey      = 'd';
constexpr char handKey      = 'h';
constexpr char pauseKey     = 'u';
constexpr char quitKey      = 'q';
constexpr char yesKey       = 'y';
// Betting
constexpr char quickKey     = 'q';
constexpr char editKey      = 'e';
constexpr char autoKey      = 'a';
constexpr char downKey      = 'x';
constexpr char flagsKey     = 'g';
constexpr char undoKey      = 'u';
// View
constexpr char progressiveKey = 'p';
constexpr char deepKey        = 'd';
constexpr char onlyKey        = 'o';
constexpr char allKey         = 'a';
constexpr char tipsKey        = 't';
// Stats
constexpr char diceKey        = 'd';
constexpr char handsKey       = 'h';
constexpr char tableStatsKey  = 't';
constexpr char playerStatsKey = 'p';
// Help
constexpr char quickStartKey  = 'q';
constexpr char rulesKey       = 'b';
constexpr char guideKey       = 'u';
constexpr char aboutKey       = 'a';
// AutoOdds
constexpr char toggleKey      = 't';
constexpr char presetKey      = '3';
constexpr char clearKey       = 'x';
constexpr char allPointsKey   = 'a';

/// The same as the hot keys that bet there
struct OddsBet { BetName name; char key; };
constexpr std::array<OddsBet, 4> oddsBets
{{
    { BetName::PassLine, 'p' },
    { BetName::Come,     'c' },
    { BetName::DontPass, 'd' },
    { BetName::DontCome, 'k' }
}};

/// For ShownAutoOdds::points. The last is 10.
constexpr std::array<char, 6> pointKeys{'4', '5', '6', '8', '9', '0'};

//----------------------------------------------------------------

std::string
betName(BetName name)
{
    return offerName(ShownOffer{.name = name});
}

//----------------------------------------------------------------

const ShownAutoOdds::Bet*
findBet(const ShownTable& table, BetName name)
{
    const auto& bets = table.autoOdds.bets;
    const auto  it   = std::ranges::find(bets, name, &ShownAutoOdds::Bet::name);
    return it == bets.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

Menu
autoOddsMenu(const ShownTable& table)
{
    Menu menu;
    menu.title = "AutoOdds";
    menu.width = 720.0f;
    menu.items.push_back({toggleKey, "Toggle AutoOdds On/Off", "", table.autoOdds.on});
    for (const OddsBet& odds : oddsBets)
    {
        const ShownAutoOdds::Bet* bet = findBet(table, odds.name);
        menu.items.push_back({.key = odds.key, .words = betName(odds.name) + "...",
                              .detail = bet ? bet->all : ""});
    }
    menu.items.push_back({.key = presetKey, .words = "Set 3-4-5 for All",
                          .detail = "3x on 4 and 10, 4x on 5 and 9, 5x on 6 and 8"});
    menu.items.push_back({clearKey, "Clear All...",
                          table.autoOdds.anySet ? "" : "No AutoOdds are set."});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
pointsMenu(const ShownTable& table, BetName name)
{
    Menu menu;
    menu.title = "AutoOdds for " + betName(name);
    const ShownAutoOdds::Bet* bet = findBet(table, name);
    for (std::size_t i = 0; i < pointKeys.size(); ++i)
    {
        menu.items.push_back({.key = pointKeys[i],
            .words = "Point " + std::to_string(ShownAutoOdds::points[i]) + "...",
            .detail = bet ? bet->each[i] : ""});
    }
    menu.items.push_back({allPointsKey, "All Points..."});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

std::string
whyNoQuickBets(const ShownTable& table)
{
    return table.quickBets.empty()
        ? "You have no QuickBets yet. Right click a bet you have made to save one." : "";
}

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

std::string
TopMenu::openQuickBets(const ShownTable& table)
{
    if (std::string why = whyNoQuickBets(table); !why.empty()) return why;
    open(Name::Betting);
    place_->page   = Page::QuickBets;
    place_->direct = true;
    return "";
}

//----------------------------------------------------------------

void
TopMenu::type(char32_t character)
{
    if (isTyping()) window().type(character);
}

//----------------------------------------------------------------

const MenuPages*
TopMenu::pages() const
{
    if (!place_) return nullptr;
    switch (place_->page)
    {
        case Page::EditQuickBets: return &quickBets_;
        case Page::Players:       return &players_;
        case Page::Buddies:       return &buddies_;
        case Page::Tables:        return &tables_;
        default:                  return nullptr;
    }
}

//----------------------------------------------------------------

MenuPages*
TopMenu::pages()
{
    return const_cast<MenuPages*>(std::as_const(*this).pages());
}

//----------------------------------------------------------------

const EntryWindow&
TopMenu::window() const
{
    return pages() ? pages()->window() : window_;
}

//----------------------------------------------------------------

EntryWindow&
TopMenu::window()
{
    return pages() ? pages()->window() : window_;
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::openPages(Page page)
{
    place_->page = page;
    pages()->open();
    return {};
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
    if (!place_ || isAsking() || isTyping()) return;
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
    if (!place_)  return menu;
    if (pages()) return pages()->menu(table);
    switch (place_->page)
    {
        case Page::Formats:
            return formatMenu(table.rollFormat);
        case Page::Animation:
            return animationMenu(table.animationSpeed);
        case Page::DiceStay:
            return diceStayMenu(marks.diceStay);
        case Page::Hand:
            return handMenu(marks.hand);
        case Page::Flags:
            menu.title = "Betting Flags, All Bets";
            addFlagItems(menu, whyNoFlagsForAll(table), {});
            menu.items.push_back({MenuItem::escape, "Back"});
            return menu;
        case Page::QuickBets:
            menu.title = "Apply a QuickBet";
            menu.width = 720.0f;
            addQuickBetItems(menu, table);
            menu.items.push_back({MenuItem::escape, place_->direct ? "Close" : "Back"});
            return menu;
        case Page::TakeDown:
            menu.title = "Take Down a Bet";
            menu.width = 560.0f;
            addTakeDownItems(menu, table);
            menu.items.push_back({downKey, "Take Down All Bets...", whyNoTakeDownAll(table)});
            menu.items.push_back({MenuItem::escape, "Back"});
            return menu;
        case Page::AutoOdds:
            return autoOddsMenu(table);
        case Page::AutoOddsBet:
        case Page::AutoOddsAmount:
            return pointsMenu(table, place_->bet);
        case Page::AskClear:
            menu.title = "Clear all AutoOdds?";
            menu.items = {{ yesKey, "Yes, clear them" }, { MenuItem::escape, "No" }};
            return menu;
        case Page::AskTakeDownAll:
            menu.title = "Take down all bets?";
            menu.width = 460.0f;
            addTakeDownAllLines(menu, table);
            menu.items.push_back({yesKey, "Yes, take them down", whyNoTakeDownAll(table)});
            menu.items.push_back({MenuItem::escape, "No"});
            return menu;
        case Page::AskQuit:
            menu.title = "Quit Royal Craps?";
            menu.items = {{ yesKey, "Yes, quit" }, { MenuItem::escape, "No" }};
            return menu;
        case Page::Main:
        case Page::EditQuickBets:
        case Page::Players:
        case Page::Buddies:
        case Page::Tables:
            break;
    }

    const bool onlyMine = table.focus == ShownTable::userSeat;
    switch (place_->name)
    {
        case Name::Game:
            menu.title = "Game";
            menu.items =
            {
                { rollKey,    "Roll Dice" },
                { playersKey, "Players..." },
                { buddiesKey, "Buddies..." },
                { pauseKey,   marks.paused ? "Resume Buddy Rolls" : "Pause Buddy Rolls",
                  whyNoPause(table) },
                { tableKey,   "Switch Table..." },
                { formatKey,  "Format Roll History..." },
                { animationKey, "Animation Speed..." },
                { stayKey,    "Dice Window Stays..." },
                { handKey,    "Your Throwing Hand..." },
                { keysKey,    "Hot Keys", "", marks.hotKeys },
                { quitKey,    "Quit..." }
            };
            break;
        case Name::Betting:
            menu.title = "Betting";
            menu.items =
            {
                { quickKey, "Apply QuickBet...", whyNoQuickBets(table) },
                { editKey,  "Edit QuickBets...", whyNoQuickBets(table) },
                { autoKey,  "AutoOdds..." },
                { flagsKey, "Betting Flags..." },
                { downKey,  "Take Down a Bet...",
                  std::ranges::any_of(table.offers, [](const ShownOffer& offer)
                  {
                      return offer.betId != 0;
                  }) ? "" : "You have no bets on the table." },
                { undoKey,  "Undo Last", table.canUndo ? "" : "There is nothing to undo." }
            };
            break;
        case Name::View:
            menu.title = "View";
            menu.items =
            {
                { progressiveKey, "Progressive Bets",  "", marks.progressive },
                { deepKey,        "Deep Roll History", "", marks.deepRolls },
                { onlyKey,        "Show My Bets Only", "", onlyMine },
                { allKey,         "Show All Bets",     "", !table.focus },
                { tipsKey,        "Toggle Bet Tips On/Off", "", marks.betTips }
            };
            break;
        case Name::Stats:
            menu.title = "Stats";
            menu.items =
            {
                { tableStatsKey,  "Table Statistics" },
                { playerStatsKey, "Player Statistics" },
                { diceKey,        "Dice Statistics" },
                { handsKey,       "Shooter Hands" }
            };
            break;
        case Name::Help:
            menu.title = "Help";
            menu.items =
            {
                { quickStartKey, "Quick Start" },
                { rulesKey,      "Basic Rules" },
                { guideKey,      "User Guide" },
                { aboutKey,      "About" }
            };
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
    if (isTyping()) return answer(table, window().press(place_->corner, point));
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
    return item ? choose(table, now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::key(const ShownTable& table, char key)
{
    if (!place_) return {};
    if (isTyping()) return answer(table, window().key(key));
    const Menu now  = menu(table, {});
    const auto item = now.itemFor(key);
    return item ? choose(table, now.items[*item]) : Choice{};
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
        case Page::QuickBets:
            if (place_->direct) close();
            else place_->page = Page::Main;
            return;
        case Page::EditQuickBets:
        case Page::Players:
        case Page::Buddies:
        case Page::Tables:
            if (!pages()->back()) place_->page = Page::Main;
            return;
        case Page::Formats:
        case Page::Animation:
        case Page::DiceStay:
        case Page::Hand:
        case Page::Flags:
        case Page::AutoOdds:
        case Page::TakeDown:
            place_->page = Page::Main;
            return;
        case Page::AskTakeDownAll:
            place_->page = Page::TakeDown;
            return;
        case Page::AutoOddsBet:
        case Page::AskClear:
            place_->page = Page::AutoOdds;
            return;
        case Page::AutoOddsAmount:
            place_->page = Page::AutoOddsBet;
            return;
    }
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::choose(const ShownTable& table, const MenuItem& item)
{
    if (!item.whyNot.empty()) return {.whyNot = item.whyNot};
    if (item.key == MenuItem::escape)
    {
        back();
        return {};
    }
    if (pages())
    {
        Choice choice{.action = pages()->choose(table, item.key)};
        const What what = choice.action.what;
        if (what == What::SwitchPlayer || what == What::SwitchTable) close();
        return choice;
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
        case Page::DiceStay:
        {
            const auto stay = diceStayFor(item.key);
            if (!stay) return {};
            close();
            return {.diceStay = stay};
        }
        case Page::Hand:                  // It stays, for the style and the skin tone
            return {.hand = handChangeFor(item.key)};
        case Page::Animation:
        {
            const auto speed = animationFor(item.key);
            if (!speed) return {};
            close();
            return {.action = {.what = What::SetAnimationSpeed, .animationSpeed = *speed}};
        }
        case Page::Flags:
        {
            const auto change = flagFor(item.key);
            if (!change) return {};
            close();
            return {.action = {.what = What::SetFlags, .flags = {true, *change}}};
        }
        case Page::QuickBets:
            close();
            return {.action = {.what = What::ApplyQuickBet,
                               .quickBet = {.entry = item.words}}};
        case Page::TakeDown:
            if (item.key == downKey)
            {
                place_->page = Page::AskTakeDownAll;
                return {};
            }
            close();
            return {.action = takeDownFor(table, item.key).value_or(TableAction{})};
        case Page::AutoOdds:
            return chooseAutoOdds(table, item.key);
        case Page::AutoOddsBet:
            askAmount(table, item.key);
            return {};
        case Page::AskClear:
            back();
            return {.action = {.what = What::ClearAutoOdds}};
        case Page::AutoOddsAmount:
        case Page::EditQuickBets:
        case Page::Players:
        case Page::Buddies:
        case Page::Tables:
            return {};
        case Page::AskTakeDownAll:
            close();
            return {.action = {.what = What::TakeDownAll}};
        case Page::AskQuit:
            close();
            return {.action = {.what = What::Quit}};
    }
    return {};
}

//----------------------------------------------------------------
//
// The page stays, to show what became of it.
//
TopMenu::Choice
TopMenu::chooseAutoOdds(const ShownTable& table, char key)
{
    switch (key)
    {
        case toggleKey:
            return {.action = {.what = What::SwitchAutoOdds,
                               .autoOdds = {.on = !table.autoOdds.on}}};
        case presetKey:
            return {.action = {.what = What::PresetAutoOdds}};
        case clearKey:
            place_->page = Page::AskClear;
            return {};
        default:
            break;
    }
    const auto it = std::ranges::find(oddsBets, key, &OddsBet::key);
    if (it == oddsBets.end()) return {};
    place_->bet  = it->name;
    place_->page = Page::AutoOddsBet;
    return {};
}

//----------------------------------------------------------------

void
TopMenu::askAmount(const ShownTable& table, char key)
{
    std::string now;
    place_->point = 0;
    const auto it = std::ranges::find(pointKeys, key);
    if (it != pointKeys.end())
    {
        const auto which = static_cast<std::size_t>(it - pointKeys.begin());
        const ShownAutoOdds::Bet* bet = findBet(table, place_->bet);
        place_->point = ShownAutoOdds::points[which];
        if (bet && bet->each[which] != "none") now = bet->each[which];
    }
    place_->page = Page::AutoOddsAmount;
    window_.open({.title = "AutoOdds for " + betName(place_->bet) +
                      (place_->point ? " " + std::to_string(place_->point) : ", All Points"),
                  .lines = {"3x is three times the bet. 50 is $50.",
                            "max is the most allowed. 0 is none."},
                  .text  = now, .longest = 10});
}

//----------------------------------------------------------------

TopMenu::Choice
TopMenu::answer(const ShownTable& table, EntryWindow::Answer answer)
{
    if (pages()) return {.action = pages()->answer(table, answer)};
    if (answer == EntryWindow::Answer::None) return {};
    if (answer == EntryWindow::Answer::Cancelled)
    {
        back();
        return {};
    }
    Ctrl::AutoOdds::Setting setting;
    const std::string why = Ctrl::AutoOdds::parseSetting(window_.text(), setting);
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    back();
    Choice choice{.action = {.what = What::SetAutoOdds}};
    choice.action.bet.name = place_->bet;
    choice.action.autoOdds = {.point = place_->point, .multiple = setting.multiple,
                              .amount = setting.amount, .most = setting.maxOdds};
    return choice;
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
    if (name == Name::Betting && (key == quickKey || key == autoKey))
    {
        place_->page = key == quickKey ? Page::QuickBets : Page::AutoOdds;
        return {};
    }
    if (name == Name::Betting && key == editKey)  return openPages(Page::EditQuickBets);
    if (name == Name::Game && key == playersKey)  return openPages(Page::Players);
    if (name == Name::Game && key == buddiesKey)  return openPages(Page::Buddies);
    if (name == Name::Game && key == tableKey)    return openPages(Page::Tables);
    if (name == Name::Betting && (key == flagsKey || key == downKey))
    {
        place_->page = key == flagsKey ? Page::Flags : Page::TakeDown;
        return {};
    }
    if (name == Name::Game && (key == formatKey || key == animationKey || key == stayKey ||
                               key == handKey))
    {
        place_->page = key == formatKey    ? Page::Formats :
                       key == animationKey ? Page::Animation :
                       key == handKey      ? Page::Hand : Page::DiceStay;
        return {};
    }
    close();
    switch (name)
    {
        case Name::Game:
            if (key == keysKey)  return {.does = Does::HotKeys};
            if (key == pauseKey) return {.does = Does::PauseBuddies};
            return {.action = {.what = What::Roll}};
        case Name::Betting: return {.action = {.what = What::Undo}};
        case Name::Stats:
            return {.does = key == tableStatsKey  ? Does::TableStatistics  :
                            key == playerStatsKey ? Does::PlayerStatistics :
                            key == handsKey       ? Does::ShooterHands : Does::DiceStats};
        case Name::Help:
            return {.does = key == quickStartKey ? Does::QuickStart :
                            key == rulesKey      ? Does::BasicRules :
                            key == guideKey      ? Does::UserGuide : Does::About};
        case Name::View:    break;
    }
    switch (key)
    {
        case progressiveKey: return {.does = Does::Progressive};
        case deepKey:        return {.does = Does::DeepRolls};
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
    if (!place_) return;
    if (isTyping()) window().draw(canvas, style, place_->corner, mouse);
    else menu(table, marks).draw(canvas, style, place_->corner, mouse);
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

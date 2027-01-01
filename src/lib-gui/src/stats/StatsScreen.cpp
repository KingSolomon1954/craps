//----------------------------------------------------------------
//
// File: StatsScreen.cpp
//
//----------------------------------------------------------------

#include <gui/stats/StatsScreen.h>
#include <gui/stats/BetsPage.h>
#include <gui/stats/MoneyPage.h>
#include <gui/stats/NumbersPage.h>
#include <gui/stats/StatsParts.h>
#include <gui/table/BetTip.h>
#include <gui/table/PlayerItems.h>
#include <gui/table/TableLayout.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>
#include <utility>

using namespace Gui;
using StatsParts::drawButton;
using Kind = StatsSubject::Kind;

namespace {

struct Tab { StatsScreen::Page page; const char* words; const char* about; };
constexpr std::array<Tab, 3> tabs
{{
    { StatsScreen::Page::Money,   "Money",
      "Point at the chart for any roll or session. Bets still on the table do not count as "
      "lost. The o key shows or hides the other players." },
    { StatsScreen::Page::Bets,    "Bets",
      "The expected net is the average for fair dice and the money bet. The distance from it "
      "is mostly luck. Progressive bets have no mark." },
    { StatsScreen::Page::Numbers, "Numbers",
      "Point at a square for its bets won and lost, and the money." }
}};

constexpr float railWide  = 312.0f;
constexpr float entryTop  = 108.0f;
constexpr float entryHigh = 66.0f;
constexpr float entryStep = 74.0f;
constexpr float gap       = 20.0f;     ///< Below the table
constexpr float tabTop    = 24.0f;
constexpr float tabHigh   = 50.0f;
constexpr float tabWide   = 170.0f;

constexpr sf::Color background{13, 24, 66};
constexpr sf::Color rail{9, 16, 48};

//----------------------------------------------------------------

std::size_t
wrap(std::size_t now, int by, std::size_t count)
{
    const int size = static_cast<int>(count);
    return static_cast<std::size_t>(((static_cast<int>(now) + by) % size + size) % size);
}

//----------------------------------------------------------------
//
// Players first. The tables after them are not the one in play.
//
std::vector<ShownCandidate>
elsewhere(const ShownTable& table)
{
    std::vector<ShownCandidate> all = table.others;
    all.insert(all.end(), table.buddies.begin(), table.buddies.end());
    for (const ShownPlace& place : table.tables)
    {
        if (!place.here) all.push_back({place.id, place.name, "Table. " + place.about});
    }
    return all;
}

//----------------------------------------------------------------

std::string
nameOf(const ShownTable& table, const std::string& id)
{
    for (const ShownPlace& place : table.tables)
    {
        if (place.id == id) return place.name;
    }
    for (const ShownCandidate& one : elsewhere(table))
    {
        if (one.id == id) return one.name;
    }
    return "Gone";
}

} // namespace

//----------------------------------------------------------------

sf::FloatRect
StatsScreen::tabArea(Page page)
{
    return {{StatsParts::body.position.x + (tabWide + 10.0f) * static_cast<float>(page), tabTop},
            {tabWide, tabHigh}};
}

//----------------------------------------------------------------

sf::FloatRect
StatsScreen::switchArea(bool allTime)
{
    return {{1500.0f + (allTime ? 200.0f : 0.0f), tabTop}, {190.0f, tabHigh}};
}

//----------------------------------------------------------------

std::vector<StatsScreen::Entry>
StatsScreen::entries(const ShownTable& table) const
{
    std::vector<Entry> all;
    all.push_back({.subject = {Kind::Table, ""}, .name = "The Table", .net = table.house.net});
    for (std::size_t i = 0; i < ShownTable::numSeats; ++i)
    {
        const std::size_t seat   = (ShownTable::userSeat + i) % ShownTable::numSeats;
        const auto&       player = table.seats[seat];
        if (!player) continue;
        // The money on the table is not lost yet
        all.push_back({.subject = {Kind::Player, player->id}, .name = player->name,
                       .seat = seat,
                       .net  = player->net + static_cast<int>(player->onTable)});
    }
    const bool listed = std::ranges::contains(all, subject_, &Entry::subject);
    if (!listed) all.push_back({.subject = subject_, .name = nameOf(table, subject_.id)});

    float y = entryTop;
    for (Entry& entry : all)
    {
        entry.area = {{14.0f, y}, {railWide - 28.0f, entryHigh}};
        y += entryStep + (&entry == &all.front() ? gap : 0.0f);
    }
    if (!listed) all.back().area.position.y += gap;
    return all;
}

//----------------------------------------------------------------

sf::FloatRect
StatsScreen::pickArea(const ShownTable& table) const
{
    const sf::FloatRect last = entries(table).back().area;
    return {{last.position.x, last.position.y + entryStep + gap}, {last.size.x, 54.0f}};
}

//----------------------------------------------------------------

sf::Vector2f
StatsScreen::menuCorner(const ShownTable& table) const
{
    return pickArea(table).position + sf::Vector2f{40.0f, 54.0f};
}

//----------------------------------------------------------------

Menu
StatsScreen::menu(const ShownTable& table) const
{
    Menu menu{.title = "Not at the Table", .items = {}, .width = playerMenuWide};
    addPlayerItems(menu, elsewhere(table));
    menu.items.push_back({MenuItem::escape, "Close"});
    return menu;
}

//----------------------------------------------------------------

void
StatsScreen::show(const StatsSubject& subject)
{
    subject_ = subject;
    picking_ = false;
}

//----------------------------------------------------------------

void
StatsScreen::turn(int pages)
{
    page_ = tabs[wrap(static_cast<std::size_t>(page_), pages, tabs.size())].page;
}

//----------------------------------------------------------------

void
StatsScreen::step(const ShownTable& table, int by)
{
    const std::vector<Entry> all = entries(table);
    const auto at = std::ranges::find(all, subject_, &Entry::subject);
    show(all[wrap(static_cast<std::size_t>(at - all.begin()), by, all.size())].subject);
}

//----------------------------------------------------------------

void
StatsScreen::pick(const ShownTable& table, char key)
{
    picking_ = false;
    const std::vector<ShownCandidate> all = elsewhere(table);
    const ShownCandidate* chosen = playerFor(all, key);
    if (!chosen) return;
    const bool isTable = std::ranges::contains(table.tables, chosen->id, &ShownPlace::id);
    show({isTable ? Kind::Table : Kind::Player, chosen->id});
}

//----------------------------------------------------------------

void
StatsScreen::press(const ShownTable& table, sf::Vector2f point)
{
    if (picking_)
    {
        const Menu now  = menu(table);
        const auto item = now.itemAt(menuCorner(table), point);
        if (item) pick(table, now.items[*item].key);
        else if (!now.area(menuCorner(table)).contains(point)) picking_ = false;
        return;
    }
    for (const Tab& tab : tabs)
    {
        if (tabArea(tab.page).contains(point)) page_ = tab.page;
    }
    for (bool all : {false, true})
    {
        if (switchArea(all).contains(point)) allTime_ = all;
    }
    if (page_ == Page::Money && !allTime_ && MoneyPage::othersArea.contains(point))
    {
        others_ = !others_;
    }
    if (pickArea(table).contains(point))
    {
        picking_ = true;
        return;
    }
    for (const Entry& entry : entries(table))
    {
        if (entry.area.contains(point)) show(StatsSubject(entry.subject));
    }
}

//----------------------------------------------------------------

bool
StatsScreen::key(const ShownTable& table, char key)
{
    if (picking_)
    {
        if (menu(table).itemFor(key)) pick(table, key);
        return true;
    }
    if (key == 'a') allTime_ = !allTime_;
    if (key == 'o') others_  = !others_;
    return key != MenuItem::escape;
}

//----------------------------------------------------------------

void
StatsScreen::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table) const
{
    canvas.box({{0.0f, 0.0f}, TableLayout::screen}, Gradient{background});
    drawEntries(canvas, style, table);
    drawTabs(canvas, style);
    drawPage(canvas, style, table);
    if (picking_) menu(table).draw(canvas, style, menuCorner(table), mouse_);
}

//----------------------------------------------------------------

void
StatsScreen::drawEntries(Canvas& canvas, const TableStyle& style,
                         const ShownTable& table) const
{
    canvas.box({{0.0f, 0.0f}, {railWide, TableLayout::screen.y}}, Gradient{rail});
    canvas.text("Statistics", {railWide / 2.0f, 56.0f}, {Face::Heading, 32.0f, style.gold});
    canvas.text("won or lost this session", {railWide / 2.0f, 86.0f},
                {Face::Text, 18.0f, style.off});
    for (const Entry& entry : entries(table))
    {
        const bool on = entry.subject == subject_;
        if (on || over(entry.area)) canvas.box(entry.area, on ? style.hot : style.bar, 9.0f);
        if (on) canvas.frame(entry.area, style.gold, 2.0f, 9.0f);
        const float        middle = entry.area.getCenter().y;
        const sf::Vector2f dot{entry.area.position.x + 24.0f, middle};
        if (entry.seat) canvas.disc(dot, 11.0f, style.seats[*entry.seat]);
        else if (entry.subject.kind == Kind::Table)
        {
            canvas.box({dot - sf::Vector2f{11.0f, 11.0f}, {22.0f, 22.0f}}, on ? style.white : style.pointOn,
                       4.0f);
        }
        else canvas.ring(dot, 10.0f, style.off, 2.0f);

        const TextLook money{Face::Text, 21.0f,
                             on ? style.white : StatsParts::toneOf(style, entry.net.value_or(0)),
                             Align::Right};
        const float    right = entry.area.position.x + entry.area.size.x - 14.0f;
        float          used  = 0.0f;
        if (entry.net)
        {
            const std::string words = signedMoney(*entry.net);
            used = canvas.textWidth(words, money) + 12.0f;
            canvas.text(words, {right, middle + 7.5f}, money);
        }
        const TextLook name{on ? Face::TextBold : Face::Text, 23.0f, style.white, Align::Left};
        canvas.text(canvas.cutToFit(entry.name, name, right - used - dot.x - 22.0f),
                    {dot.x + 22.0f, middle + 8.0f}, name);
    }
    float y = 966.0f;
    for (const char* words : {"Left, Right: the page", "Up, Down: the name",
                              "a: this session, all time", "Esc: close"})
    {
        canvas.text(words, {28.0f, y}, {Face::Text, 18.0f, style.off, Align::Left});
        y += 28.0f;
    }
    const sf::FloatRect area = pickArea(table);
    drawButton(canvas, style, area, "Somebody Else...", false, over(area));
}

//----------------------------------------------------------------

void
StatsScreen::drawTabs(Canvas& canvas, const TableStyle& style) const
{
    for (const Tab& tab : tabs)
    {
        const sf::FloatRect area = tabArea(tab.page);
        drawButton(canvas, style, area, tab.words, tab.page == page_, over(area));
    }
    for (bool all : {false, true})
    {
        const sf::FloatRect area = switchArea(all);
        drawButton(canvas, style, area, all ? "All Time" : "This Session", all == allTime_,
                   over(area));
    }
}

//----------------------------------------------------------------

void
StatsScreen::drawPage(Canvas& canvas, const TableStyle& style, const ShownTable& table) const
{
    if (!table.stats || table.stats->subject != subject_) return;   // On its way
    const ShownStats& stats = *table.stats;
    if (!stats.error.empty())
    {
        StatsParts::drawNothing(canvas, style, stats.error);
        return;
    }
    const BetResults& results = allTime_ ? stats.allTime : stats.session;
    if (results.bets.empty())
    {
        StatsParts::drawNothing(canvas, style,
            allTime_      ? "No bets were ever decided here." :
            !stats.played ? "Not in this session. All Time has the earlier ones." :
                            "No bets have been decided yet in this session.");
        return;
    }

    const bool house = subject_.kind == Kind::Table;
    const auto mouse = picking_ ? std::nullopt : mouse_;
    std::vector<std::string> tip;
    switch (page_)
    {
        case Page::Money:
        {
            const MoneyStory& story = allTime_ ? stats.allTimeMoney : stats.sessionMoney;
            MoneyPage::draw(canvas, style, table, story, results, house, others_, mouse);
            if (mouse) tip = MoneyPage::tipAt(story, *mouse);
            break;
        }
        case Page::Bets:
            BetsPage::draw(canvas, style, results, house, mouse);
            if (mouse) tip = BetsPage::tipAt(results, *mouse);
            break;
        case Page::Numbers:
            NumbersPage::draw(canvas, style, results, house, mouse);
            if (mouse) tip = NumbersPage::tipAt(results, *mouse);
            break;
    }
    canvas.text(tabs[static_cast<std::size_t>(page_)].about,
                {StatsParts::body.position.x + 4.0f, 1060.0f},
                {Face::Text, 19.0f, style.off, Align::Left});
    if (!tip.empty()) drawWordsTip(canvas, style, tip, *mouse);
}

//----------------------------------------------------------------

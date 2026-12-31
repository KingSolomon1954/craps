//----------------------------------------------------------------
//
// File: BetEntry.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetEntry.h>
#include <gui/table/BetPlan.h>
#include <gui/table/BetStatsPanel.h>
#include <gui/table/Words.h>
#include <controller/automation/AutoOdds.h>
#include <controller/automation/QuickBets.h>
#include <gen/StringUtils.h>
#include <algorithm>
#include <string_view>

using namespace Gui;
using Gen::MoneyUtils::toString;

namespace {

constexpr char newKey = 'n';

//----------------------------------------------------------------

Gen::Money
oddsToSave(const ShownOffer& offer)
{
    return Ctrl::isPlanOddsBet(offer.name) ? offer.oddsNow : 0;
}

/// One for each entry there can be, without the key for a new one
constexpr std::string_view entryKeys = "123456789abcdefghijk";
static_assert(entryKeys.size() == Ctrl::QuickBets::MaxEntries);

//----------------------------------------------------------------
//
// The bet that is saved. Only the odds of the line bets can be.
//
std::string
savedBet(const ShownOffer& offer)
{
    const ShownOffer bet{.name = offer.name,
                         .number = canHaveOdds(offer.name) ? 0 : offer.number};
    return offerName(bet) + " " + toString(offer.betNow) +
           (oddsToSave(offer) ? ", odds " + toString(offer.oddsNow) : "");
}

//----------------------------------------------------------------

TableAction
saveAction(const ShownOffer& offer, const std::string& entry, bool isNew)
{
    TableAction action{.what = TableAction::What::SaveQuickBet};
    action.bet.name   = offer.name;
    action.bet.number = canHaveOdds(offer.name) ? 0 : offer.number;
    action.bet.total  = offer.betNow;
    action.quickBet   = {entry, isNew, oddsToSave(offer)};
    return action;
}

//----------------------------------------------------------------

const ShownOffer*
offerOf(const ShownTable& table, BetName name, unsigned number)
{
    const auto it = std::ranges::find_if(table.offers, [&](const ShownOffer& o)
    {
        return o.name == name && o.number == number;
    });
    return it == table.offers.end() ? nullptr : &*it;
}

} // namespace

//----------------------------------------------------------------

void
BetEntry::open(Kind kind, const ShownTable& table, const ShownOffer& offer,
               sf::Vector2f corner)
{
    place_ = Place{offer.name, offer.number, corner, Page::Amount};
    switch (kind)
    {
        case Kind::Amount:
        {
            const Gen::Money first = offer.current ? offer.current : offer.lastFill;
            window_.open({.title = offerName(offer),
                          .lines = {offerLimits(offer),
                                    offer.odds ? "Make the odds, in dollars:"
                                               : "Make the bet, in dollars:"},
                          .text  = first ? std::to_string(first) : "",
                          .longest = 7, .digitsOnly = true});
            return;
        }
        case Kind::AutoOdds:
        {
            place_->page = Page::AutoOdds;
            const ShownOffer bet{.name = offer.name, .number = offer.autoPoint};
            const bool line = offer.name == BetName::PassLine ||
                              offer.name == BetName::DontPass;
            window_.open({.title = "AutoOdds for " + offerName(bet) +
                                   (line ? " " + std::to_string(offer.autoPoint) : ""),
                          .lines = {"3x is three times the bet. 50 is $50.",
                                    "max is the most allowed. 0 is none."},
                          .text  = offer.autoOdds, .longest = 10});
            return;
        }
        case Kind::QuickBet:
            place_->page = Page::QuickBets;
            if (table.quickBets.empty()) askName(offer);
            return;
        case Kind::Stats:
            place_->page = Page::Stats;
            return;
    }
}

//----------------------------------------------------------------

void
BetEntry::askName(const ShownOffer& offer)
{
    place_->page = Page::NewQuickBet;
    window_.open({.title = "New QuickBet",
                  .lines = {"Starts with " + savedBet(offer), "Name:"},
                  .text = {}, .longest = Ctrl::QuickBets::MaxNameLength});
}

//----------------------------------------------------------------

bool
BetEntry::isAbout(const ShownOffer& offer) const
{
    return place_ && offer.name == place_->name && offer.number == place_->number;
}

//----------------------------------------------------------------

Menu
BetEntry::quickBets(const ShownTable& table) const
{
    Menu menu;
    const ShownOffer* offer = place_ ? offerOf(table, place_->name, place_->number)
                                     : nullptr;
    if (!offer) return menu;
    menu.width = 720.0f;
    menu.title = "Save " + savedBet(*offer) + " in a QuickBet";
    for (std::size_t i = 0; i < std::min(table.quickBets.size(), entryKeys.size()); ++i)
    {
        const ShownQuickBet& entry = table.quickBets[i];
        menu.items.push_back({.key = entryKeys[i], .words = entry.name,
                              .detail = entry.bets});
    }
    const bool full = table.quickBets.size() >= Ctrl::QuickBets::MaxEntries;
    menu.items.push_back({newKey, "New QuickBet...",
                          full ? "You already have " +
                                 std::to_string(Ctrl::QuickBets::MaxEntries) +
                                 " QuickBets, the most there can be." : ""});
    menu.items.push_back({MenuItem::escape, "Cancel"});
    return menu;
}

//----------------------------------------------------------------

void
BetEntry::type(char32_t character)
{
    if (isTyping()) window_.type(character);
}

//----------------------------------------------------------------

TableAction
BetEntry::key(const ShownTable& table, char key)
{
    if (!place_)    return {};
    if (isTyping()) return answer(table, window_.key(key));
    if (place_->page == Page::Stats)
    {
        if (key == MenuItem::escape || key == EntryWindow::enter) close();
        return {};
    }
    const Menu menu = quickBets(table);
    const auto item = menu.itemFor(key);
    return item ? choose(table, menu.items[*item]) : TableAction{};
}

//----------------------------------------------------------------

TableAction
BetEntry::press(const ShownTable& table, sf::Vector2f point)
{
    if (!place_)    return {};
    if (isTyping()) return answer(table, window_.press(place_->corner, point));
    if (place_->page == Page::Stats)
    {
        close();
        return {};
    }
    const Menu menu = quickBets(table);
    if (!menu.area(place_->corner).contains(point))
    {
        close();
        return {};
    }
    const auto item = menu.itemAt(place_->corner, point);
    return item ? choose(table, menu.items[*item]) : TableAction{};
}

//----------------------------------------------------------------

TableAction
BetEntry::choose(const ShownTable& table, const MenuItem& item)
{
    const ShownOffer* offer = offerOf(table, place_->name, place_->number);
    if (!offer || item.key == MenuItem::escape)
    {
        close();
        return {};
    }
    if (item.key == newKey)
    {
        if (item.whyNot.empty()) askName(*offer);
        return {};
    }
    close();
    return saveAction(*offer, item.words, false);
}

//----------------------------------------------------------------

TableAction
BetEntry::answer(const ShownTable& table, EntryWindow::Answer answer)
{
    if (answer == EntryWindow::Answer::None) return {};
    const ShownOffer* offer = offerOf(table, place_->name, place_->number);
    if (!offer || answer == EntryWindow::Answer::Cancelled)
    {
        if (place_->page == Page::NewQuickBet && !table.quickBets.empty())
        {
            place_->page = Page::QuickBets;  // Back to where it came from
        }
        else close();
        return {};
    }
    switch (place_->page)
    {
        case Page::Amount:      return amount(table, *offer);
        case Page::AutoOdds:    return autoOdds(*offer);
        case Page::NewQuickBet: return newQuickBet(table, *offer);
        case Page::QuickBets:
        case Page::Stats:       break;
    }
    return {};
}

//----------------------------------------------------------------

TableAction
BetEntry::amount(const ShownTable& table, const ShownOffer& offer)
{
    if (window_.text().empty())
    {
        window_.refuse("Type an amount.");
        return {};
    }
    const auto  total = static_cast<Gen::Money>(std::stoul(window_.text()));
    const auto& user  = table.seats[ShownTable::userSeat];
    const std::string why = !offer.whyNot.empty() ? offer.whyNot
        : whyNotTotal(offer, total, user ? user->balance : 0, toString(total));
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    close();
    if (total == offer.current) return {};
    return {TableAction::What::Bet,
            {offer.name, offer.number, offer.odds, offer.betId, total}};
}

//----------------------------------------------------------------

TableAction
BetEntry::autoOdds(const ShownOffer& offer)
{
    Ctrl::AutoOdds::Setting setting;
    const std::string why = Ctrl::AutoOdds::parseSetting(window_.text(), setting);
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    close();
    TableAction action{.what = TableAction::What::SetAutoOdds};
    action.bet.name = offer.name;
    action.autoOdds = {offer.autoPoint, setting.multiple, setting.amount,
                       setting.maxOdds};
    return action;
}

//----------------------------------------------------------------

TableAction
BetEntry::newQuickBet(const ShownTable& table, const ShownOffer& offer)
{
    const std::string name = Gen::StringUtils::trimmed(window_.text());
    std::string why = Ctrl::QuickBets::checkName(name);
    for (const ShownQuickBet& entry : table.quickBets)
    {
        if (Gen::StringUtils::insensitiveEquals(entry.name, name))
        {
            why = "There already is a QuickBet named " + entry.name + ".";
        }
    }
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    close();
    return saveAction(offer, name, true);
}

//----------------------------------------------------------------

void
BetEntry::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
               std::optional<sf::Vector2f> mouse) const
{
    if (!place_) return;
    if (isTyping()) window_.draw(canvas, style, place_->corner, mouse);
    else if (place_->page == Page::Stats)
    {
        const ShownOffer* offer = offerOf(table, place_->name, place_->number);
        if (offer) drawBetStats(canvas, style, table, *offer, place_->corner);
    }
    else quickBets(table).draw(canvas, style, place_->corner, mouse);
}

//----------------------------------------------------------------

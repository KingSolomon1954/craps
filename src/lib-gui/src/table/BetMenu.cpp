//----------------------------------------------------------------
//
// File: BetMenu.cpp
//
//----------------------------------------------------------------

#include <gui/table/BetMenu.h>
#include <gui/table/BetPlan.h>
#include <gui/table/Words.h>
#include <algorithm>
#include <array>

using namespace Gui;
using Ctrl::BetFlags::Change;
using Gen::MoneyUtils::toString;

namespace {

constexpr char fillKey    = 'f';  ///< Not l, which looks like 1
constexpr char oddsKey    = 'o';
constexpr char removeKey  = 'x';
constexpr char amountKey  = 'a';
constexpr char autoKey    = 'u';
constexpr char quickKey   = 'q';
constexpr char statsKey   = 's';
constexpr char allBetsKey = 'g';

constexpr const char* neverOdds =
    "Only Pass Line, Don’t Pass, Come and Don’t Come bets have odds.";

struct FlagItem { char key; Change change; };
constexpr std::array<FlagItem, 5> flagItems
{{
    { '1', Change::NotWorking },
    { '2', Change::NotWorkingNextRoll },
    { '3', Change::Working },
    { '4', Change::WorkingNextRoll },
    { '5', Change::TableDefault }
}};

//----------------------------------------------------------------

std::string
withAmount(const std::string& words, Gen::Money amount)
{
    return amount == 0 ? words : words + " (" + toString(amount) + ")";
}

//----------------------------------------------------------------
//
// The last fill replaces the bet, so what is there now goes back first.
//
std::string
whyNoFill(const ShownOffer& offer, const ShownTable& table)
{
    if (!offer.whyNot.empty()) return offer.whyNot;
    if (offer.lastFill == 0)   return "There is no last fill for this bet yet.";
    if (offer.lastFill == offer.current)
    {
        return "The last fill, " + toString(offer.lastFill) + ", is already there.";
    }
    const auto& user = table.seats[ShownTable::userSeat];
    return whyNotTotal(offer, offer.lastFill, user ? user->balance : 0,
                       "Last fill " + toString(offer.lastFill));
}

//----------------------------------------------------------------

std::string
whyNoOdds(const ShownOffer& offer)
{
    if (!canHaveOdds(offer.name)) return neverOdds;
    return offer.oddsNow == 0 ? "You have no odds here." : "";
}

//----------------------------------------------------------------

std::string
whyNoAutoOdds(const ShownOffer& offer)
{
    if (!canHaveOdds(offer.name)) return neverOdds;
    if (offer.autoPoint != 0)     return "";
    if (offer.name == BetName::PassLine || offer.name == BetName::DontPass)
    {
        return "AutoOdds are for each number, and there is no point yet.";
    }
    return "AutoOdds are for each number. Right click this bet under a number.";
}

//----------------------------------------------------------------

std::string
whyNoRemove(const ShownOffer& offer)
{
    if (offer.betId == 0) return "You have no bet here.";
    if (!offer.removable && offer.place().isProgressive())
    {
        return "This bet has to stay while a point is on, until it reaches a count that pays.";
    }
    return offer.removable ? "" : "This bet has to stay until it wins or loses.";
}

//----------------------------------------------------------------

std::string
whyNoFlags(const ShownOffer& offer)
{
    if (offer.takesFlags)        return "";
    if (offer.betId == 0)        return "You have no bet here.";
    if (canHaveOdds(offer.name)) return "Only the odds can be turned off, and there are none.";
    return "This kind of bet cannot be turned off.";
}

//----------------------------------------------------------------

void
addFlags(Menu& menu, const std::string& whyNot, const std::vector<Change>& now)
{
    for (const FlagItem& item : flagItems)
    {
        const bool toDefault = item.change == Change::TableDefault;
        menu.items.push_back({item.key,
                              (toDefault ? "Set to " : "Set ") + changeText(item.change),
                              whyNot, std::ranges::contains(now, item.change)});
    }
}

} // namespace

//----------------------------------------------------------------

void
BetMenu::open(const ShownOffer& offer, sf::Vector2f corner)
{
    place_ = Place{offer.place(), corner};
}

//----------------------------------------------------------------

bool
BetMenu::isAbout(const ShownOffer& offer) const
{
    return place_ && offer.place() == place_->bet;
}

//----------------------------------------------------------------

const ShownOffer*
BetMenu::offer(const ShownTable& table) const
{
    return place_ ? findOffer(table, place_->bet) : nullptr;
}

//----------------------------------------------------------------

Menu
BetMenu::progressiveMenu(const ShownTable& table, const ShownOffer& offer)
{
    Menu menu;
    menu.title = offerName(offer);
    menu.items =
    {
        { fillKey,   withAmount("Apply Last Fill", offer.lastFill), whyNoFill(offer, table) },
        { amountKey, "Enter Amount...", offer.whyNot },
        { removeKey, offer.betId == 0 ? "Remove Bet"
                     : "Remove Bet (" + toString(offer.returns) + " back)",
          whyNoRemove(offer) },
        { quickKey,  "Save as a QuickBet...",
          offer.betId == 0 ? "You have no bet here to save." : "" },
        { statsKey,  betTitle(offer) + "..." },
        { MenuItem::escape, "Close" }
    };
    return menu;
}

//----------------------------------------------------------------

Menu
BetMenu::menu(const ShownTable& table) const
{
    Menu menu;
    const ShownOffer* bet = offer(table);
    if (!bet) return menu;
    if (place_->bet.isProgressive()) return progressiveMenu(table, *bet);

    if (place_->allBets)
    {
        menu.title = "All Bets";
        const bool any = std::ranges::any_of(table.offers, &ShownOffer::takesFlags);
        addFlags(menu, any ? "" : "You have no bets that can be turned off.", {});
        menu.items.push_back({MenuItem::escape, "Back"});
        return menu;
    }
    menu.title = offerName(*bet);
    menu.items =
    {
        { fillKey,   withAmount("Apply Last Fill", bet->lastFill), whyNoFill(*bet, table) },
        { amountKey, "Enter Amount...", bet->whyNot },
        { oddsKey,   withAmount("Remove Odds", bet->oddsNow), whyNoOdds(*bet) },
        { removeKey, withAmount(bet->oddsNow ? "Remove Bet and Odds" : "Remove Bet",
                                bet->betNow + bet->oddsNow), whyNoRemove(*bet) },
        { autoKey,   (bet->autoOdds.empty() ? "Set AutoOdds"
                                            : "Change AutoOdds (" + bet->autoOdds + ")") +
                     "...", whyNoAutoOdds(*bet) },
        { quickKey,  "Save as a QuickBet...",
          bet->betId == 0 ? "You have no bet here to save." : "" },
        { statsKey,  betTitle(*bet) + "..." },
        { 0, canHaveOdds(bet->name) ? "Flags for the Odds" : "Flags for This Bet" }
    };
    addFlags(menu, whyNoFlags(*bet), bet->flags);
    menu.items.push_back({0, "All Bets"});
    menu.items.push_back({allBetsKey, "Flags for All Bets..."});
    menu.items.push_back({MenuItem::escape, "Close"});
    return menu;
}

//----------------------------------------------------------------

BetMenu::Choice
BetMenu::press(const ShownTable& table, sf::Vector2f point)
{
    if (!place_) return {};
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

BetMenu::Choice
BetMenu::key(const ShownTable& table, char key)
{
    if (!place_) return {};
    const Menu now  = menu(table);
    const auto item = now.itemFor(key);
    return item ? choose(table, now.items[*item]) : Choice{};
}

//----------------------------------------------------------------

BetMenu::Choice
BetMenu::choose(const ShownTable& table, const MenuItem& item)
{
    using What = TableAction::What;
    if (!item.whyNot.empty()) return {{}, item.whyNot};

    const ShownOffer* bet     = offer(table);
    const bool        allBets = place_->allBets;
    const sf::Vector2f corner = place_->corner;
    if (item.key == MenuItem::escape && allBets)
    {
        place_->allBets = false;
        return {};
    }
    if (item.key == allBetsKey)
    {
        place_->allBets = true;
        return {};
    }
    close();
    if (!bet || item.key == MenuItem::escape) return {};

    BetOrder order = orderFor(*bet, 0);
    switch (item.key)
    {
        case amountKey: return {{}, "", BetEntry::Kind::Amount,   corner};
        case autoKey:   return {{}, "", BetEntry::Kind::AutoOdds, corner};
        case quickKey:  return {{}, "", BetEntry::Kind::QuickBet, corner};
        case statsKey:  return {{}, "", BetEntry::Kind::Stats,    corner};
        case fillKey:
            order.total = bet->lastFill;
            return {{What::Bet, order}};
        case oddsKey:
            order.odds = true;
            return {{What::Bet, order}};
        case removeKey:
            return {{What::RemoveBet, order}};
        default:
            break;
    }
    const auto flag = std::ranges::find(flagItems, item.key, &FlagItem::key);
    if (flag == flagItems.end()) return {};
    return {{What::SetFlags, order, {allBets, flag->change}}};
}

//----------------------------------------------------------------

void
BetMenu::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              std::optional<sf::Vector2f> mouse) const
{
    if (place_) menu(table).draw(canvas, style, place_->corner, mouse);
}

//----------------------------------------------------------------

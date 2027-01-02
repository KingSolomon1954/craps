//----------------------------------------------------------------
//
// File: Offers.cpp
//
//----------------------------------------------------------------

#include <gui/model/Offers.h>
#include <craps/BetOdds.h>
#include <craps/BetStats.h>
#include <craps/CrapsBet.h>
#include <craps/CrapsTable.h>
#include <craps/OddsTables.h>
#include <craps/Player.h>
#include <algorithm>

using namespace Gui;

namespace {

//----------------------------------------------------------------

bool
isDont(BetName name)
{
    return name == BetName::DontPass || name == BetName::DontCome;
}

bool
takesOdds(BetName name)
{
    return isDont(name) || name == BetName::PassLine || name == BetName::Come;
}

//----------------------------------------------------------------
//
// The bets that pay the same whatever wins them. The others have a payout
// for each roll.
//
ShownPays
paysOf(BetName name, unsigned point, bool odds)
{
    using Tables = Craps::OddsTables;
    auto entry = [&](const auto& table) -> ShownPays
    {
        return {table[point].numerator, table[point].denominator};
    };
    if (odds) return isDont(name) ? entry(Tables::oddsDont) : entry(Tables::oddsPass);

    switch (name)
    {
        case BetName::Place:    return entry(Tables::oddsPlace);
        case BetName::Buy:      return entry(Tables::oddsPass);
        case BetName::Lay:      return entry(Tables::oddsDont);
        case BetName::Hardway:  return entry(Tables::oddsHardway);
        case BetName::PassLine:
        case BetName::DontPass:
        case BetName::Come:
        case BetName::DontCome: return {1, 1};
        case BetName::AnyCraps: return {7, 1};
        case BetName::AnySeven: return {4, 1};
        case BetName::Any711:   return {3, 1};
        default:                return {};
    }
}

//----------------------------------------------------------------
//
// The lasting choice, and the one for the next roll if there is one.
//
std::vector<Ctrl::BetFlags::Change>
flagsOf(const Craps::CrapsBet& bet)
{
    using Ctrl::BetFlags::Change;
    std::vector<Change> flags;
    switch (bet.flagStanding())
    {
        case Craps::FlagStanding::Default: flags.push_back(Change::TableDefault); break;
        case Craps::FlagStanding::Working: flags.push_back(Change::Working);      break;
        case Craps::FlagStanding::Off:     flags.push_back(Change::NotWorking);   break;
    }
    switch (bet.flagOneRoll())
    {
        case Craps::FlagOneRoll::None:    break;
        case Craps::FlagOneRoll::Off:     flags.push_back(Change::NotWorkingNextRoll); break;
        case Craps::FlagOneRoll::Working: flags.push_back(Change::WorkingNextRoll);    break;
    }
    return flags;
}

//----------------------------------------------------------------

ShownFee
feeOf(BetName name, const Craps::TableRules& rules)
{
    using Rules = Craps::TableRules;
    if (name != BetName::Buy && name != BetName::Lay) return {};
    const auto& fee    = name == BetName::Buy ? rules.buyCommission : rules.layCommission;
    const bool  atOnce = fee.collection == Rules::CommissionCollection::OnPlacement;
    return {fee.basisPoints, !atOnce && fee.basis == Rules::CommissionBasis::OnWin, atOnce};
}

//----------------------------------------------------------------
//
// A bet with a number is counted for that number. One without is counted
// for all of them.
//
ShownBetStats
statsOf(const Craps::CrapsTable& table, const Craps::Player& user, BetName name,
        unsigned number)
{
    const auto odds = Craps::BetOdds::of(name, number, table.getTableRules());
    const Craps::BetStats& bets = user.getCurrentStats().betStats;
    const Craps::BetOutcomeStats mine = number != 0 ? bets.tallyPoint(name, number)
                                                    : bets.tally(name);
    const Craps::WinLossCounts dice =
        table.getCurrentStats().rollStats.simulatedCounts(name, number);
    return {.winRate   = odds.winRate,
            .houseEdge = odds.houseEdge,
            .profit    = odds.profit,
            .against   = odds.against,
            .infavor   = odds.infavor,
            .fee       = feeOf(name, table.getTableRules()),
            .won       = mine.wins.count,
            .lost      = mine.losses.count,
            .wagered   = mine.wins.amountBet + mine.losses.amountBet,
            .odds      = mine.wins.oddsBet + mine.losses.oddsBet,
            .net       = static_cast<int>(mine.wins.amount) -
                         static_cast<int>(mine.losses.amount),
            .diceWon   = dice.wins,
            .diceLost  = dice.losses};
}

//----------------------------------------------------------------

class Maker
{
public:
    Maker(const Craps::CrapsTable& table, const Craps::Player& user,
          const Ctrl::LastFill::LastFills& fills)
        : table_(table), user_(user), fills_(fills) {}

    ShownOffer offer(BetName name, unsigned number) const;
    ShownOffer offer(Craps::ProgressiveKind kind, unsigned number) const;

private:
    const Craps::CrapsTable&         table_;
    const Craps::Player&             user_;
    const Ctrl::LastFill::LastFills& fills_;

    Gen::Money lastFill(BetName name, unsigned pivot, bool odds) const;
    std::string whyNot(Craps::ProgressiveKind kind, unsigned number,
                       const Craps::ProgressiveEntry* bet) const;
};

//----------------------------------------------------------------

Gen::Money
Maker::lastFill(BetName name, unsigned pivot, bool odds) const
{
    const auto it = std::ranges::find_if(fills_, [&](const auto& fill)
    {
        return fill.betName == name && fill.pivot == pivot && fill.isOddsBet == odds;
    });
    return it == fills_.end() ? 0 : it->amount;
}

//----------------------------------------------------------------
//
// A bet that has its number, or the point, takes odds. Until then the
// location takes the bet itself.
//
ShownOffer
Maker::offer(BetName name, unsigned number) const
{
    ShownOffer shown{.name = name, .number = number, .point = number};
    shown.stats = statsOf(table_, user_, name, number);
    const Craps::BetPtr bet = user_.findBet(name, number);

    shown.odds = bet && takesOdds(name) && bet->pivot() != 0;
    if (shown.odds)                         shown.point = bet->pivot();
    else if (name == BetName::PassLine)     shown.point = table_.getPoint();

    if (!shown.odds && takesOdds(name) && number != 0)
    {
        shown.whyNot = std::string(name == BetName::Come ? "Come" : "Don’t Come") +
                       " bets move here when a " + std::to_string(number) +
                       " is rolled.";
        return shown;
    }
    if (!table_.isBettingOpen())  shown.whyNot = "Betting is closed.";
    else if (!shown.odds) (void) table_.isBetAllowed(name, shown.whyNot);

    const Craps::BetAmountLimits limits = table_.getBetAmountLimits(
        name, shown.point, shown.odds, bet ? bet->contractAmount() : 0);
    shown.minimum  = limits.minimum;
    shown.maximum  = limits.maximum;
    shown.multiple = std::max<Gen::Money>(limits.increment, 1);
    shown.current  = !bet ? 0 : shown.odds ? bet->oddsAmount() : bet->contractAmount();
    shown.betId    = bet ? bet->betId() : 0;
    if (bet)
    {
        shown.betNow     = bet->contractAmount();
        shown.oddsNow    = bet->oddsAmount();
        shown.returns    = shown.betNow + shown.oddsNow;
        shown.removable  = table_.isBetRemovable(bet);
        shown.takesFlags = bet->canTakeFlag();
        if (shown.takesFlags) shown.flags = flagsOf(*bet);
    }
    shown.pays     = paysOf(name, shown.point, shown.odds);
    shown.lastFill = lastFill(name, shown.point, shown.odds);

    // Kept with the point when the bet was made after it, and otherwise not
    if (shown.lastFill == 0 && name == BetName::PassLine && !shown.odds)
    {
        shown.lastFill = lastFill(name, 0, false);
    }
    return shown;
}

//----------------------------------------------------------------
//
// A bet can be changed until its first roll, also when a new one could
// not be made now.
//
std::string
Maker::whyNot(Craps::ProgressiveKind kind, unsigned number,
              const Craps::ProgressiveEntry* bet) const
{
    if (!table_.isBettingOpen()) return "Betting is closed.";
    if (bet && bet->rolled)
    {
        return "Your bet has been rolled, so its wager is fixed until it is over.";
    }
    if (bet) return "";
    const Craps::ProgressiveRules& rules = table_.getTableRules().progressive;
    return user_.getProgressiveBets().checkPlace(kind, number, rules.wager.minimum,
                                                 table_.getPoint(), rules);
}

//----------------------------------------------------------------

ShownOffer
Maker::offer(Craps::ProgressiveKind kind, unsigned number) const
{
    const Craps::ProgressiveRules& rules = table_.getTableRules().progressive;
    const Craps::ProgressiveEntry* bet   = user_.getProgressiveBets().find(kind, number);
    ShownOffer shown{.number = number, .progressive = kind};

    shown.whyNot   = whyNot(kind, number, bet);
    shown.minimum  = rules.wager.minimum;
    shown.maximum  = rules.wager.maximum;
    shown.multiple = std::max<Gen::Money>(rules.wager.increment, 1);
    if (bet)
    {
        shown.current   = bet->wager;
        shown.betId     = bet->id;
        shown.betNow    = bet->wager;
        shown.returns   = bet->wager + Craps::ProgressiveRules::winFor(
                              bet->wager, bet->bet.centiNow().value_or(0));
        shown.removable = !bet->rolled || bet->bet.canRemove(table_.getPoint());
        shown.undoable  = !bet->rolled;
    }
    const auto fill = std::ranges::find_if(fills_, [&](const auto& entry)
    {
        return entry.progressive == kind && entry.pivot == number;
    });
    if (fill != fills_.end()) shown.lastFill = fill->amount;

    const Craps::BetOutcomeStats mine =
        user_.getCurrentStats().betStats.tallyProgressive(kind, number);
    shown.stats.won     = mine.wins.count;
    shown.stats.lost    = mine.losses.count;
    shown.stats.wagered = mine.wins.amountBet + mine.losses.amountBet;
    shown.stats.net     = static_cast<int>(mine.wins.amount) -
                          static_cast<int>(mine.losses.amount);
    return shown;
}

} // namespace

//----------------------------------------------------------------

void
Gui::copyAutomation(ShownTable& copy, const Ctrl::QuickBets& quickBets,
                    const Ctrl::AutoOdds& autoOdds)
{
    copy.quickBets.clear();
    for (const Ctrl::BetPlan& plan : quickBets.plans())
    {
        ShownQuickBet entry{plan.name, Ctrl::describe(plan)};
        for (const Ctrl::BetSpec& spec : plan.specs)
        {
            entry.each.push_back({{spec.betName, spec.pivot, spec.progressive},
                                  Ctrl::describe(spec), spec.amount});
        }
        copy.quickBets.push_back(std::move(entry));
    }
    copy.autoOdds = {.on = autoOdds.enabled(), .anySet = autoOdds.anySet(), .bets = {}};
    for (BetName name : Ctrl::AutoOdds::oddsBetNames())
    {
        ShownAutoOdds::Bet bet{.name = name, .all = autoOdds.summary(name)};
        for (std::size_t i = 0; i < bet.each.size(); ++i)
        {
            bet.each[i] = autoOdds.setting(name, ShownAutoOdds::points[i]).toString();
        }
        copy.autoOdds.bets.push_back(std::move(bet));
    }
    for (ShownOffer& offer : copy.offers)
    {
        if (!Ctrl::AutoOdds::isOddsBetName(offer.name)) continue;
        const bool line = offer.name == BetName::PassLine ||
                          offer.name == BetName::DontPass;
        offer.autoPoint = offer.point != 0 ? offer.point : line ? copy.point : 0;
        const auto setting = autoOdds.setting(offer.name, offer.autoPoint);
        offer.autoOdds = setting.isSet() ? setting.toString() : "";
    }
}

//----------------------------------------------------------------

std::vector<ShownOffer>
Gui::copyOffers(const Craps::CrapsTable& table, const std::string& userId,
                const Ctrl::LastFill::LastFills& lastFills)
{
    const auto players = table.getPlayers();
    const auto user = std::ranges::find_if(players, [&](const Craps::Player* player)
    {
        return player->getPlayerId() == userId;
    });
    if (user == players.end()) return {};

    const Maker maker(table, **user, lastFills);
    std::vector<ShownOffer> offers;
    for (BetName name : {BetName::PassLine, BetName::DontPass, BetName::Come,
                         BetName::DontCome, BetName::Field, BetName::AnyCraps,
                         BetName::AnySeven, BetName::Any711, BetName::CandE,
                         BetName::Horn, BetName::World})
    {
        offers.push_back(maker.offer(name, 0));
    }
    for (BetName name : {BetName::Lay, BetName::DontCome, BetName::Come,
                         BetName::Place, BetName::Buy})
    {
        for (unsigned number : {4u, 5u, 6u, 8u, 9u, 10u})
        {
            offers.push_back(maker.offer(name, number));
        }
    }
    for (unsigned number : {4u, 6u, 8u, 10u})
    {
        offers.push_back(maker.offer(BetName::Hardway, number));
    }
    for (Craps::ProgressiveKind kind : Craps::EnumProgressiveKind::enumerators)
    {
        for (unsigned number : {0u, 4u, 5u, 6u, 8u, 9u, 10u})
        {
            if (!Craps::EnumProgressiveKind::validNumber(kind, number)) continue;
            offers.push_back(maker.offer(kind, number));
        }
    }
    return offers;
}

//----------------------------------------------------------------

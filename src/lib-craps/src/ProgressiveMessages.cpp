//----------------------------------------------------------------
//
// File: ProgressiveMessages.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveMessages.h>

using namespace Craps;
using Ctrl::GameMessage;
using Ctrl::MessageCategory;
using Result = ProgressiveSettlement::Result;

//----------------------------------------------------------------

std::string
ProgressiveMessages::label(ProgressiveKind kind, unsigned number)
{
    std::string s = EnumProgressiveKind::displayName(kind);
    if (number != 0) s += " " + std::to_string(number);
    return s;
}

//----------------------------------------------------------------

std::string
ProgressiveMessages::oddsText(unsigned centi)
{
    const unsigned whole = centi / 100;
    const unsigned frac  = centi % 100;
    std::string s = std::to_string(whole);
    if (frac == 0) return s;
    s += '.';
    s += static_cast<char>('0' + frac / 10);
    if (frac % 10 != 0) s += static_cast<char>('0' + frac % 10);
    return s;
}

//----------------------------------------------------------------

std::string
ProgressiveMessages::ladderText(const ProgressiveLadder& ladder)
{
    std::string s;
    for (const auto& t : ladder.tiers())
    {
        if (!s.empty()) s += ' ';
        s += std::to_string(t.count) + ":" + oddsText(t.centi);
    }
    if (ladder.hasRoyal())
        s += " royal " + oddsText(ladder.royalCenti());
    return s;
}

//----------------------------------------------------------------

std::vector<std::string>
ProgressiveMessages::ladderHelp(const ProgressiveLadder& ladder)
{
    std::vector<std::string> lines;
    if (ladder.empty()) return lines;

    const auto& tiers = ladder.tiers();
    const auto& t = tiers.size() > 1 ? tiers[1] : tiers[0];
    lines.push_back("Example: " + std::to_string(t.count) + ":" +
                    oddsText(t.centi) + " is read as: reach a count of " +
                    std::to_string(t.count) + " to be");
    lines.push_back("paid " + oddsText(t.centi) +
                    " to 1. The highest count you reach is the one paid.");
    if (ladder.hasRoyal())
        lines.push_back("royal " + oddsText(ladder.royalCenti()) +
                        " is a bonus paid in place of a tier, " +
                        oddsText(ladder.royalCenti()) + " to 1.");
    return lines;
}

//----------------------------------------------------------------

GameMessage
ProgressiveMessages::placed(const PlayerId& id, const std::string& name,
                            ProgressiveKind kind, unsigned number,
                            Gen::Money wager)
{
    GameMessage m(MessageCategory::Bet);
    m.player(id, name)
     .plain(" bets ").win(Gen::MoneyUtils::toString(wager))
     .plain(" on ").info(label(kind, number));
    return m;
}

//----------------------------------------------------------------

GameMessage
ProgressiveMessages::changed(const PlayerId& id, const std::string& name,
                             ProgressiveKind kind, unsigned number,
                             Gen::Money from, Gen::Money to)
{
    GameMessage m(MessageCategory::Bet);
    m.player(id, name)
     .plain(" changes ").info(label(kind, number))
     .plain(" from ").plain(Gen::MoneyUtils::toString(from))
     .plain(" to ").win(Gen::MoneyUtils::toString(to));
    return m;
}

//----------------------------------------------------------------

GameMessage
ProgressiveMessages::tierReached(const PlayerId& id, const std::string& name,
                                 const ProgressiveTierHit& hit)
{
    GameMessage m(MessageCategory::Bet);
    m.player(id, name)
     .plain(" ").info(label(hit.kind, hit.number))
     .plain(" bet achieved a tier " + std::to_string(hit.tier) +
            " payout (" + oddsText(hit.centi) + " to 1)");
    return m;
}

//----------------------------------------------------------------

GameMessage
ProgressiveMessages::ended(const PlayerId& id, const std::string& name,
                           const ProgressiveOutcome& o, bool takenDown)
{
    const std::string what = label(o.kind, o.number);
    const std::string count = ", count " + std::to_string(o.settlement.count) +
                              (o.settlement.royal ? ", royal" : "");

    GameMessage m(MessageCategory::Bet);
    m.player(id, name);
    switch (o.settlement.result)
    {
    case Result::Win:
        if (takenDown) m.plain(" took down ").info(what).plain(" and wins ");
        else           m.plain(" wins ");
        m.win(Gen::MoneyUtils::toString(o.won));
        if (!takenDown) m.plain(" on ").info(what);
        m.plain(count);
        break;
    case Result::Lose:
        m.plain(" loses ").lose(Gen::MoneyUtils::toString(o.wager))
         .plain(" on ").info(what).plain(count);
        break;
    case Result::Return:
        m.plain(" took down ").info(what);
        break;
    }
    return m;
}

//----------------------------------------------------------------

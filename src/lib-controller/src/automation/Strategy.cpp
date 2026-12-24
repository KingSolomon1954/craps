//----------------------------------------------------------------
//
// File: Strategy.cpp
//
//----------------------------------------------------------------

#include <controller/automation/Strategy.h>
#include <gen/StringUtils.h>
#include <gen/Logger.h>
#include <algorithm>
#include <cctype>

using namespace Ctrl;

namespace {

template <class T>
std::optional<T>
readOpt(const YAML::Node& n, const char* key)
{
    const YAML::Node v = n[key];
    if (!v.IsDefined() || v.IsNull()) return std::nullopt;
    return v.as<T>();
}

} // namespace

//----------------------------------------------------------------

std::string
UnitBet::amountText() const
{
    return inUnits() ? std::to_string(units) + "u" : std::to_string(dollars);
}

//----------------------------------------------------------------

std::string
UnitBet::parseAmount(const std::string& raw, unsigned& units, Gen::Money& dollars)
{
    units = 0;
    dollars = 0;
    std::string text = Gen::StringUtils::withoutWhitespace(raw);
    const bool isUnits = !text.empty() && (text.back() == 'u' || text.back() == 'U');
    if (isUnits) text.pop_back();
    else if (!text.empty() && text.front() == '$') text.erase(0, 1);

    if (text.empty() || text.size() > 9 ||
        !std::all_of(text.begin(), text.end(),
                     [](unsigned char c) { return std::isdigit(c); }))
    {
        return "Amount must be like 5u or 25.";
    }
    const unsigned long v = std::stoul(text);
    if (v == 0)
    {
        return "Amount must be more than zero.";
    }
    if (isUnits) units = static_cast<unsigned>(v);
    else         dollars = static_cast<Gen::Money>(v);
    return "";
}

//----------------------------------------------------------------

std::string
Ctrl::triggerToString(Trigger t)
{
    switch (t)
    {
    case Trigger::ComeOut:   return "ComeOut";
    case Trigger::PointOn:   return "PointOn";
    case Trigger::EveryRoll: return "EveryRoll";
    case Trigger::Joined:    return "Joined";
    }
    return "EveryRoll";
}

//----------------------------------------------------------------

std::string
Ctrl::shooterToString(ShooterIs s)
{
    switch (s)
    {
    case ShooterIs::Any:   return "any";
    case ShooterIs::Self:  return "self";
    case ShooterIs::Other: return "other";
    }
    return "any";
}

//----------------------------------------------------------------

std::optional<Trigger>
Ctrl::parseTrigger(const std::string& text)
{
    const std::string t = Gen::StringUtils::toLower(text);
    for (Trigger v : {Trigger::ComeOut, Trigger::PointOn, Trigger::EveryRoll, Trigger::Joined})
    {
        if (Gen::StringUtils::toLower(triggerToString(v)) == t) return v;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<ShooterIs>
Ctrl::parseShooterIs(const std::string& text)
{
    const std::string t = Gen::StringUtils::toLower(text);
    for (ShooterIs v : {ShooterIs::Any, ShooterIs::Self, ShooterIs::Other})
    {
        if (shooterToString(v) == t) return v;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

const UnitPlan*
Strategy::findPlan(const std::string& name) const
{
    for (const auto& p : plans)
    {
        if (p.name == name) return &p;
    }
    return nullptr;
}

//----------------------------------------------------------------

YAML::Node
Strategy::toYAML() const
{
    YAML::Node node(YAML::NodeType::Map);
    node["playing"] = playing;

    YAML::Node pl(YAML::NodeType::Sequence);
    for (const auto& p : plans)
    {
        YAML::Node pn(YAML::NodeType::Map);
        pn["name"] = p.name;
        YAML::Node bets(YAML::NodeType::Sequence);
        for (const auto& b : p.bets)
        {
            YAML::Node bn(YAML::NodeType::Map);
            if (b.isProgressive())
                bn["progressive"] = Craps::EnumProgressiveKind::toString(b.progressive);
            else
                bn["betName"] = EnumBetName::toString(b.betName);
            if (b.pivot != 0) bn["pivot"] = b.pivot;
            if (b.isOdds)     bn["isOddsBet"] = true;
            bn["amount"] = b.amountText();
            bn.SetStyle(YAML::EmitterStyle::Flow);
            bets.push_back(bn);
        }
        pn["bets"] = bets;
        pl.push_back(pn);
    }
    node["plans"] = pl;

    YAML::Node rl(YAML::NodeType::Sequence);
    for (const auto& r : rules)
    {
        YAML::Node rn(YAML::NodeType::Map);
        rn["trigger"] = triggerToString(r.trigger);
        if (r.chance != 100.0)            rn["chance"] = r.chance;
        if (r.cycle)
        {
            YAML::Node cn(YAML::NodeType::Map);
            cn["bet"] = r.cycle->bet;
            cn["sit"] = r.cycle->sit;
            cn.SetStyle(YAML::EmitterStyle::Flow);
            rn["cycle"] = cn;
        }
        if (r.shooter != ShooterIs::Any)  rn["shooter"] = shooterToString(r.shooter);
        if (r.minBalance) rn["minBalance"] = *r.minBalance;
        if (r.maxBalance) rn["maxBalance"] = *r.maxBalance;
        if (r.maxBets)    rn["maxBets"] = *r.maxBets;
        YAML::Node an(YAML::NodeType::Map);
        switch (r.action)
        {
        case ActionKind::Plan:     an["plan"] = r.plan; break;
        case ActionKind::AutoOdds: an["autoOdds"] = true; break;
        case ActionKind::TakeDown: an["takeDown"] = true; break;
        case ActionKind::Nothing:  break;
        }
        rn["action"] = an;
        rl.push_back(rn);
    }
    node["rules"] = rl;

    YAML::Node lim(YAML::NodeType::Map);
    if (limits.stopWin)  lim["stopWin"]  = *limits.stopWin;
    if (limits.stopLoss) lim["stopLoss"] = *limits.stopLoss;
    node["limits"] = lim;

    if (sitOut)
    {
        YAML::Node sn(YAML::NodeType::Map);
        sn["bet"]    = EnumBetName::toString(sitOut->bet);
        sn["after"]  = sitOut->after;
        sn["cycles"] = sitOut->cycles;
        sn.SetStyle(YAML::EmitterStyle::Flow);
        node["sitOut"] = sn;
    }
    return node;
}

//----------------------------------------------------------------

void
Strategy::fromYAML(const YAML::Node& node)
{
    *this = Strategy{};
    if (!node.IsDefined() || node.IsNull())
    {
        return;
    }
    if (!node.IsMap())
    {
        LOG_WARN("Automation: not a map; ignoring it");
        return;
    }

    try
    {
        if (node["playing"]) playing = node["playing"].as<bool>();
    }
    catch (const std::exception&)
    {
        LOG_WARN("Automation: bad 'playing'; leaving it off");
    }

    // Plans
    const YAML::Node pl = node["plans"];
    if (pl.IsDefined() && pl.IsSequence())
    {
        for (const auto& pn : pl)
        {
            try
            {
                UnitPlan plan;
                plan.name = pn["name"].as<std::string>();
                const YAML::Node bets = pn["bets"];
                if (plan.name.empty() || !bets.IsSequence())
                {
                    throw std::runtime_error("no name or bets");
                }
                for (const auto& bn : bets)
                {
                    UnitBet b;
                    if (bn["progressive"])
                    {
                        b.progressive = Craps::EnumProgressiveKind::fromString(
                            bn["progressive"].as<std::string>());
                        if (b.progressive == Craps::ProgressiveKind::Invalid)
                        {
                            throw std::runtime_error("bad progressive bet name");
                        }
                    }
                    else
                    {
                        b.betName = EnumBetName::fromString(bn["betName"].as<std::string>());
                        if (b.betName == BetName::Invalid)
                        {
                            throw std::runtime_error("bad bet name");
                        }
                    }
                    if (bn["pivot"])  b.pivot  = bn["pivot"].as<unsigned>();
                    if (bn["isOddsBet"]) b.isOdds = bn["isOddsBet"].as<bool>();
                    const std::string why = UnitBet::parseAmount(
                        bn["amount"].as<std::string>(), b.units, b.dollars);
                    if (!why.empty()) throw std::runtime_error(why);
                    plan.bets.push_back(b);
                }
                if (plan.bets.empty()) throw std::runtime_error("no bets");
                plans.push_back(std::move(plan));
            }
            catch (const std::exception& ex)
            {
                LOG_WARN(std::string("Automation: skipping a plan: ") + ex.what());
            }
        }
    }

    // Rules
    const YAML::Node rl = node["rules"];
    if (rl.IsDefined() && rl.IsSequence())
    {
        for (const auto& rn : rl)
        {
            try
            {
                Rule r;
                auto trig = parseTrigger(rn["trigger"].as<std::string>());
                if (!trig) throw std::runtime_error("unknown trigger");
                r.trigger = *trig;
                if (rn["chance"])
                {
                    r.chance = rn["chance"].as<double>();
                    if (r.chance < 0.0 || r.chance > 100.0)
                    {
                        throw std::runtime_error("chance must be 0 to 100");
                    }
                }
                if (rn["cycle"])
                {
                    RuleCycle cy;
                    cy.bet = rn["cycle"]["bet"].as<unsigned>();
                    cy.sit = rn["cycle"]["sit"].as<unsigned>();
                    if (cy.bet == 0)
                    {
                        throw std::runtime_error("cycle bet must be at least 1");
                    }
                    r.cycle = cy;
                }
                if (rn["shooter"])
                {
                    auto sh = parseShooterIs(rn["shooter"].as<std::string>());
                    if (!sh) throw std::runtime_error("unknown shooter");
                    r.shooter = *sh;
                }
                r.minBalance = readOpt<Gen::Money>(rn, "minBalance");
                r.maxBalance = readOpt<Gen::Money>(rn, "maxBalance");
                r.maxBets    = readOpt<unsigned>(rn, "maxBets");

                const YAML::Node an = rn["action"];
                if (an.IsDefined() && an.IsMap())
                {
                    if (an["plan"])
                    {
                        r.action = ActionKind::Plan;
                        r.plan   = an["plan"].as<std::string>();
                        if (!findPlan(r.plan)) throw std::runtime_error("no plan named " + r.plan);
                    }
                    else if (an["autoOdds"] && an["autoOdds"].as<bool>())
                    {
                        r.action = ActionKind::AutoOdds;
                    }
                    else if (an["takeDown"] && an["takeDown"].as<bool>())
                    {
                        r.action = ActionKind::TakeDown;
                    }
                }
                rules.push_back(r);
            }
            catch (const std::exception& ex)
            {
                LOG_WARN(std::string("Automation: skipping a rule: ") + ex.what());
            }
        }
    }

    // Limits
    const YAML::Node lim = node["limits"];
    if (lim.IsDefined() && lim.IsMap())
    {
        try
        {
            limits.stopWin  = readOpt<Gen::Money>(lim, "stopWin");
            limits.stopLoss = readOpt<Gen::Money>(lim, "stopLoss");
        }
        catch (const std::exception&)
        {
            limits = StrategyLimits{};
            LOG_WARN("Automation: bad limits; ignoring them");
        }
    }

    // Sit out
    const YAML::Node so = node["sitOut"];
    if (so.IsDefined() && !so.IsNull())
    {
        try
        {
            SitOut s;
            s.bet    = EnumBetName::fromString(so["bet"].as<std::string>());
            s.after  = so["after"].as<unsigned>();
            s.cycles = so["cycles"].as<unsigned>();
            if (s.bet != BetName::PassLine && s.bet != BetName::DontPass)
            {
                throw std::runtime_error("bet must be PassLine or DontPass");
            }
            if (s.after == 0 || s.cycles == 0)
            {
                throw std::runtime_error("after and cycles must be at least 1");
            }
            sitOut = s;
        }
        catch (const std::exception& ex)
        {
            LOG_WARN(std::string("Automation: ignoring sitOut: ") + ex.what());
        }
    }
}

//----------------------------------------------------------------

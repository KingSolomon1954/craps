//----------------------------------------------------------------
//
// File: BuddyBrain.cpp
//
//----------------------------------------------------------------

#include <controller/automation/BuddyBrain.h>
#include <craps/ProgressiveMessages.h>

using namespace Ctrl;

namespace {

bool
triggerMatches(Trigger ruleTrigger, Trigger event)
{
    return ruleTrigger == Trigger::EveryRoll || ruleTrigger == event;
}

bool
conditionsHold(const Rule& r, const BuddyContext& ctx)
{
    if (r.shooter == ShooterIs::Self  && !ctx.isShooter) return false;
    if (r.shooter == ShooterIs::Other &&  ctx.isShooter) return false;
    if (r.minBalance && ctx.balance < *r.minBalance)     return false;
    if (r.maxBalance && ctx.balance > *r.maxBalance)     return false;
    if (r.maxBets    && ctx.betsOnTable >= *r.maxBets)   return false;
    return true;
}

void
addSpec(std::vector<BetSpec>& specs, const BetSpec& s)
{
    for (auto& e : specs)
    {
        if (e.sameSpot(s)) { e.amount = s.amount; return; }
    }
    specs.push_back(s);
}

} // namespace

//----------------------------------------------------------------

Gen::Money
Ctrl::resolveAmount(const UnitBet& bet, const Craps::BetAmountLimits& limits)
{
    Gen::Money amount = bet.inUnits() ? bet.units * limits.minimum : bet.dollars;
    if (limits.maximum > 0 && amount > limits.maximum)
    {
        amount = limits.maximum;
    }
    const Gen::Money inc = (limits.increment == 0) ? 1 : limits.increment;
    amount -= amount % inc;
    if (amount == 0 || amount < limits.minimum)
    {
        return 0;
    }
    return amount;
}

//----------------------------------------------------------------

BuddyDecision
Ctrl::decide(const Strategy& strategy, AutoOdds& autoOdds,
             const BuddyContext& ctx, BuddyRng& rng)
{
    BuddyDecision d;
    if (!strategy.playing)
    {
        return d;
    }

    if (strategy.limits.stopWin && ctx.sessionNet >= static_cast<long>(*strategy.limits.stopWin))
    {
        d.stopBetting = true;
        d.notes.push_back("is up $" + std::to_string(ctx.sessionNet) +
                          " and stops betting.");
        return d;
    }
    if (strategy.limits.stopLoss && -ctx.sessionNet >= static_cast<long>(*strategy.limits.stopLoss))
    {
        d.stopBetting = true;
        d.notes.push_back("is down $" + std::to_string(-ctx.sessionNet) +
                          " and stops betting.");
        return d;
    }

    for (const Rule& r : strategy.rules)
    {
        if (!triggerMatches(r.trigger, ctx.event) || !conditionsHold(r, ctx))
        {
            continue;
        }
        if (!rng.chance(r.chance))
        {
            continue;
        }

        switch (r.action)
        {
        case ActionKind::Plan:
        {
            const UnitPlan* plan = strategy.findPlan(r.plan);
            if (!plan) break;
            for (const UnitBet& b : plan->bets)
            {
                Craps::BetAmountLimits lim;
                if (b.isProgressive())
                {
                    if (ctx.progressiveLimitsFor)
                        lim = ctx.progressiveLimitsFor(b.progressive, b.pivot);
                }
                else if (ctx.limitsFor)
                {
                    lim = ctx.limitsFor(b.betName, b.pivot, b.isOdds);
                }
                BetSpec s;
                s.betName     = b.betName;
                s.progressive = b.progressive;
                s.pivot       = b.pivot;
                s.isOdds      = b.isOdds;
                s.amount      = resolveAmount(b, lim);
                if (s.amount == 0)
                {
                    const std::string what = b.isProgressive()
                        ? Craps::ProgressiveMessages::label(b.progressive, b.pivot)
                        : EnumBetName::toString(b.betName);
                    d.notes.push_back("skips " + what +
                                      ": " + b.amountText() + " is below the table minimum.");
                    continue;
                }
                addSpec(d.specs, s);
            }
            break;
        }
        case ActionKind::AutoOdds:
        {
            AutoOdds::Plan p = autoOdds.plan(ctx.candidates);
            for (const BetSpec& s : p.specs) addSpec(d.specs, s);
            for (const std::string& n : p.skipped) d.notes.push_back("skips " + n);
            break;
        }
        case ActionKind::TakeDown:
            d.takeDown = true;
            break;
        case ActionKind::Nothing:
            break;
        }
    }
    return d;
}

//----------------------------------------------------------------

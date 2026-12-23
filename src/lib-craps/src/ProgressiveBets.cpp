//----------------------------------------------------------------
//
// File: ProgressiveBets.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveBets.h>
#include <algorithm>

using namespace Craps;
using Result = ProgressiveSettlement::Result;

//----------------------------------------------------------------

std::string
ProgressiveOutcome::statsKey() const
{
    std::string s = EnumProgressiveKind::toString(kind);
    if (number != 0) s += std::to_string(number);
    return s;
}

//----------------------------------------------------------------

std::string
ProgressiveBets::checkPlace(ProgressiveKind kind, unsigned number,
                            Gen::Money wager, unsigned point,
                            const ProgressiveRules& rules) const
{
    if (kind == ProgressiveKind::Count || kind == ProgressiveKind::Invalid)
        return "Not a progressive bet.";
    const std::string name = EnumProgressiveKind::displayName(kind);
    if (!EnumProgressiveKind::validNumber(kind, number))
        return name + " needs a valid number.";
    if (!EnumProgressiveKind::canPlace(kind, point))
        return name + " can be placed only on a come-out roll.";
    if (const auto* e = find(kind, number))
        return e->rolled
            ? "You already have that " + name + " bet and it has been "
              "rolled. It cannot be changed until it is over."
            : "You already have that " + name + " bet.";
    if (rules.ladderFor(kind, number).empty())
        return name + " is not offered at this table.";
    return rules.checkWager(wager);
}

//----------------------------------------------------------------

ProgressiveBets::Placed
ProgressiveBets::place(ProgressiveKind kind, unsigned number,
                       Gen::Money wager, unsigned point,
                       const ProgressiveRules& rules)
{
    Placed p;
    p.error = checkPlace(kind, number, wager, point, rules);
    if (!p.ok()) return p;

    entries_.push_back({nextId_,
                        wager,
                        ProgressiveBet(kind, number,
                                       rules.ladderFor(kind, number),
                                       rules.worksOnComeOut(kind))});
    p.id = nextId_++;
    return p;
}

//----------------------------------------------------------------

ProgressiveOutcome
ProgressiveBets::outcomeFor(const ProgressiveEntry& e,
                            const ProgressiveSettlement& s,
                            const ProgressiveRules&)
{
    ProgressiveOutcome o;
    o.id         = e.id;
    o.kind       = e.bet.kind();
    o.number     = e.bet.number();
    o.wager      = e.wager;
    o.settlement = s;
    switch (s.result)
    {
    case Result::Lose:
        break;
    case Result::Return:
        o.returned = e.wager;
        break;
    case Result::Win:
        o.won      = ProgressiveRules::winFor(e.wager, s.centi);
        o.returned = e.wager + o.won;
        break;
    }
    return o;
}

//----------------------------------------------------------------

ProgressiveBets::Removed
ProgressiveBets::remove(unsigned id, unsigned point,
                        const ProgressiveRules& rules)
{
    Removed r;
    const auto it = std::find_if(entries_.begin(), entries_.end(),
        [id](const ProgressiveEntry& e) { return e.id == id; });
    if (it == entries_.end())
    {
        r.error = "No such progressive bet.";
        return r;
    }
    if (!it->rolled)
    {
        // Nothing has happened to it yet, so it comes back whole
        r.outcome = outcomeFor(*it, {Result::Return, 0, false, 0}, rules);
        entries_.erase(it);
        return r;
    }
    if (!it->bet.canRemove(point))
    {
        r.error = EnumProgressiveKind::displayName(it->bet.kind()) +
                  " cannot be removed now. It must stay until the next "
                  "come-out roll.";
        return r;
    }
    r.outcome = outcomeFor(*it, it->bet.remove(point), rules);
    entries_.erase(it);
    return r;
}

//----------------------------------------------------------------

std::vector<ProgressiveOutcome>
ProgressiveBets::roll(const ProgressiveRoll& roll, const ProgressiveRules& rules,
                      std::vector<ProgressiveTierHit>* hits)
{
    std::vector<ProgressiveOutcome> done;
    for (auto it = entries_.begin(); it != entries_.end(); )
    {
        it->rolled = true;
        const ProgressiveStep step = it->bet.step(roll);
        if (step.settled)
        {
            done.push_back(outcomeFor(*it, step.settlement, rules));
            it = entries_.erase(it);
        }
        else
        {
            if (hits != nullptr && step.counted)
            {
                const auto& tiers = it->bet.ladder().tiers();
                for (std::size_t i = 0; i < tiers.size(); ++i)
                {
                    if (tiers[i].count == it->bet.count())
                    {
                        hits->push_back({it->bet.kind(), it->bet.number(),
                                         static_cast<unsigned>(i + 1),
                                         tiers[i].count, tiers[i].centi});
                    }
                }
            }
            ++it;
        }
    }
    return done;
}

//----------------------------------------------------------------

std::string
ProgressiveBets::checkChange(unsigned id, Gen::Money newWager,
                             const ProgressiveRules& rules) const
{
    const ProgressiveEntry* e = find(id);
    if (e == nullptr) return "No such progressive bet.";
    const std::string name = EnumProgressiveKind::displayName(e->bet.kind());
    if (e->rolled)
        return "Your " + name + " bet has been rolled. It cannot be "
               "changed until it is over.";
    return rules.checkWager(newWager);
}

//----------------------------------------------------------------

std::string
ProgressiveBets::change(unsigned id, Gen::Money newWager,
                        const ProgressiveRules& rules)
{
    std::string why = checkChange(id, newWager, rules);
    if (!why.empty()) return why;
    return setWager(id, newWager) ? std::string{} : "No such progressive bet.";
}

//----------------------------------------------------------------

bool
ProgressiveBets::setWager(unsigned id, Gen::Money wager)
{
    for (auto& e : entries_)
    {
        if (e.id == id)
        {
            e.wager = wager;
            return true;
        }
    }
    return false;
}

//----------------------------------------------------------------

Gen::Money
ProgressiveBets::clear()
{
    const Gen::Money total = totalWagered();
    entries_.clear();
    return total;
}

//----------------------------------------------------------------

const ProgressiveEntry*
ProgressiveBets::find(unsigned id) const
{
    for (const auto& e : entries_)
        if (e.id == id) return &e;
    return nullptr;
}

//----------------------------------------------------------------

const ProgressiveEntry*
ProgressiveBets::find(ProgressiveKind kind, unsigned number) const
{
    for (const auto& e : entries_)
        if (e.bet.kind() == kind && e.bet.number() == number) return &e;
    return nullptr;
}

//----------------------------------------------------------------

Gen::Money
ProgressiveBets::totalWagered() const
{
    Gen::Money total = 0;
    for (const auto& e : entries_) total += e.wager;
    return total;
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// File: BuddyRunner.cpp
//
//----------------------------------------------------------------

#include <controller/automation/BuddyRunner.h>
#include <controller/automation/BetExecutor.h>
#include <controller/automation/BuddyBrain.h>
#include <controller/core/GameEvents.h>
#include <controller/core/Globals.h>
#include <controller/core/PlayerManager.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <gen/EventManager.h>
#include <gen/Logger.h>

using namespace Ctrl;

//----------------------------------------------------------------

std::vector<AutoOdds::Candidate>
Ctrl::oddsCandidates(const Craps::Player& player)
{
    std::vector<AutoOdds::Candidate> candidates;
    for (const auto& bet : player.getBets())
    {
        if (!AutoOdds::isOddsBetName(bet->betName()))
        {
            continue;
        }
        AutoOdds::Candidate c;
        c.betId    = bet->betId();
        c.betName  = bet->betName();
        c.pivot    = bet->pivot();
        c.contract = bet->contractAmount();
        c.odds     = bet->oddsAmount();
        c.limits   = Gbl::pTable->getBetAmountLimits(
                         c.betName, c.pivot, true, c.contract);
        candidates.push_back(c);
    }
    return candidates;
}

//----------------------------------------------------------------

BuddyRunner::BuddyRunner(std::uint64_t seed)
    : rng_(seed)
{
}

//----------------------------------------------------------------

void
BuddyRunner::onBettingOpened()
{
    done_.clear();
    runAll();
}

//----------------------------------------------------------------

void
BuddyRunner::beforeRoll()
{
    runAll();
    done_.clear();      // The roll ends this betting round
}

//----------------------------------------------------------------

void
BuddyRunner::onBetResolved(const Ctrl::UslBetResolved& ev)
{
    if (ev.progressive || Gbl::pPlayerMgr == nullptr)
    {
        return;
    }
    PlayerPrefs* prefs = Gbl::pPlayerMgr->getPrefs(ev.playerId);
    if (prefs == nullptr || !prefs->automation().sitOut)
    {
        return;
    }
    const bool won  = ev.amountWin  > 0;
    const bool lost = ev.amountLose > 0;
    if (won || lost)        // A push is neither
    {
        noteBetResult(prefs->automation(), states_[ev.playerId], ev.betName, won);
    }
}

//----------------------------------------------------------------

void
BuddyRunner::onPointCycleEnded()
{
    cyclesEnded_++;
}

//----------------------------------------------------------------

void
BuddyRunner::onTableSwitched()
{
    states_.clear();
    stopped_.clear();
    cyclesEnded_ = 0;
}

//----------------------------------------------------------------

void
BuddyRunner::runAll()
{
    if (Gbl::pTable == nullptr || Gbl::pPlayerMgr == nullptr ||
        !Gbl::pTable->isBettingOpen())
    {
        return;
    }

    const Craps::Player* user = Gbl::pPlayerMgr->getUserPlayer();
    for (Craps::Player* p : Gbl::pTable->getPlayers())
    {
        if (p != nullptr && p != user && done_.insert(p->getPlayerId()).second)
        {
            runBuddy(*p);
        }
    }
}

//----------------------------------------------------------------

void
BuddyRunner::say(const Craps::Player& buddy, const std::string& text) const
{
    Ctrl::UslGameMessage usl;
    usl.message = GameMessage(MessageCategory::Buddy)
                      .player(buddy.getPlayerId(), buddy.getName())
                      .plain(" " + text);
    Gen::EventManager::instance().publish(usl);
}

//----------------------------------------------------------------

void
BuddyRunner::runBuddy(Craps::Player& buddy)
{
    const Craps::PlayerId id = buddy.getPlayerId();
    PlayerPrefs* prefs = Gbl::pPlayerMgr->getPrefs(id);
    if (prefs == nullptr || !prefs->automation().playing)
    {
        return;
    }

    const Craps::CrapsTable& table = *Gbl::pTable;

    BuddyContext ctx;
    ctx.event       = table.isComeOutRoll() ? Trigger::ComeOut : Trigger::PointOn;
    ctx.point       = table.getPoint();
    ctx.rollCount   = table.getNumRolls();
    ctx.isShooter   = (table.getCurrentShooter() == &buddy);
    ctx.balance     = buddy.getBalance();
    ctx.sessionNet  = buddy.getSessionNet();
    ctx.betsOnTable = buddy.getNumBetsOnTable();
    ctx.cyclesEnded = cyclesEnded_;
    if (prefs->autoOdds().enabled())
    {
        ctx.candidates = oddsCandidates(buddy);
    }
    ctx.limitsFor = [&table, &buddy](BetName name, unsigned pivot, bool isOdds)
    {
        Gen::Money contract = 0;
        if (isOdds)
        {
            if (auto bet = buddy.findBet(name, pivot)) contract = bet->contractAmount();
        }
        return table.getBetAmountLimits(name, pivot, isOdds, contract);
    };

    ctx.progressiveLimitsFor = [&table](Craps::ProgressiveKind, unsigned)
    {
        const auto& w = table.getTableRules().progressive.wager;
        Craps::BetAmountLimits l;
        l.minimum   = w.minimum;
        l.maximum   = w.maximum;
        l.increment = w.increment;
        return l;
    };

    const BuddyDecision d = decide(prefs->automation(), prefs->autoOdds(), ctx, rng_,
                                   states_[id]);
    for (const auto& a : d.announce)
    {
        say(buddy, a);
    }

    if (d.stopBetting)
    {
        if (stopped_.insert(id).second)
        {
            for (const auto& n : d.notes) say(buddy, n);
        }
        return;
    }
    stopped_.erase(id);

    for (const auto& n : d.notes)
    {
        LOG_INFO("Buddy " + buddy.getName() + " " + n);
    }

    if (d.takeDown)
    {
        for (const auto& bet : buddy.getBets())
        {
            if (table.isBetRemovable(bet))
            {
                (void)buddy.removeBet(bet->betId());
            }
        }
    }

    if (!d.specs.empty())
    {
        // Not LastFill: these are not the player's own choice of bet
        const auto result = BetExecutor::apply(buddy, d.specs, nullptr);
        const auto detail = result.skippedDetail();
        LOG_INFO("Buddy " + buddy.getName() + ": " + result.headline() +
                 (detail.empty() ? "" : "\n" + detail));
    }
}

//----------------------------------------------------------------

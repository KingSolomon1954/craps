//----------------------------------------------------------------
//
// File: GameNarrator.cpp
//
//----------------------------------------------------------------

#include <cui/core/GameNarrator.h>
#include <cui/panels/WindowMessageArea.h>
#include <controller/core/CrapsReaders.h>
#include <craps/EnumBetName.h>
#include <gen/MoneyUtils.h>

using namespace Cui;
using Ctrl::GameMessage;
using Ctrl::MessageCategory;
using Gen::MoneyUtils::toString;

//----------------------------------------------------------------

namespace {

class CtrlRoster : public NarratorRoster
{
public:
    std::string name(const Craps::PlayerId& id) const override
    {
        for (const auto& p : Ctrl::CrapsReaders::readPlayerRoster())
            if (p.playerId == id) return p.name;
        return "A player";
    }

    bool isBuddy(const Craps::PlayerId& id) const override
    {
        for (const auto& p : Ctrl::CrapsReaders::readPlayerRoster())
            if (p.playerId == id) return p.kind == Ctrl::PlayerKind::Buddy;
        return false;
    }

    std::size_t buddiesAtTable() const override
    {
        std::size_t n = 0;
        for (const auto& p : Ctrl::CrapsReaders::readPlayerRoster())
            if (p.atTable && p.kind == Ctrl::PlayerKind::Buddy) ++n;
        return n;
    }

    std::string tableName() const override
    {
        return Ctrl::CrapsReaders::readTableName();
    }

    std::string userName() const override
    {
        return Ctrl::CrapsReaders::getUserPlayerName();
    }

    std::vector<std::pair<Craps::PlayerId, std::string>>
    playersAtTable() const override
    {
        std::vector<std::pair<Craps::PlayerId, std::string>> v;
        for (const auto& p : Ctrl::CrapsReaders::readPlayerRoster())
            if (p.atTable) v.emplace_back(p.playerId, p.name);
        return v;
    }
};

} // namespace

//----------------------------------------------------------------

GameNarrator&
GameNarrator::instance()
{
    static CtrlRoster roster;
    static GameNarrator narrator(roster,
        [](const GameMessage& m) { WindowMessageArea::instance().post(m); });
    return narrator;
}

//----------------------------------------------------------------

std::string
GameNarrator::betLabel(BetName b, unsigned pivot)
{
    std::string s = EnumBetName::toString(b);
    if (pivot != 0) s += " " + std::to_string(pivot);
    return s;
}

//----------------------------------------------------------------
//
// With many buddies, their bets are counted, not listed. Returns true
// if this buddy's bet was counted.
//
bool
GameNarrator::tallyThisBuddy(const Craps::PlayerId& id)
{
    if (!roster_.isBuddy(id)) return false;
    if (roster_.buddiesAtTable() <= MaxBuddiesListed) return false;

    for (auto& [pid, t] : tally_)
    {
        if (pid == id) { ++t.bets; return true; }
    }
    tally_.push_back({id, {roster_.name(id), 1}});
    return true;
}

//----------------------------------------------------------------

void
GameNarrator::onBetMade(const Ctrl::UslBetMade& ev)
{
    odds_[ev.betId] = ev.oddsAmount;
    pivots_[ev.betId] = ev.pivot;
    if (tallyThisBuddy(ev.playerId)) return;

    GameMessage m(roster_.isBuddy(ev.playerId) ? MessageCategory::Buddy
                                               : MessageCategory::Bet);
    m.player(ev.playerId, roster_.name(ev.playerId))
     .plain(" bets ").win(toString(ev.contractAmount))
     .plain(" on ").info(betLabel(ev.betName, ev.pivot));
    if (ev.oddsAmount > 0)
        m.plain(" with ").win(toString(ev.oddsAmount)).plain(" odds");
    post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onBetChanged(const Ctrl::UslBetChanged& ev)
{
    const Gen::Money before = odds_.contains(ev.betId) ? odds_[ev.betId] : 0;
    odds_[ev.betId] = ev.oddsAmount;

    // A Come bet that goes to its number while the dice are in play
    const unsigned pivotBefore = pivots_.contains(ev.betId) ? pivots_[ev.betId] : 0;
    pivots_[ev.betId] = ev.pivot;
    if (inRoll_ && pivotBefore == 0 && ev.pivot != 0 &&
        (ev.betName == BetName::Come || ev.betName == BetName::DontCome))
    {
        moved_.push_back({ev.playerId, ev.betName, ev.pivot});
        return;
    }
    if (tallyThisBuddy(ev.playerId)) return;

    GameMessage m(roster_.isBuddy(ev.playerId) ? MessageCategory::Buddy
                                               : MessageCategory::Bet);
    m.player(ev.playerId, roster_.name(ev.playerId));

    if (ev.oddsAmount > before)
    {
        m.plain(" put ").win(toString(ev.oddsAmount - before))
         .plain(" odds on ").info(betLabel(ev.betName, ev.pivot));
    }
    else
    {
        m.plain(" changed ").info(betLabel(ev.betName, ev.pivot))
         .plain(" to ").win(toString(ev.contractAmount));
        if (ev.oddsAmount > 0)
            m.plain(" with ").win(toString(ev.oddsAmount)).plain(" odds");
    }
    post(m);
}

//----------------------------------------------------------------
//
// While the dice are in play, a removed bet was taken by the table: a
// loser, or a winner that comes down. Otherwise the player took it down.
//
void
GameNarrator::onBetRemoved(const Ctrl::UslBetRemoved& ev)
{
    odds_.erase(ev.betId);
    const unsigned pivot = pivots_.contains(ev.betId) ? pivots_[ev.betId] : 0;
    pivots_.erase(ev.betId);

    if (inRoll_)
    {
        gone_.push_back({ev.playerId, ev.betId, ev.betName, pivot});
        return;
    }
    if (roster_.isBuddy(ev.playerId) &&
        roster_.buddiesAtTable() > MaxBuddiesListed)
        return;

    GameMessage m(roster_.isBuddy(ev.playerId) ? MessageCategory::Buddy
                                               : MessageCategory::Bet);
    m.player(ev.playerId, roster_.name(ev.playerId))
     .plain(" took down ").info(betLabel(ev.betName, 0));
    post(m);
}

//----------------------------------------------------------------

GameNarrator::Result&
GameNarrator::resultFor(const Craps::PlayerId& id)
{
    for (auto& r : results_)
        if (r.id == id) return r;
    results_.push_back({id});
    return results_.back();
}

//----------------------------------------------------------------

void
GameNarrator::onBetResolved(const Ctrl::UslBetResolved& ev)
{
    // A progressive bet has no BetId, and is never taken by the table
    if (ev.progressive) {}
    else if (ev.amountWin > 0 && ev.amountLose == 0)  outcomes_[ev.betId] = Outcome::Won;
    else if (ev.amountLose > 0 && ev.amountWin == 0)  outcomes_[ev.betId] = Outcome::Lost;

    auto& r = resultFor(ev.playerId);
    r.won        += ev.amountWin;
    r.lost       += ev.amountLose;
    r.returned   += ev.returnToPlayer;
    r.commission += ev.commission;
}

//----------------------------------------------------------------
//
// The Model's count of winning and losing bets replaces our own.
//
void
GameNarrator::onPlayerLastRollStats(const Craps::PlayerId& id,
                                    const Craps::LastRollStats& stats)
{
    if (!inRoll_) return;
    auto& r = resultFor(id);
    r.betsWon  = static_cast<unsigned>(stats.numBetsWin);
    r.betsLost = static_cast<unsigned>(stats.numBetsLose);
}

//----------------------------------------------------------------

void
GameNarrator::onBettingClosed()
{
    flushRoll();                       // Should be empty; just in case
    inRoll_ = true;

    if (tally_.empty()) return;

    GameMessage m(MessageCategory::Buddy);
    m.plain("Buddies bet: ");
    bool first = true;
    for (const auto& [id, t] : tally_)
    {
        if (!first) m.plain(", ");
        first = false;
        m.player(id, t.name).plain(" " + std::to_string(t.bets));
    }
    post(m);
    tally_.clear();
}

//----------------------------------------------------------------

void
GameNarrator::onBettingOpened()
{
    flushRoll();
}

//----------------------------------------------------------------
//
// Report the roll. Order: table state, bets the table took (not on a
// seven-out), one line per player, new shooter.
//
void
GameNarrator::flushRoll()
{
    for (const auto& m : tableLines_) post(m);

    if (!sevenOut_)
    {
        // A Come bet that went to its number leaves the Come box vacant
        for (const auto& mv : moved_)
        {
            if (roster_.isBuddy(mv.id) &&
                roster_.buddiesAtTable() > MaxBuddiesListed)
                continue;
            const std::string box = betLabel(mv.betName, 0);
            GameMessage m(roster_.isBuddy(mv.id) ? MessageCategory::Buddy
                                                 : MessageCategory::Bet);
            m.player(mv.id, roster_.name(mv.id))
             .plain("'s ").info(box)
             .plain(" bet moved to the " + std::to_string(mv.pivot) +
                    ", " + box + " is vacant");
            post(m);
        }

        for (const auto& g : gone_)
        {
            if (roster_.isBuddy(g.id) &&
                roster_.buddiesAtTable() > MaxBuddiesListed)
                continue;
            const auto it = outcomes_.find(g.betId);
            const std::string verb =
                (it == outcomes_.end())          ? "is gone"
                : (it->second == Outcome::Won)   ? "won" : "lost";
            const bool isCome = g.betName == BetName::Come ||
                                g.betName == BetName::DontCome;
            GameMessage m(roster_.isBuddy(g.id) ? MessageCategory::Buddy
                                                : MessageCategory::Bet);
            m.player(g.id, roster_.name(g.id))
             .plain("'s ").info(betLabel(g.betName, g.pivot))
             .plain(" bet " + verb);
            // Won or lost on its first roll: the Come box is empty again
            if (isCome && g.pivot == 0)
                m.plain(", " + betLabel(g.betName, 0) + " is vacant");
            post(m);
        }
    }

    for (const auto& m : progressiveLines_) post(m);

    for (const auto& r : results_)
    {
        if (r.won == 0 && r.lost == 0 && r.returned == 0) continue;

        GameMessage m(roster_.isBuddy(r.id) ? MessageCategory::Buddy
                                            : MessageCategory::Bet);
        m.player(r.id, roster_.name(r.id));
        bool any = false;
        auto sep = [&] { m.plain(any ? ", " : " "); any = true; };

        if (r.won > 0)      { sep(); m.plain("won ").win(toString(r.won)); }
        if (r.lost > 0)     { sep(); m.plain("lost ").lose(toString(r.lost)); }
        if (r.returned > 0)
        {
            sep();
            m.info(toString(r.returned)).plain(" returned, bets off");
        }
        if (r.commission > 0)
            m.plain(" (commission ").plain(toString(r.commission)).plain(")");
        if (sevenOut_)
        {
            m.plain(", " + std::to_string(r.betsWon) + "W," +
                    std::to_string(r.betsLost) + "L");
        }
        post(m);
    }

    for (const auto& m : shooterLines_) post(m);
    for (const auto& m : recordLines_)  post(m);

    tableLines_.clear();
    progressiveLines_.clear();
    gone_.clear();
    moved_.clear();
    outcomes_.clear();
    results_.clear();
    shooterLines_.clear();
    recordLines_.clear();
    sevenOut_ = false;
    inRoll_   = false;
}

//----------------------------------------------------------------

//
// A message the Model sent about a progressive bet. During a roll it waits
// its turn, after the table's lines.
//
void
GameNarrator::onGameMessage(const Ctrl::GameMessage& m)
{
    if (inRoll_) progressiveLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onPointEstablished(unsigned point)
{
    GameMessage m(MessageCategory::Table);
    m.plain("Point is ").highlight(std::to_string(point));
    if (inRoll_) tableLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onSevenOut()
{
    GameMessage m(MessageCategory::Table);
    m.lose("Seven out");
    sevenOut_ = true;
    if (inRoll_) tableLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onPassLineWinner()
{
    GameMessage m(MessageCategory::Table);
    m.win("Pass line wins").plain(", shooter comes out again");
    if (inRoll_) tableLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onNewShooter(const Craps::PlayerId& id)
{
    GameMessage m(MessageCategory::Table);
    m.player(id, roster_.name(id)).plain(" is the new shooter");
    if (inRoll_) shooterLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

//----------------------------------------------------------------
//
// A streak beat a record, or ended after doing so. Reported with the roll.
//
void
GameNarrator::onRecordBroken(const Ctrl::UslRecordBroken& ev)
{
    using Craps::RecordKind;
    const std::string n   = std::to_string(ev.number);
    const std::string len = std::to_string(ev.length);

    GameMessage m(MessageCategory::Milestone);
    auto shooter = [&] { m.player(ev.shooterId, roster_.name(ev.shooterId)); };

    switch (ev.kind)
    {
    case RecordKind::NumberRun:
        if (ev.ended) m.plain(n + "s ended at " + len + " in a row");
        else          m.plain(n + " has rolled " + len + " times in a row");
        break;
    case RecordKind::Hand:
        shooter();
        if (ev.ended) m.plain("'s hand ended at " + len + " rolls");
        else          m.plain("'s hand is at " + len + " rolls");
        break;
    case RecordKind::HardwayRun:
        if (ev.ended) m.plain("Hard " + n + " ended at " + len + " wins in a row");
        else          m.plain("Hard " + n + " has won " + len + " times in a row");
        break;
    case RecordKind::Drought:
        if (ev.ended) m.plain(n + " rolled after " + len + " rolls without one");
        else          m.plain("No " + n + " in " + len + " rolls");
        break;
    case RecordKind::PassWins:
        if (ev.ended) m.plain("Pass line winning streak ended at " + len);
        else          m.plain("Pass line has won " + len + " in a row");
        break;
    case RecordKind::PassLose:
        if (ev.ended) m.plain("Pass line losing streak ended at " + len);
        else          m.plain("Pass line has lost " + len + " in a row");
        break;
    case RecordKind::PointsInHand:
        shooter();
        if (ev.ended) m.plain("'s hand ended with " + len + " points made");
        else          m.plain(" has made " + len + " points this hand");
        break;
    }

    m.plain(" - ").win(ev.scope == Craps::RecordScope::AllTime
                           ? "new all-time record" : "new session best");

    if (inRoll_) recordLines_.push_back(m); else post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onPlayerJoined(const Craps::PlayerId& id)
{
    GameMessage m(roster_.isBuddy(id) ? MessageCategory::Buddy
                                      : MessageCategory::Table);
    m.player(id, roster_.name(id)).plain(" joined the table");
    post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onPlayerLeft(const Craps::PlayerId& id)
{
    GameMessage m(roster_.isBuddy(id) ? MessageCategory::Buddy
                                      : MessageCategory::Table);
    m.player(id, roster_.name(id)).plain(" left the table");
    post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onTableSwitched()
{
    GameMessage m(MessageCategory::Table);
    m.plain("Now at table ").info(roster_.tableName());
    post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onStartup(const std::string& appInfo)
{
    // 1. Welcome. appInfo is "Royal Craps v0.1.0-123"; the whole
    //    thing is blue, the app name and version alike.
    {
        GameMessage m(MessageCategory::Feedback);
        m.plain("Welcome to ").brand(appInfo);
        post(m);
    }

    // 2. Reminder while the player still has the packaged name.
    if (roster_.userName() == "unnamed")
    {
        GameMessage m(MessageCategory::Feedback);
        m.plain("You are playing as ").highlight("\"unnamed\"")
         .plain(". Use Control -> Players -> Rename Player to pick a name.");
        post(m);
    }

    // 3. Who is at the table.
    const auto players = roster_.playersAtTable();
    if (!players.empty())
    {
        GameMessage m(MessageCategory::Table);
        m.plain("At the table: ");
        bool first = true;
        for (const auto& [id, name] : players)
        {
            if (!first) m.plain(", ");
            m.player(id, name);
            first = false;
        }
        post(m);
    }
}

//----------------------------------------------------------------

void
GameNarrator::onUserPlayerSwitched(const Craps::PlayerId& toId)
{
    GameMessage m(MessageCategory::Feedback);
    m.plain("Now playing as ").player(toId, roster_.name(toId));
    post(m);
}

//----------------------------------------------------------------

void
GameNarrator::onAutoOddsApplied(const Ctrl::UslAutoOddsApplied& ev)
{
    if (ev.headline.empty()) return;
    GameMessage m(MessageCategory::Feedback);
    m.plain(ev.headline);
    if (ev.skipped > 0)
        m.plain(", ").lose(std::to_string(ev.skipped) + " not placed");
    post(m);
}

//----------------------------------------------------------------

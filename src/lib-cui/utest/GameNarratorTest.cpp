//----------------------------------------------------------------
//
// File: GameNarratorTest.cpp
//
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <cui/core/GameNarrator.h>

using namespace Cui;
using Ctrl::GameMessage;
using Ctrl::MessageCategory;

namespace {

class FakeRoster : public NarratorRoster
{
public:
    std::size_t buddies = 0;
    std::string name(const Craps::PlayerId& id) const override { return id; }
    bool isBuddy(const Craps::PlayerId& id) const override
    {
        return id.rfind("b", 0) == 0;       // ids starting with b are buddies
    }
    std::size_t buddiesAtTable() const override { return buddies; }
    std::string tableName() const override { return "Table One"; }
    std::string user = "Alice";
    std::vector<std::pair<Craps::PlayerId, std::string>> seated;
    std::string userName() const override { return user; }
    std::vector<std::pair<Craps::PlayerId, std::string>>
        playersAtTable() const override { return seated; }
};

struct Fixture
{
    FakeRoster roster;
    std::vector<GameMessage> out;
    GameNarrator narrator{roster, [this](const GameMessage& m) { out.push_back(m); }};

    std::string line(std::size_t i) const { return out.at(i).text(); }
};

Ctrl::UslBetMade made(const std::string& who, Gen::Money amt, BetName b,
                      unsigned pivot = 0, Gen::Money odds = 0)
{
    Ctrl::UslBetMade ev;
    ev.playerId = who; ev.betId = 0; ev.betName = b; ev.contractAmount = amt;
    ev.pivot = pivot; ev.oddsAmount = odds;
    return ev;
}

Ctrl::UslBetResolved resolved(const std::string& who, Gen::Money win,
                              Gen::Money lose, Gen::Money back = 0)
{
    Ctrl::UslBetResolved ev;
    ev.playerId = who; ev.amountWin = win; ev.amountLose = lose;
    ev.returnToPlayer = back;
    return ev;
}

Ctrl::UslBetRemoved removed(const std::string& who, BetName b,
                            Craps::BetId id = 0)
{
    Ctrl::UslBetRemoved ev;
    ev.playerId = who; ev.betName = b; ev.betId = id;
    return ev;
}

Ctrl::UslBetChanged changed(const std::string& who, BetName b,
                            Craps::BetId id, unsigned pivot, Gen::Money amt = 5)
{
    Ctrl::UslBetChanged ev;
    ev.playerId = who; ev.betName = b; ev.betId = id;
    ev.pivot = pivot; ev.contractAmount = amt;
    return ev;
}

Ctrl::UslBetResolved resolvedBet(const std::string& who, Craps::BetId id,
                                 Gen::Money win, Gen::Money lose)
{
    Ctrl::UslBetResolved ev;
    ev.playerId = who; ev.betId = id; ev.amountWin = win; ev.amountLose = lose;
    return ev;
}

Craps::LastRollStats stats(unsigned won, unsigned lost)
{
    Craps::LastRollStats s;
    s.numBetsWin = won; s.numBetsLose = lost;
    return s;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("Narrator: a bet made")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 25, BetName::PassLine));
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice bets $25 on PassLine");
    CHECK(f.out[0].category == MessageCategory::Bet);
}

TEST_CASE("Narrator: pivot is part of the bet name")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 12, BetName::Place, 6));
    CHECK(f.line(0).find(" 6") != std::string::npos);
}

TEST_CASE("Narrator: one line per player per roll")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolved("Alice", 30, 0));
    f.narrator.onBetResolved(resolved("Bob", 0, 10));
    f.narrator.onBetResolved(resolved("Alice", 0, 10));
    f.narrator.onBetResolved(resolved("Bob", 0, 5));
    CHECK(f.out.empty());                     // nothing until the roll ends
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 2);
    CHECK(f.line(0) == "Alice won $30, lost $10");
    CHECK(f.line(1) == "Bob lost $15");
}

TEST_CASE("Narrator: money returned from bets that were off")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolved("Alice", 0, 0, 25));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice $25 returned, bets off");
}

TEST_CASE("Narrator: a roll that changes nothing says nothing")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolved("Alice", 0, 0));
    f.narrator.onBettingOpened();
    CHECK(f.out.empty());
}

TEST_CASE("Narrator: results do not carry over to the next roll")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolved("Alice", 10, 0));
    f.narrator.onBettingOpened();
    f.narrator.onBettingClosed();
    f.narrator.onBettingOpened();
    CHECK(f.out.size() == 1);
}

TEST_CASE("Narrator: a progressive message waits for the table's lines")
{
    Fixture f;
    f.narrator.onBettingClosed();
    GameMessage pm(MessageCategory::Bet);
    pm.plain("Alice PassLine Run bet achieved a tier 1 payout");
    f.narrator.onGameMessage(pm);          // The Model sends it first
    f.narrator.onSevenOut();
    CHECK(f.out.empty());
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 2);
    CHECK(f.line(0) == "Seven out");
    CHECK(f.line(1) == "Alice PassLine Run bet achieved a tier 1 payout");
}

TEST_CASE("Narrator: progressive results are in the player's totals")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolved("Alice", 280, 0));
    auto w = resolved("Alice", 14, 0);   w.progressive = true;
    auto l = resolved("Alice", 0, 35);   l.progressive = true;
    f.narrator.onBetResolved(w);
    f.narrator.onBetResolved(l);
    f.narrator.onPlayerLastRollStats("Alice", stats(9, 7));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice won $294, lost $35");
}

TEST_CASE("Narrator: a progressive message outside a roll is posted at once")
{
    Fixture f;
    GameMessage pm(MessageCategory::Bet);
    pm.plain("removed");
    f.narrator.onGameMessage(pm);
    CHECK(f.out.size() == 1);
}

TEST_CASE("Narrator: seven-out is reported first, bets taken are summarized")
{
    Fixture f;
    f.narrator.onBettingClosed();
    // The Model's order: removals, results, then the table state
    f.narrator.onBetRemoved(removed("Alice", BetName::DontPass));
    f.narrator.onBetRemoved(removed("Alice", BetName::DontCome));
    f.narrator.onBetResolved(resolved("Alice", 25, 25));
    f.narrator.onPlayerLastRollStats("Alice", stats(1, 1));
    f.narrator.onSevenOut();
    f.narrator.onNewShooter("Paige");
    CHECK(f.out.empty());
    f.narrator.onBettingOpened();

    REQUIRE(f.out.size() == 3);
    CHECK(f.line(0) == "Seven out");
    CHECK(f.line(1) == "Alice won $25, lost $25, 1W,1L");
    CHECK(f.line(2) == "Paige is the new shooter");
}

TEST_CASE("Narrator: bets taken by the table are gone, not taken down")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetRemoved(removed("Alice", BetName::Any711));
    f.narrator.onBetResolved(resolved("Alice", 0, 5));
    f.narrator.onPointEstablished(6);
    f.narrator.onBettingOpened();

    REQUIRE(f.out.size() == 3);
    CHECK(f.line(0) == "Point is 6");
    CHECK(f.line(1) == "Alice's Any711 bet lost");
    CHECK(f.line(2) == "Alice lost $5");
}

TEST_CASE("Narrator: a bet with no decision on record is simply gone")
{
    Fixture f;
    f.narrator.onBettingClosed();
    f.narrator.onBetRemoved(removed("Alice", BetName::Field, 9));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice's Field bet is gone");
}

TEST_CASE("Narrator: a Come bet that goes to its number")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 5, BetName::Come));      // betId 0
    f.out.clear();
    f.narrator.onBettingClosed();
    f.narrator.onBetChanged(changed("Alice", BetName::Come, 0, 5));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice's Come bet moved to the 5, Come is vacant");
}

TEST_CASE("Narrator: a Come bet that wins or loses on its first roll")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 5, BetName::Come));
    f.out.clear();
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolvedBet("Alice", 0, 5, 0));
    f.narrator.onBetRemoved(removed("Alice", BetName::Come, 0));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() >= 1);
    CHECK(f.line(0) == "Alice's Come bet won, Come is vacant");

    Fixture g;
    g.narrator.onBetMade(made("Alice", 5, BetName::DontCome));
    g.out.clear();
    g.narrator.onBettingClosed();
    g.narrator.onBetResolved(resolvedBet("Alice", 0, 0, 5));
    g.narrator.onBetRemoved(removed("Alice", BetName::DontCome, 0));
    g.narrator.onBettingOpened();
    REQUIRE(g.out.size() >= 1);
    CHECK(g.line(0) == "Alice's DontCome bet lost, DontCome is vacant");
}

TEST_CASE("Narrator: a Come bet on its number that wins or loses")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 5, BetName::Come, 9));
    f.out.clear();
    f.narrator.onBettingClosed();
    f.narrator.onBetResolved(resolvedBet("Alice", 0, 5, 0));
    f.narrator.onBetRemoved(removed("Alice", BetName::Come, 0));
    f.narrator.onBettingOpened();
    REQUIRE(f.out.size() >= 1);
    CHECK(f.line(0) == "Alice's Come 9 bet won");
}

TEST_CASE("Narrator: a bet the player removes is taken down")
{
    Fixture f;
    f.narrator.onBetRemoved(removed("Alice", BetName::Field));
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice took down Field");
}

TEST_CASE("Narrator: putting odds on a bet")
{
    Fixture f;
    f.narrator.onBetMade(made("Alice", 25, BetName::DontPass));
    Ctrl::UslBetChanged ev;
    ev.playerId = "Alice"; ev.betId = 0; ev.betName = BetName::DontPass;
    ev.pivot = 6; ev.contractAmount = 25; ev.oddsAmount = 30;
    f.narrator.onBetChanged(ev);
    REQUIRE(f.out.size() == 2);
    CHECK(f.line(1) == "Alice put $30 odds on DontPass 6");

    ev.oddsAmount = 50;                       // $20 more
    f.narrator.onBetChanged(ev);
    CHECK(f.line(2) == "Alice put $20 odds on DontPass 6");

    ev.oddsAmount = 0; ev.contractAmount = 15;
    f.narrator.onBetChanged(ev);
    CHECK(f.line(3) == "Alice changed DontPass 6 to $15");
}

TEST_CASE("Narrator: up to two buddies are listed bet by bet")
{
    Fixture f;
    f.roster.buddies = 2;
    f.narrator.onBetMade(made("b1", 20, BetName::PassLine));
    f.narrator.onBetMade(made("b2", 10, BetName::Field));
    REQUIRE(f.out.size() == 2);
    CHECK(f.out[0].category == MessageCategory::Buddy);
    CHECK(f.line(0) == "b1 bets $20 on PassLine");
}

TEST_CASE("Narrator: three or more buddies are summarized at betting close")
{
    Fixture f;
    f.roster.buddies = 3;
    f.narrator.onBetMade(made("b1", 20, BetName::PassLine));
    f.narrator.onBetMade(made("b2", 10, BetName::Field));
    f.narrator.onBetMade(made("b1", 5,  BetName::Come));
    f.narrator.onBetMade(made("Alice", 5, BetName::Come));   // still listed
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Alice bets $5 on Come");

    f.narrator.onBettingClosed();
    REQUIRE(f.out.size() == 2);
    CHECK(f.line(1) == "Buddies bet: b1 2, b2 1");

    f.narrator.onBettingOpened();
    f.narrator.onBettingClosed();             // nothing more to say
    CHECK(f.out.size() == 2);
}

TEST_CASE("Narrator: records are reported after the roll")
{
    Fixture f;
    f.narrator.onBettingClosed();

    Ctrl::UslRecordBroken rec;
    rec.kind = Craps::RecordKind::NumberRun;
    rec.number = 7; rec.length = 4;
    rec.scope = Craps::RecordScope::AllTime;
    f.narrator.onRecordBroken(rec);
    f.narrator.onSevenOut();
    f.narrator.onNewShooter("Paige");
    CHECK(f.out.empty());
    f.narrator.onBettingOpened();

    REQUIRE(f.out.size() == 3);
    CHECK(f.line(0) == "Seven out");
    CHECK(f.line(1) == "Paige is the new shooter");
    CHECK(f.line(2) == "7 has rolled 4 times in a row - new all-time record");
    CHECK(f.out[2].category == MessageCategory::Milestone);
}

TEST_CASE("Narrator: hand records name the shooter")
{
    Fixture f;
    Ctrl::UslRecordBroken rec;
    rec.kind = Craps::RecordKind::Hand;
    rec.length = 31; rec.ended = true;
    rec.shooterId = "Paige";
    rec.scope = Craps::RecordScope::Session;
    f.narrator.onRecordBroken(rec);          // Outside a roll: immediate
    REQUIRE(f.out.size() == 1);
    CHECK(f.line(0) == "Paige's hand ended at 31 rolls - new session best");
}

TEST_CASE("Narrator: table state outside a roll is immediate")
{
    Fixture f;
    f.narrator.onPointEstablished(6);
    f.narrator.onSevenOut();
    f.narrator.onPassLineWinner();
    f.narrator.onNewShooter("Bob");
    REQUIRE(f.out.size() == 4);
    CHECK(f.line(0) == "Point is 6");
    CHECK(f.line(1) == "Seven out");
    CHECK(f.line(3) == "Bob is the new shooter");
    CHECK(f.out[0].category == MessageCategory::Table);
}

//----------------------------------------------------------------

//----------------------------------------------------------------

TEST_CASE("Startup: welcome comes first, app name and version in blue")
{
    Fixture f;
    f.narrator.onStartup("Royal Craps v0.1.0-1794863555");

    REQUIRE(f.out.size() == 1);   // named player, nobody listed
    CHECK(f.line(0) == "Welcome to Royal Craps v0.1.0-1794863555");
    CHECK(f.out[0].segments.back().style == Ctrl::MessageStyle::Brand);
}

TEST_CASE("Startup: unnamed player gets a rename reminder after the welcome")
{
    Fixture f;
    f.roster.user = "unnamed";
    f.narrator.onStartup("Royal Craps v1");

    REQUIRE(f.out.size() == 2);
    CHECK(f.line(0).rfind("Welcome to ", 0) == 0);
    CHECK(f.line(1).find("\"unnamed\"") != std::string::npos);
    CHECK(f.line(1).find("Rename Player") != std::string::npos);
}

TEST_CASE("Startup: a named player gets no reminder")
{
    Fixture f;
    f.roster.user = "Zed";
    f.narrator.onStartup("Royal Craps v1");
    CHECK(f.out.size() == 1);
}

TEST_CASE("Startup: players at the table are listed last, in color")
{
    Fixture f;
    f.roster.user = "unnamed";
    f.roster.seated = {{"p1", "unnamed"}, {"b1", "Buddy"}};
    f.narrator.onStartup("Royal Craps v1");

    REQUIRE(f.out.size() == 3);
    CHECK(f.line(2) == "At the table: unnamed, Buddy");
    CHECK(f.out[2].segments[1].style == Ctrl::MessageStyle::Player);
    CHECK(f.out[2].segments[1].playerId == "p1");
}

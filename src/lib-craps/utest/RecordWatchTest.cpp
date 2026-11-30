//----------------------------------------------------------------
//
// File: RecordWatchTest.cpp
//
//----------------------------------------------------------------

#include <craps/RecordWatch.h>
#include <craps/TableStats.h>
#include <doctest/doctest.h>

using namespace Craps;

namespace {

// Rolls dice into a session's stats and watches for records, as the
// table does.
struct Table
{
    TableStats session;
    TableStats alltime;      // The record to beat; fill it before rolling
    RecordWatch watch;
    unsigned point = 0;

    std::vector<RecordBroken> roll(unsigned n)
    {
        unsigned d1 = 1, d2 = 1;
        switch (n)
        {
        case 2:  d1 = 1; d2 = 1; break;
        case 3:  d1 = 1; d2 = 2; break;
        case 4:  d1 = 1; d2 = 3; break;
        case 5:  d1 = 2; d2 = 3; break;
        case 6:  d1 = 1; d2 = 5; break;
        case 7:  d1 = 3; d2 = 4; break;
        case 8:  d1 = 2; d2 = 6; break;
        case 9:  d1 = 4; d2 = 5; break;
        case 10: d1 = 4; d2 = 6; break;
        case 11: d1 = 5; d2 = 6; break;
        case 12: d1 = 6; d2 = 6; break;
        }
        Dice dice;
        dice.set(d1, d2);
        session.recordDiceRoll(point, dice);
        if (point == 0)
        {
            if (n == 4 || n == 5 || n == 6 || n == 8 || n == 9 || n == 10)
                point = n;
        }
        else if (n == 7 || n == point)
        {
            point = 0;
        }
        return watch.update(session.rollStats, alltime.rollStats);
    }

    // All the reports of one kind from a series of rolls
    std::vector<RecordBroken> rolls(std::initializer_list<unsigned> nums,
                                    RecordKind kind, unsigned number = 0)
    {
        std::vector<RecordBroken> out;
        for (unsigned n : nums)
        {
            for (const auto& rb : roll(n))
                if (rb.kind == kind && rb.number == number) out.push_back(rb);
        }
        return out;
    }
};

// The all-time stats after a stretch of rolls
void history(Table& t, std::initializer_list<unsigned> nums)
{
    Table past;
    for (unsigned n : nums) past.roll(n);
    t.alltime.merge(past.session);
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("RecordWatch: minimum lengths")
{
    CHECK(RecordWatch::minLength(RecordKind::NumberRun, 7)    == 3);
    CHECK(RecordWatch::minLength(RecordKind::Hand, 0)         == 10);
    CHECK(RecordWatch::minLength(RecordKind::HardwayRun, 6)   == 3);
    CHECK(RecordWatch::minLength(RecordKind::PointsInHand, 0) == 3);
    CHECK(RecordWatch::minLength(RecordKind::Drought, 7)      == 25);
    CHECK(RecordWatch::minLength(RecordKind::Drought, 6)      == 25);
    CHECK(RecordWatch::minLength(RecordKind::Drought, 11)     == 27);
    CHECK(RecordWatch::minLength(RecordKind::Drought, 12)     == 54);
}

TEST_CASE("RecordWatch: short streaks are not reported")
{
    Table t;
    auto r = t.rolls({7, 7, 6, 7, 7, 8}, RecordKind::NumberRun, 7);
    CHECK(r.empty());
}

TEST_CASE("RecordWatch: a streak is reported once, as a session best")
{
    Table t;
    auto r = t.rolls({7, 7, 7}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 1);
    CHECK(r[0].length == 3);
    CHECK(r[0].scope  == RecordScope::Session);
    CHECK_FALSE(r[0].ended);
}

TEST_CASE("RecordWatch: no closing report if the streak did not grow")
{
    Table t;
    auto r = t.rolls({7, 7, 7, 6}, RecordKind::NumberRun, 7);
    CHECK(r.size() == 1);
}

TEST_CASE("RecordWatch: closing report if the streak grew")
{
    Table t;
    auto r = t.rolls({7, 7, 7, 7, 7, 6}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 2);
    CHECK_FALSE(r[0].ended);
    CHECK(r[1].ended);
    CHECK(r[1].length == 5);
}

TEST_CASE("RecordWatch: a later streak must beat the session best")
{
    Table t;
    auto r = t.rolls({7, 7, 7, 6, 7, 7, 7, 6}, RecordKind::NumberRun, 7);
    CHECK(r.size() == 1);                       // Second 3 ties, not beats
    r = t.rolls({7, 7, 7, 7, 6}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 1);                     // A 4 beats it
    CHECK(r[0].length == 4);
    CHECK(r[0].scope == RecordScope::Session);
}

TEST_CASE("RecordWatch: beating the all-time record")
{
    Table t;
    history(t, {7, 7, 7, 7, 6});                // Record: 4 in a row
    auto r = t.rolls({7, 7, 7, 7, 7}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 2);
    CHECK(r[0].length == 3);
    CHECK(r[0].scope  == RecordScope::Session);  // Best this session
    CHECK(r[1].length == 5);
    CHECK(r[1].scope  == RecordScope::AllTime);  // And now beats history
}

TEST_CASE("RecordWatch: tying the all-time record is not a record")
{
    Table t;
    history(t, {7, 7, 7, 7, 6});
    auto r = t.rolls({7, 7, 7, 7, 6}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 2);                     // Opening at 3, closing at 4
    CHECK(r[0].scope == RecordScope::Session);
    CHECK(r[1].scope == RecordScope::Session);
}

TEST_CASE("RecordWatch: closing report can be all-time")
{
    Table t;
    history(t, {7, 7, 7, 6});                   // Record: 3
    auto r = t.rolls({7, 7, 7, 7, 7, 6}, RecordKind::NumberRun, 7);
    REQUIRE(r.size() == 3);
    CHECK(r[0].scope == RecordScope::Session);  // 3 ties history
    CHECK(r[1].scope == RecordScope::AllTime);  // 4 beats it
    CHECK(r[2].ended);
    CHECK(r[2].length == 5);
    CHECK(r[2].scope == RecordScope::AllTime);
}

TEST_CASE("RecordWatch: a long hand")
{
    Table t;
    t.roll(6);                                  // Come out: point 6
    std::vector<RecordBroken> r;
    for (unsigned n : {5, 8, 9, 5, 8, 9, 5, 8, 9, 5})   // Rolls 2-11
    {
        for (auto& rb : t.roll(n))
            if (rb.kind == RecordKind::Hand) r.push_back(rb);
    }
    REQUIRE(r.size() == 1);
    CHECK(r[0].length == 10);                   // Reported on reaching the minimum
    for (auto& rb : t.roll(7))
        if (rb.kind == RecordKind::Hand) r.push_back(rb);
    REQUIRE(r.size() == 2);
    CHECK(r[1].ended);
    CHECK(r[1].length == 12);                   // The seven-out counts
}

TEST_CASE("RecordWatch: points made in a hand")
{
    Table t;
    auto r = t.rolls({6, 6, 8, 8, 4, 4, 5, 5, 9, 7}, RecordKind::PointsInHand);
    REQUIRE(r.size() == 2);
    CHECK(r[0].length == 3);
    CHECK_FALSE(r[0].ended);
    CHECK(r[1].ended);                          // Four points, then seven-out
    CHECK(r[1].length == 4);
}

TEST_CASE("RecordWatch: pass line streaks")
{
    Table t;
    auto r = t.rolls({7, 11, 7, 11, 7, 12}, RecordKind::PassWins);
    REQUIRE(r.size() == 1);
    CHECK(r[0].length == 5);

    Table u;
    auto q = u.rolls({2, 3, 12, 2, 3, 7}, RecordKind::PassLose);
    REQUIRE(q.size() == 1);
    CHECK(q[0].length == 5);
}

TEST_CASE("RecordWatch: droughts need more rolls for rare numbers")
{
    Table t;
    std::vector<unsigned> rolls;
    for (int i = 0; i < 30; i++) rolls.push_back(i % 2 ? 6 : 8);
    std::vector<RecordBroken> two, seven;
    for (unsigned n : rolls)
    {
        for (auto& rb : t.roll(n))
        {
            if (rb.kind == RecordKind::Drought && rb.number == 2) two.push_back(rb);
            if (rb.kind == RecordKind::Drought && rb.number == 7) seven.push_back(rb);
        }
    }
    CHECK(two.empty());                         // 30 rolls without a 2 is ordinary
    REQUIRE(seven.size() == 1);                 // 25 without a 7 is not
    CHECK(seven[0].length == 25);
}

TEST_CASE("RecordWatch: reset starts a new session")
{
    Table t;
    t.rolls({7, 7, 7}, RecordKind::NumberRun, 7);
    t.watch.reset();
    t.session.reset();
    auto r = t.rolls({7, 7, 7}, RecordKind::NumberRun, 7);
    CHECK(r.size() == 1);
}

//----------------------------------------------------------------

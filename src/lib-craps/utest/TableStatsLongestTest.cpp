//----------------------------------------------------------------
//
// File: TableStatsLongestTest.cpp
//
// The "longest" records: consecutive numbers, hand length, hardway
// win streaks, droughts, pass line streaks and points made in a hand.
//
//----------------------------------------------------------------

#include <craps/TableStats.h>
#include <doctest/doctest.h>

using namespace Craps;

namespace {

// Feeds rolls to a TableStats, tracking the point as the table would.
struct Shooter
{
    TableStats ts;
    unsigned   point = 0;

    void roll(unsigned d1, unsigned d2)
    {
        Dice dice;
        dice.set(d1, d2);
        ts.recordDiceRoll(point, dice);

        const unsigned n = d1 + d2;
        if (point == 0)
        {
            if (n == 4 || n == 5 || n == 6 || n == 8 || n == 9 || n == 10)
                point = n;
        }
        else if (n == 7 || n == point)
        {
            point = 0;
        }
    }

    // Easy way to roll a number; hard rolls use roll(d, d)
    void num(unsigned n)
    {
        switch (n)
        {
        case 2:  roll(1, 1); break;
        case 3:  roll(1, 2); break;
        case 4:  roll(1, 3); break;
        case 5:  roll(2, 3); break;
        case 6:  roll(1, 5); break;
        case 7:  roll(3, 4); break;
        case 8:  roll(2, 6); break;
        case 9:  roll(4, 5); break;
        case 10: roll(4, 6); break;
        case 11: roll(5, 6); break;
        case 12: roll(6, 6); break;
        }
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE("Longest: Counter run and longest")
{
    Counter c;
    CHECK(c.run() == 0);
    CHECK(c.longest() == 0);
    c.bump();
    CHECK(c.run() == 1);
    CHECK(c.longest() == 1);
    c.bump(); c.bump();
    CHECK(c.run() == 3);
    CHECK(c.longest() == 3);
    c.disarm();
    CHECK(c.run() == 0);
    CHECK(c.longest() == 3);
    c.bump();
    CHECK(c.run() == 1);
    CHECK(c.longest() == 3);

    Counter s;
    s.bump(); s.bump();
    c.merge(s);
    CHECK(c.longest() == 3);
    Counter big;
    for (int i = 0; i < 5; i++) big.bump();
    c.merge(big);
    CHECK(c.longest() == 5);
}

TEST_CASE("Longest: consecutive rolls of a number")
{
    Shooter s;
    s.num(7); s.num(7); s.num(7); s.num(6); s.num(7); s.num(7);
    CHECK(s.ts.rollStats.numberCounts[7].longest() == 3);
    CHECK(s.ts.rollStats.numberCounts[7].run()     == 2);
    CHECK(s.ts.rollStats.numberCounts[6].longest() == 1);
    CHECK(s.ts.rollStats.numberCounts[8].longest() == 0);
}

TEST_CASE("Longest: rolls by the longest shooter")
{
    Shooter s;
    // Hand one: come out 6, then 5, 9, 7 (seven-out): 4 rolls
    s.num(6); s.num(5); s.num(9); s.num(7);
    CHECK(s.ts.rollStats.shooterCounts.longest() == 4);

    // Hand two: come out 7 and 11 don't end it. 8, 3, 7(out): 5 rolls
    s.num(7); s.num(11); s.num(8); s.num(3); s.num(7);
    CHECK(s.ts.rollStats.shooterCounts.longest() == 5);

    // Hand three is shorter. The record stays, the run restarts.
    s.num(6); s.num(7);
    CHECK(s.ts.rollStats.shooterCounts.longest() == 5);
    s.num(5);
    CHECK(s.ts.rollStats.shooterCounts.run() == 1);
}

TEST_CASE("Longest: hardway win streaks, by number")
{
    Shooter s;
    s.roll(3, 3);        // hard 6
    s.num(8);            // other numbers don't break it
    s.roll(3, 3);        // hard 6
    s.roll(4, 4);        // hard 8
    s.roll(3, 3);        // hard 6: three in a row for the 6
    CHECK(s.ts.rollStats.hardwayCounts[6].wins.longest() == 3);
    CHECK(s.ts.rollStats.hardwayCounts[8].wins.longest() == 1);

    s.num(6);            // easy 6 breaks the 6
    s.roll(3, 3);
    CHECK(s.ts.rollStats.hardwayCounts[6].wins.longest() == 3);
    CHECK(s.ts.rollStats.hardwayCounts[6].wins.run()     == 1);
    CHECK(s.ts.rollStats.hardwayCounts[8].wins.run()     == 1);   // 8 unbroken

    s.num(7);            // a seven breaks every hardway
    CHECK(s.ts.rollStats.hardwayCounts[8].wins.run()     == 0);
    CHECK(s.ts.rollStats.hardwayCounts[8].wins.longest() == 1);
}

TEST_CASE("Longest: droughts")
{
    Shooter s;
    s.num(6); s.num(8); s.num(9); s.num(8); s.num(5); s.num(7);
    // 7 was absent for the first five rolls
    CHECK(s.ts.rollStats.droughts[7].longest() == 5);
    CHECK(s.ts.rollStats.droughts[7].run()     == 0);
    // 12 has not appeared in six rolls
    CHECK(s.ts.rollStats.droughts[12].run()     == 6);
    CHECK(s.ts.rollStats.droughts[12].longest() == 6);
    s.num(12);
    CHECK(s.ts.rollStats.droughts[12].run()     == 0);
    CHECK(s.ts.rollStats.droughts[12].longest() == 6);
}

TEST_CASE("Longest: pass line streaks")
{
    Shooter s;
    s.num(7);                      // come out natural: win
    s.num(11);                     // win
    s.num(6); s.num(6);            // point made: win
    CHECK(s.ts.rollStats.passLineWins.longest() == 3);
    s.num(12);                     // come out 12: pass loses
    s.num(3);                      // loses
    CHECK(s.ts.rollStats.passLineWins.run()     == 0);
    CHECK(s.ts.rollStats.passLineLose.longest() == 2);
    s.num(5); s.num(7);            // seven-out: loses
    CHECK(s.ts.rollStats.passLineLose.longest() == 3);
    CHECK(s.ts.rollStats.passLineWins.longest() == 3);
}

TEST_CASE("Longest: points made by one shooter")
{
    Shooter s;
    s.num(6); s.num(6);            // point 1
    s.num(8); s.num(5); s.num(8);  // point 2
    s.num(4); s.num(4);            // point 3
    s.num(5); s.num(7);            // seven-out
    CHECK(s.ts.rollStats.pointsMadeInHand.longest() == 3);

    s.num(9); s.num(9);            // next shooter, one point
    s.num(10); s.num(7);
    CHECK(s.ts.rollStats.pointsMadeInHand.longest() == 3);
    CHECK(s.ts.rollStats.pointsMadeInHand.run()     == 0);
}

TEST_CASE("Longest: session records merge into all-time as a maximum")
{
    Shooter a, b;
    a.num(7); a.num(7); a.num(7);
    b.num(7); b.num(7); b.num(7); b.num(7); b.num(7);

    TableStats all;
    all.merge(a.ts);
    CHECK(all.rollStats.numberCounts[7].longest() == 3);
    all.merge(b.ts);
    CHECK(all.rollStats.numberCounts[7].longest() == 5);
    all.merge(a.ts);
    CHECK(all.rollStats.numberCounts[7].longest() == 5);
}

TEST_CASE("Longest: records survive a YAML round trip")
{
    Shooter s;
    s.num(6); s.num(6); s.num(7); s.num(7); s.num(7);

    YAML::Node node;
    s.ts.toYAML(node);

    TableStats loaded;
    loaded.fromYAML(node);
    CHECK(loaded.rollStats.droughts[12].longest() ==
          s.ts.rollStats.droughts[12].longest());
    CHECK(loaded.rollStats.passLineWins.longest() ==
          s.ts.rollStats.passLineWins.longest());
    CHECK(loaded.rollStats.numberCounts[7].longest() == 3);
}

TEST_CASE("Longest: a file saved before these records loads with zeros")
{
    Shooter s;
    s.num(6); s.num(6);

    YAML::Node node;
    s.ts.toYAML(node);
    node["RollStats"].remove("droughts");
    node["RollStats"].remove("passLineWins");
    node["RollStats"].remove("passLineLose");
    node["RollStats"].remove("pointsMadeInHand");

    TableStats loaded;
    CHECK_NOTHROW(loaded.fromYAML(node));
    CHECK(loaded.rollStats.droughts[7].longest() == 0);
    CHECK(loaded.rollStats.passLineWins.longest() == 0);
    CHECK(loaded.rollStats.numberCounts[6].longest() == 2);
}

//----------------------------------------------------------------

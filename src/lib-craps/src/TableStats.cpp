//----------------------------------------------------------------
//
// File: TableStats.cpp
//
//----------------------------------------------------------------

#include <craps/TableStats.h>
#include <craps/EnumBetName.h>

using namespace Craps;

/*-----------------------------------------------------------*//**

Update lots of stats after dice throw.

*/
void
TableStats::recordDiceRoll(unsigned point, const Dice& dice)
{
    betStats.resetRollCounts();  // Clear some counters from previous roll
    
    rollStats.numRolls++;
    unsigned roll = dice.value();
    unsigned d1   = dice.d1();
    unsigned d2   = dice.d2();

    disarmSomeCounts (point, roll);
    countDiceNumbers (roll);
    countDroughts    (roll);
    countRepeaters   (point, roll);
    countPointNumbers(point, roll);
    countComeOutRolls(point);
    countPointRolls  (point, roll);
    countShooterRolls(point, roll);
    countFieldBetWins(roll);
    countFieldBetLose(roll);
    countOneRollBets (roll);
    countHardwayWins (point, d1, d2);
    countHardwayLose (point, d1, d2);

    switch(roll)
    {
        case 2:  update2 (point);  break;
        case 3:  update3 (point);  break;
        case 7:  update7 (point);  break;
        case 11: update11(point);  break;
        case 12: update12(point);  break;
        case 4:  // fall thru
        case 5:  // fall thru
        case 6:  // fall thru
        case 8:  // fall thru
        case 9:  // fall thru
        case 10: updatePointRoll(point, roll);  break;
    }
}

//-----------------------------------------------------------------

void
TableStats::countDiceNumbers(unsigned roll)
{
    rollStats.numberCounts[roll].bump();
    for (unsigned i = 2; i < 13; i++)
    {
        if (i != roll)
        {
            rollStats.numberCounts[i].disarm();
        }
    }
}

//-----------------------------------------------------------------
//
// For each number, the run of rolls since it last appeared.
//
void
TableStats::countDroughts(unsigned roll)
{
    for (unsigned i = 2; i < 13; i++)
    {
        if (i == roll) rollStats.droughts[i].disarm();
        else           rollStats.droughts[i].bump();
    }
}

//-----------------------------------------------------------------
//
// Pass line decisions in a row. A 12 on the come out is a loss for
// the pass line.
//
void
TableStats::bumpPassWin()
{
    rollStats.passLineWins.bump(); rollStats.passLineLose.disarm();
}

void
TableStats::bumpPassLose()
{
    rollStats.passLineLose.bump(); rollStats.passLineWins.disarm();
}

//-----------------------------------------------------------------
//
// Hits of each number before a 7. Any 7 ends a point repeater run.
// Place only sees point-phase rolls, so only a seven-out ends its run
// (a come-out 7 leaves Place bets alone).
//
void
TableStats::countRepeaters(unsigned point, unsigned roll)
{
    if (roll == 7)
    {
        rollStats.pointRepeaters.endRun();
        if (point != 0)
            rollStats.placeRepeaters.endRun(true);
        return;
    }

    rollStats.pointRepeaters.hit(roll);
    if (point != 0)
        rollStats.placeRepeaters.hit(roll);
}

//-----------------------------------------------------------------
//
// Count rolls made while a point is on. Bets that are off on the
// come out roll (Place, Buy, Lay) can only be decided by these.
//
void
TableStats::countPointNumbers(unsigned point, unsigned roll)
{
    for (unsigned i = 2; i < 13; i++)
    {
        if (point != 0 && i == roll)
            rollStats.pointNumberCounts[i].bump();
        else
            rollStats.pointNumberCounts[i].disarm();
    }
}

//-----------------------------------------------------------------

void
TableStats::countAllPoints(unsigned roll)
{
    rollStats.numPointsEstablished++;
    rollStats.anyEstPntCnts[roll].bump();
    for (unsigned i = 4; i < 11; i++)
    {
        if (i != roll)
        {
            rollStats.anyEstPntCnts[i].disarm();
        }
    }
}

//----------------------------------------------------------------

void
TableStats::countComeOutRolls(unsigned point)
{
    if (point == 0)
    {
        rollStats.comeOutRolls.bump(); rollStats.pointRolls.disarm();
    }
}

//----------------------------------------------------------------

void
TableStats::countPointRolls(unsigned point, unsigned roll)
{
    if (point != 0)
    {
        rollStats.pointRolls.bump(); rollStats.comeOutRolls.disarm();
    }
}

//----------------------------------------------------------------

void
TableStats::countShooterRolls(unsigned point, unsigned roll)
{
    rollStats.shooterCounts.bump();  // see update7 for shooterCounts.disarm()
}

//-----------------------------------------------------------------

void
TableStats::countFieldBetWins(unsigned roll)
{
    if (FieldNums.contains(roll))
    {
        rollStats.fieldBetWins.bump(); rollStats.fieldBetLose.disarm();
    }
}

//-----------------------------------------------------------------

void
TableStats::countFieldBetLose(unsigned roll)
{
    if (!FieldNums.contains(roll))
    {
        rollStats.fieldBetLose.bump(); rollStats.fieldBetWins.disarm();
    }
}

//-----------------------------------------------------------------
//
// The one roll bets other than the Field: each roll either wins or
// loses every one of them, which extends one run and ends the other.
//
void
TableStats::countOneRollBets(unsigned roll)
{
    const auto tally = [](PointCounts& pc, bool win)
    {
        if (win) { pc.wins.bump(); pc.lose.disarm(); }
        else     { pc.lose.bump(); pc.wins.disarm(); }
    };

    tally(rollStats.anyCrapsBet, CrapsNums.contains(roll));
    tally(rollStats.anySevenBet, roll == 7);
    tally(rollStats.any711Bet,   NaturalNums.contains(roll));
    tally(rollStats.bookEndsBet, BookEnds.contains(roll));
    tally(rollStats.worldBet,    WorldNums.contains(roll));
}

//-----------------------------------------------------------------

void
TableStats::countHardwayWins(unsigned point, unsigned d1, unsigned d2)
{
    // Hardways are assumed to work on come out rolls (default for now,
    // eventually a TableRules setting), so point is not consulted.
    (void) point;

    const unsigned roll = d1 + d2;
    if (d1 == d2 && HardwayNums.contains(roll))
    {
        bumpHardwayWins(roll);
    }
}

//-----------------------------------------------------------------

void
TableStats::countHardwayLose(unsigned point, unsigned d1, unsigned d2)
{
    (void) point;  // Hardways assumed to work on come out rolls too

    const unsigned roll = d1 + d2;
    if (roll == 7)
    {
        for (unsigned number : {4U, 6U, 8U, 10U})
        {
            bumpHardwayLose(number);
            rollStats.hardwaySeven[number].bump();
            rollStats.hardwayEasy[number].disarm();
        }
    }

    if (d1 != d2 && HardwayNums.contains(roll))
    {
        bumpHardwayLose(roll);
        rollStats.hardwayEasy[roll].bump();
        rollStats.hardwaySeven[roll].disarm();
    }
}

//-----------------------------------------------------------------
//
// Based on roll, some single throw counters need to cancel
// their arm'ing.
//
void
TableStats::disarmSomeCounts(unsigned point, unsigned roll)
{
    if (roll != 2)
    {
        rollStats.twosOnComeOutRoll.disarm();
    }
    if (roll != 3)
    {
        rollStats.threesOnComeOutRoll.disarm();
    }
    if (roll != 7)
    {
        rollStats.sevensOnComeOutRoll.disarm();
    }
    if (roll != 11)
    {
        rollStats.elevensOnComeOutRoll.disarm();
    }
    if (roll != 12)
    {
        rollStats.twelvesOnComeOutRoll.disarm();
    }
    if (!CrapsNums.contains(roll))
    {
        rollStats.crapsOnComeOutRoll.disarm();
    }
}

//----------------------------------------------------------------

void
TableStats::update2(unsigned point)
{
    if (point == 0)
    {
        rollStats.twosOnComeOutRoll.bump();  // see disarmSomeCounts()
        rollStats.crapsOnComeOutRoll.bump(); // see disarmSomeCounts()
        rollStats.passLoseComeOut.bump(); rollStats.passWinsComeOut.disarm();
        bumpPassLose();
        rollStats.dontPassWinsComeOut.bump(); rollStats.dontPassLoseComeOut.disarm();
    }
    else
    {
        rollStats.comeLoseComeOut.bump(); rollStats.comeWinsComeOut.disarm();
        rollStats.dontComeWinsComeOut.bump(); rollStats.dontComeLoseComeOut.disarm();
    }
}

//-----------------------------------------------------------------

void
TableStats::update3(unsigned point)
{
    if (point == 0)
    {
        rollStats.threesOnComeOutRoll.bump(); // see disarmSomeCounts()
        rollStats.crapsOnComeOutRoll.bump();  // see disarmSomeCounts()
        rollStats.passLoseComeOut.bump(); rollStats.passWinsComeOut.disarm();
        bumpPassLose();
        rollStats.dontPassWinsComeOut.bump(); rollStats.dontPassLoseComeOut.disarm();
    }
    else
    {
        rollStats.comeLoseComeOut.bump(); rollStats.comeWinsComeOut.disarm();
        rollStats.dontComeWinsComeOut.bump(); rollStats.dontComeLoseComeOut.disarm();
    }
}

//-----------------------------------------------------------------

void
TableStats::update7(unsigned point)
{
    if (point == 0)
    {
        rollStats.passWinsComeOut.bump();     rollStats.passLoseComeOut.disarm();
        rollStats.dontPassLoseComeOut.bump(); rollStats.dontPassWinsComeOut.disarm();
        rollStats.sevensOnComeOutRoll.bump(); // see disarmSomeCounts()
        bumpPassWin();
    }
    else
    {
        countPassLinePntLose(point);
        countDontPassPntWins(point);
        bumpPassLose();
        rollStats.pointsMadeInHand.disarm();  // The hand is over
        rollStats.comeWinsComeOut.bump();     rollStats.comeLoseComeOut.disarm();
        rollStats.dontComeLoseComeOut.bump(); rollStats.dontComeWinsComeOut.disarm();

        rollStats.sevenOuts.bump();           // see disarmSomeCounts()
        rollStats.shooterCounts.disarm();     rollStats.shooterCounts.count_ = 0;
    }

    countComePntLose(0, 4);
    countComePntLose(0, 5);
    countComePntLose(0, 6);
    countComePntLose(0, 8);
    countComePntLose(0, 9);
    countComePntLose(0, 10);

    countDontComePntWins(0, 4);
    countDontComePntWins(0, 5);
    countDontComePntWins(0, 6);
    countDontComePntWins(0, 8);
    countDontComePntWins(0, 9);
    countDontComePntWins(0, 10);
}

//-----------------------------------------------------------------

void
TableStats::update11(unsigned point)
{
    if (point == 0)
    {
        rollStats.elevensOnComeOutRoll.bump();  // see disarmSomeCounts()
        bumpPassWin();
        rollStats.passWinsComeOut.bump(); rollStats.passLoseComeOut.disarm();
        rollStats.dontPassLoseComeOut.bump(); rollStats.dontPassWinsComeOut.disarm();
    }
    else
    {
        rollStats.comeWinsComeOut.bump(); rollStats.comeLoseComeOut.disarm();
        rollStats.dontComeLoseComeOut.bump(); rollStats.dontComeWinsComeOut.disarm();
    }
}

//-----------------------------------------------------------------

void
TableStats::update12(unsigned point)
{
    if (point == 0)
    {
        rollStats.twelvesOnComeOutRoll.bump(); // see disarmSomeCounts()
        rollStats.crapsOnComeOutRoll.bump();   // see disarmSomeCounts()
        rollStats.passLoseComeOut.bump(); rollStats.passWinsComeOut.disarm();
        bumpPassLose();
        rollStats.dontPassLoseComeOut.disarm(); // dontPassWin.bump();  // push
    }
    else
    {
        rollStats.comeLoseComeOut.bump(); rollStats.comeWinsComeOut.disarm();
        rollStats.dontComeLoseComeOut.disarm(); // rollStats.dontComeWinsComeOut.bump(); // push
    }
}

//-----------------------------------------------------------------

void
TableStats::updatePointRoll(unsigned point, unsigned roll)
{
    if (point == roll)
    {
        countPassLinePntWins(roll);
        countDontPassPntLose(roll);
        bumpPassWin();
        rollStats.pointsMadeInHand.bump();
        rollStats.sevenOuts.disarm();
    }
    countComePntWins(point, roll);
    countDontComePntLose(point, roll);
    if (point == 0)
    {
        countAllPoints(roll);
    }
    if (point != 0)
    {
        // Establish new come and dont come bets
        rollStats.comePntCnts[roll].wins.pivot     = roll;
        rollStats.comePntCnts[roll].lose.pivot     = roll;
        rollStats.dontComePntCnts[roll].wins.pivot = roll;
        rollStats.dontComePntCnts[roll].lose.pivot = roll;
    }
}

//-----------------------------------------------------------------

void
TableStats::bumpHardwayWins(unsigned roll)
{
    PointCounts& pc = rollStats.hardwayCounts[roll];
    pc.wins.bump(); pc.lose.disarm();
}

//-----------------------------------------------------------------

void
TableStats::bumpHardwayLose(unsigned roll)
{
    PointCounts& pc = rollStats.hardwayCounts[roll];
    pc.lose.bump(); pc.wins.disarm();
}

//----------------------------------------------------------------

void
TableStats::countPassLinePntWins(unsigned roll)
{
    // Update stats on the number itself
    PointCounts& pc = rollStats.passPntCnts[roll];
    pc.wins.bump(); pc.lose.disarm();
}

//----------------------------------------------------------------

void
TableStats::countPassLinePntLose(unsigned roll)
{
    // Update stats on the number itself
    PointCounts& pc = rollStats.passPntCnts[roll];
    pc.lose.bump(); pc.wins.disarm();
}

//----------------------------------------------------------------

void
TableStats::countDontPassPntWins(unsigned roll)
{
    // Update stats on the number itself
    PointCounts& pc = rollStats.dontPassPntCnts[roll];
    pc.wins.bump(); pc.lose.disarm();
}

//----------------------------------------------------------------

void
TableStats::countDontPassPntLose(unsigned roll)
{
    // Update stats on the number itself
    PointCounts& pc = rollStats.dontPassPntCnts[roll];
    pc.lose.bump(); pc.wins.disarm();
}

//----------------------------------------------------------------

void
TableStats::countComePntWins(unsigned point, unsigned roll)
{
    if (rollStats.comePntCnts[roll].wins.pivot == roll)
    {
        // Update stats on the number itself
        PointCounts& pc = rollStats.comePntCnts[roll];
        pc.wins.bump(); pc.lose.disarm();
        // pc.wins.pivot remains assigned so come bet is re-upped.
    }
}

//----------------------------------------------------------------
//
// Only called when there's a seven. Point is always 0.
// Is called for 4,5,6,8,9,10.
//
void
TableStats::countComePntLose(unsigned point, unsigned roll)
{
    if (rollStats.comePntCnts[roll].lose.pivot == roll)
    {
        // Update stats on the number itself
        PointCounts& pc = rollStats.comePntCnts[roll];
        pc.lose.bump(); pc.wins.disarm();
        // Unassign pivot, 7-out clears all come bets, no following come bet.
        pc.lose.pivot = 0;
    }
}

//----------------------------------------------------------------
//
// Only called when there's a seven. Point is always 0.
// Is called for 4,5,6,8,9,10.
//
void
TableStats::countDontComePntWins(unsigned point, unsigned roll)
{
    if (rollStats.dontComePntCnts[roll].wins.pivot == roll)
    {
        // Update stats on the number itself
        PointCounts& pc = rollStats.dontComePntCnts[roll];
        pc.wins.bump(); pc.lose.disarm();
        // Unassign pivot, 7 clears all dontcome bets, no following bet.
        pc.wins.pivot = 0;
    }
}

//----------------------------------------------------------------

void
TableStats::countDontComePntLose(unsigned point, unsigned roll)
{
    if (rollStats.dontComePntCnts[roll].lose.pivot == roll)
    {
        // Update stats on the number itself
        PointCounts& pc = rollStats.dontComePntCnts[roll];
        pc.lose.bump(); pc.wins.disarm();
        // pc.lose.pivot remains assigned so dontcome bet is re-upped.
    }
}

/*-----------------------------------------------------------*//**

Record a winning bet.

*/
void
TableStats::recordWin(const CrapsBet& bet, Gen::Money amtWin, unsigned roll)
{
    betStats.recordWin(bet, amtWin, roll);
}

/*-----------------------------------------------------------*//**

Record a losing bet.

*/
void
TableStats::recordLose(const CrapsBet& bet, Gen::Money amtLose, unsigned roll)
{
    betStats.recordLose(bet, amtLose, roll);
}

/*-----------------------------------------------------------*//**

Record a winning bet from its decision record. Preferred over the
overload above since it also records roll, odds and component details.

*/
void
TableStats::recordWin(const DecisionRecord& dr)
{
    betStats.recordWin(dr);
}

/*-----------------------------------------------------------*//**

Record a losing bet from its decision record.

*/
void
TableStats::recordLose(const DecisionRecord& dr)
{
    betStats.recordLose(dr);
}

/*-----------------------------------------------------------*//**

Record a keeping bet.

No need to count keeps. They will eventually win or lose.
But might want to track avg number of keeps per roll.

*/
void
TableStats::recordKeep(const CrapsBet& bet)
{
    betStats.recordKeep(bet);
}

//-----------------------------------------------------------------

void
TableStats::recordProgressive(bool win, const std::string& key,
                           Gen::Money wager, Gen::Money amount)
{
    betStats.recordProgressive(win, key, wager, amount);
}

//-----------------------------------------------------------------

void
TableStats::reset()
{
    betStats.reset();
    rollStats.reset();
    // No sessionHistory.clear()
}

//-----------------------------------------------------------------

void
TableStats::merge(const TableStats& session)
{
    betStats.merge(session.betStats);
    rollStats.merge(session.rollStats);
    // No sessionHistory.merge()
}

//-----------------------------------------------------------------

void
TableStats::toYAML(YAML::Node& node) const
{
    node["BetStats"]     = betStats.toYAML();
    node["RollStats"]    = rollStats.toYAML();
    node["SessionStats"] = sessionHistory.toYAML();
}

//-----------------------------------------------------------------

void
TableStats::fromYAML(const YAML::Node& node)
{
    betStats.fromYAML      (node["BetStats"]);
    rollStats.fromYAML     (node["RollStats"]);
    sessionHistory.fromYAML(node["SessionStats"]);
}

//-----------------------------------------------------------------
